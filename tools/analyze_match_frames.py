"""Group measured match frames by the 165 Hz budget and fixed-tick / remote-pose work."""
import argparse
import csv
import json
import math
import statistics
from collections import defaultdict
from pathlib import Path


FRAME_BUDGET_MS = 1000 / 165


def read_csv(path):
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source))


def by_submission(rows):
    keyed = {}
    for row in rows:
        key = int(row["submitted"])
        if not key:
            continue
        if key in keyed:
            raise ValueError(f"Repeated submission {key}")
        keyed[key] = row
    return keyed


def describe(values):
    ordered = sorted(values)
    return {"samples": len(ordered), "mean": statistics.fmean(ordered), "p50": statistics.median(ordered),
            "p95": ordered[math.ceil(.95 * len(ordered)) - 1], "max": ordered[-1]}


def compare_scopes(cpu, backend, gpu):
    cpu, backend, gpu = map(by_submission, (cpu, backend, gpu))
    if not cpu or cpu.keys() != backend.keys() or not gpu.keys() <= cpu.keys():
        raise ValueError("Missing CPU/backend submission or unrelated GPU submission")
    groups = defaultdict(list)
    for key, app in cpu.items():
        row = {}
        for prefix, source in (("app", app), ("backend", backend[key]), ("gpu", gpu.get(key, {}))):
            for field, value in source.items():
                if field.endswith("_ms"):
                    value = float(value)
                    if not math.isfinite(value) or value < 0:
                        raise ValueError(f"Invalid {field} for submission {key}")
                    row[f"{prefix}.{field}"] = value
        if key in gpu:
            row["gpu.total_ms"] = sum(v for name, v in row.items() if name.startswith("gpu."))
        speed = "over_budget" if row["app.present_interval_ms"] > FRAME_BUDGET_MS else "within_budget"
        fixed = int(app["fixed_ticks"]) > 0
        posed = int(app["remote_pose_updates"]) > 0
        groups[speed].append(row)
        groups[f"{speed}/fixed={int(fixed)},remote_update={int(posed)}"].append(row)
    cohorts = {}
    for speed in ("over_budget", "within_budget"):
        for label in (speed, *(f"{speed}/fixed={fixed},remote_update={posed}" for fixed in (0, 1) for posed in (0, 1))):
            rows = groups[label]
            phases = {name for row in rows for name in row}
            cohorts[label] = {"frames": len(rows), "ms": {phase: describe([r[phase] for r in rows if phase in r])
                                                        for phase in sorted(phases)}}
    return {"budget_ms": FRAME_BUDGET_MS, "classification": "app.present_interval_ms", "submissions": len(cpu),
            "gpu_covered_submissions": len(gpu), "cohorts": cohorts}


def analyze(directory):
    result = compare_scopes(*(read_csv(directory / name) for name in ("cpu.csv", "backend.csv", "gpu_passes.csv")))
    frames = read_csv(directory / "frametimes.csv")
    ids = [int(row["submitted"]) for row in frames]
    if not ids or any(b != a + 1 for a, b in zip(ids, ids[1:])):
        raise ValueError("Missing internal frame rows")
    ticks = [int(row["host_tick"]) for row in frames]
    wall = [float(row["wall_ms"]) for row in frames]
    result["observed_window"] = {"first_host_tick": min(ticks), "last_host_tick": max(ticks),
                                 "distinct_host_ticks": len(set(ticks)), "first_submission": ids[0],
                                 "last_submission": ids[-1], "wall_sum_ms": math.fsum(wall),
                                 "mean_wall_fps": 1000 / statistics.fmean(wall),
                                 "wall_ms": describe(wall)}
    return result


def compare_skinning(cpu_directory, gpu_directory):
    reports = [json.loads((d / "summary.json").read_text(encoding="utf-8")) for d in (cpu_directory, gpu_directory)]
    base, gpu = reports
    config = [{key: val for key, val in r["scenario"].items() if key != "skinning_requested"} for r in reports]
    modes = [r["scenario"]["skinning_requested"] for r in reports]
    if modes != ["cpu", "auto_gpu"] or config[0] != config[1]:
        raise ValueError("Expected identical match workloads, with forced-CPU first and automatic GPU second")
    for role in ("client", "server"):
        if base["binaries"][role]["sha256"] != gpu["binaries"][role]["sha256"]:
            raise ValueError(f"The {role} executables differ between skinning modes")
    conditions = ("size", "measurement_host_ticks", "runtime_file_sha256", "frame_budget_165_hz_ms")
    accepted = [[r for r in report["runs"] if r["status"] == "complete"] for report in reports]
    diagnostics = [[{"attempt": r["run"], "error": r.get("error")} for r in report["runs"] if r["status"] != "complete"]
                   for report in reports]
    if (any(base[key] != gpu[key] for key in conditions) or any(r["runtime_files_changed"] for r in reports)
            or not accepted[0] or len(accepted[0]) != len(accepted[1])):
        raise ValueError("Timing windows, runtime assets, resolution or number of runs differ")
    pairs = []
    for ordinal, (before, after) in enumerate(zip(*accepted), 1):
        if any(before[k] != after[k] for k in ("vulkan_device", "present_mode_actual")):
            raise ValueError("A paired run failed or used a different GPU or present mode")
        if any(before["gpu_palette_accepts"].values()) or not all(after["gpu_palette_accepts"].values()):
            raise ValueError("Both local and remote GPU palette use must be observed only in the GPU run")
        if after["gpu_pass_ms"].get("skinning_ms", {}).get("max", 0) <= 0:
            raise ValueError("The GPU workload has no measured skinning dispatch time")
        record = {"qualified_pair": ordinal, "cpu_attempt": before["run"], "gpu_attempt": after["run"]}
        for mode, row in (("cpu", before), ("gpu", after)):
            record[mode] = {"frames": row["frames"], "fps": row["mean_wall_fps"],
                            "wall_p95_ms": row["wall_frame_ms"]["p95"], "wall_p99_ms": row["wall_frame_ms"]["p99"],
                            "gpu_p95_ms": row["gpu_frame_ms"]["p95"],
                            "present_over_budget": row["cpu_ms"]["present_interval_ms"]["over_165_hz_budget"],
                            "present_interval_p95_ms": row["cpu_ms"]["present_interval_ms"]["p95"],
                            "gpu_palette_accepts": row["gpu_palette_accepts"]}
        pairs.append(record)
    return {"scenario": config[0], "resolution": base["size"], "client_sha256": base["binaries"]["client"]["sha256"],
            "server_sha256": base["binaries"]["server"]["sha256"], "runs": pairs,
            "excluded_attempts": dict(zip(("cpu", "gpu"), diagnostics))}


def verify_recorded_run(directory):
    # Live capture also uses analyze(), so load the capture reader only inside the offline entry point.
    import profile_match_cpu
    from profile_match import bot_name, distribution, inspect_run

    series = json.loads((directory.parent / "summary.json").read_text(encoding="utf-8"))
    recorded = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
    scenario = series["scenario"]
    team_size = scenario["client_slots"] // 2
    roles = ("client", "server", *(bot_name(i) for i in range(scenario["headless"])))
    logs = {role: (directory / f"{role}.log").read_text(encoding="utf-8", errors="replace").splitlines() for role in roles}
    frame_rows = [list(row.values()) for row in read_csv(directory / "frametimes.csv")]
    gpu_rows = [list(row.values()) for row in read_csv(directory / "gpu_passes.csv")]
    metrics = inspect_run(logs, frame_rows, gpu_rows, team_size,
                          team_size == 1 and scenario.get("combat", False), series["present_mode_requested"])
    metrics.update(profile_match_cpu.summarize(read_csv(directory / "cpu.csv"), read_csv(directory / "backend.csv"),
                   frame_rows, team_size, scenario["skinning_requested"] == "cpu", distribution))
    return {"source_run": recorded["run"], "original_status": recorded["status"],
            "original_error": recorded.get("error"), "verified_metrics": metrics}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    operation = parser.add_mutually_exclusive_group()
    operation.add_argument("--against", type=Path, help="Compare a forced-CPU series against an automatic-GPU series")
    operation.add_argument("--verify-run", action="store_true", help="Revalidate the recorded run without starting any process")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.against:
        result = compare_skinning(args.run, args.against)
    elif args.verify_run:
        result = verify_recorded_run(args.run)
    else:
        result = analyze(args.run)
    text = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(text, encoding="utf-8")
    else:
        print(text, end="")
