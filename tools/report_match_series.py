"""Pool the four recorded Helion combat workloads after verifying their binaries and assets."""
import argparse
import json
import math
import statistics
from collections import Counter
from pathlib import Path

from analyze_match_frames import FRAME_BUDGET_MS, by_submission, compare_skinning, read_csv
from profile_match import fields


def timing(values):
    ordered = sorted(values)
    if not ordered:
        return {"samples": 0}
    if not all(math.isfinite(v) for v in ordered):
        raise ValueError("Non-finite measured time")
    misses = sum(v > FRAME_BUDGET_MS for v in ordered)
    result = {"samples": len(ordered), "mean": statistics.fmean(ordered), "median": statistics.median(ordered),
              "max": ordered[-1], "over_budget": misses, "over_budget_percent": 100 * misses / len(ordered)}
    for label, quantile in (("p95", .95), ("p99", .99), ("p99_9", .999)):
        result[label] = ordered[math.ceil(quantile * len(ordered)) - 1]
    return result


def load_frames(directory, record):
    cpu, backend, gpu = [by_submission(read_csv(directory / name)) for name in ("cpu.csv", "backend.csv", "gpu_passes.csv")]
    if (len(cpu) != record["frames"] or len(gpu) != record["gpu_samples"] or cpu.keys() != backend.keys()
            or not gpu.keys() <= cpu.keys() or not gpu):
        raise ValueError(f"{directory}: inconsistent GPU/CPU submission IDs")
    result = []
    for submission, app in cpu.items():
        times = {prefix + key: float(value) for prefix, source in (("app.", app), ("backend.", backend[submission]),
                 ("gpu.", gpu.get(submission, {}))) for key, value in source.items() if key.endswith("_ms")}
        if submission in gpu:
            times["gpu.timed_passes_ms"] = math.fsum(v for k, v in times.items() if k.startswith("gpu."))
        times["app.outside_accounted_work_ms"] = times["app.present_interval_ms"] - times["app.work_ms"]
        counts = {key: int(app[key]) for key in ("world_indices", "world_lod_saved_indices", "shadow_indices",
            "shadow_lod_saved_indices", "remote_pose_updates", "remote_visible_moving_pose", "fixed_ticks",
            "gpu_deformation_dispatches", "gpu_deformed_vertices", "local_palette_accepts", "remote_palette_accepts")}
        if min(counts.values()) < 0:
            raise ValueError(f"{directory}: negative render counter")
        result.append({"run": record["run"], "submitted": submission, "host_tick": int(app["host_tick"]),
                       "times": times, "counts": counts, "present_accepted": int(backend[submission]["present_accepted"])})
    return result


def indices(counts, prefix):
    submitted, saved = counts[prefix + "_indices"], counts[prefix + "_lod_saved_indices"]
    full = submitted + saved
    return {"submitted": submitted, "saved_by_lod": saved, "full_detail_equivalent": full,
            "weighted_saved_percent": 100 * saved / full if full else None}


def summarize(frames, records):
    intervals = [f["times"]["app.present_interval_ms"] for f in frames]
    counts = Counter()
    for f in frames:
        counts.update(f["counts"])
    slow = [f for f in frames if f["times"]["app.present_interval_ms"] > FRAME_BUDGET_MS]
    phases = {k for f in slow for k in f["times"]}
    breakdown = {k: timing(f["times"][k] for f in slow if k in f["times"]) for k in sorted(phases)}
    combat = [row for record in records for row in record["measured_combat"]]
    teams = [{field: sum(int(row[field]) for row in combat if int(row["slot"]) % 2 == team)
              for field in ("shots", "hits")} for team in (0, 1)]
    roster = [{key: int(value) for key, value in record["ready_roster"].items()} for record in records]
    if any(r != roster[0] for r in roster) or any(len(pack["measured_combat"]) != roster[0]["ready"] for pack in records):
        raise ValueError("Authoritative player counts changed across runs")
    top_slow = sorted(slow, key=lambda f: f["times"]["app.present_interval_ms"], reverse=True)[:5]
    return {"present_interval_ms": timing(intervals), "effective_fps": 1000 / statistics.fmean(intervals),
            "timed_gpu_passes_ms": timing(f["times"]["gpu.timed_passes_ms"] for f in frames if "gpu.timed_passes_ms" in f["times"]),
            "gpu_passes_ms": {k: timing(f["times"][k] for f in frames if k in f["times"])
                              for k in sorted({k for f in frames for k in f["times"] if k.startswith("gpu.") and k != "gpu.timed_passes_ms"})},
            "present_rejected_submissions": sum(not f["present_accepted"] for f in frames),
            "backend_attempts_without_submission": sum(r["backend_unsubmitted_attempts"] for r in records),
            "slow_frames_with_fixed_ticks": sum(f["counts"]["fixed_ticks"] > 0 for f in slow),
            "slow_frames_with_remote_poses": sum(f["counts"]["remote_pose_updates"] > 0 for f in slow),
            "slow_frame_phases_ms": breakdown, "slowest_frames": top_slow,
            "color_indices": indices(counts, "world"), "shadow_indices": indices(counts, "shadow"),
            "deformation": {k: counts[k] for k in ("gpu_deformation_dispatches", "gpu_deformed_vertices", "local_palette_accepts", "remote_palette_accepts")},
            "authoritative": {"runs": len(records), "roster_per_run": roster[0], "teams": teams,
                "ticks": sum(int(r["server_stats"]["ticks"]) for r in records),
                "snapshots_sent": sum(int(r["server_stats"]["datagrams"]) for r in records),
                "max_packet_bytes": max(int(r["server_stats"]["max_datagram"]) for r in records),
                "least_final_input_ack": min(min(r["input_acks"]) for r in records),
                "least_moving_visible_bot_snapshots": min(int(bot["moving_visible"]) for r in records for bot in r["bot_routes"]),
                "peak_simultaneous_animated_moving_remotes_in_view": max(f["counts"]["remote_visible_moving_pose"] for f in frames)}}


def diagnostic(directory, record):
    result = {"attempt": record["run"], "error": record.get("error"), "source": directory.name}
    server = (directory / "server.log").read_text(encoding="utf-8", errors="replace").splitlines()
    cpu = read_csv(directory / "cpu.csv") if (directory / "cpu.csv").is_file() else []
    if cpu:
        result["present_interval_ms"] = timing(float(f["present_interval_ms"]) for f in cpu)
        result["remote_visible_moving_pose_peak"] = max(int(f["remote_visible_moving_pose"]) for f in cpu)
        result["graphical_firing_frames"] = sum(int(f["firing"]) for f in cpu)
    if any(s.startswith("MATCH_STATS ") for s in server):
        result["server_stats"] = fields(server, "MATCH_STATS ")
    result["combat_per_slot"] = [dict(pair.split("=", 1) for pair in line.split()[1:]) for line in server if line.startswith("MATCH_WINDOW_COMBAT ")]
    if result["combat_per_slot"]:
        players = len(result["combat_per_slot"])
        final = next((s.split()[3:] for s in server if s.startswith("MATCH_RESULT ")), [])
        if len(final) == 10 * players:
            result["final_actors"] = [{"slot": i, "ack": int(final[8*i+4]),
                                       "feet_xyz": list(map(float, final[8*i+5:8*i+8]))} for i in range(players)]
        result["measured_bot_routes"] = []
        for path in sorted(directory.glob("bot*.log")):
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
            for prefix in ("MATCH_PROFILE_ROUTE ", "MATCH_COMBAT_ROUTE "):
                if any(s.startswith(prefix) for s in lines):
                    result["measured_bot_routes"].append(fields(lines, prefix))
    return result


def collect(root):
    series, comparisons = {}, {}
    identity = None
    for match, players in (("duel", 2), ("squad", 12)):
        dirs = {mode: root / f"final-{match}-{mode}" for mode in ("cpu", "gpu")}
        comparisons[match] = compare_skinning(dirs["cpu"], dirs["gpu"])
        for mode, directory in dirs.items():
            source = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
            scenario = source["scenario"]
            if (scenario["client_slots"], scenario["headless"], scenario["graphical"], scenario["combat"]) != (players, players - 1, 1, True):
                raise ValueError(f"{directory}: unexpected combat workload")
            if source["runtime_file_sha256"] != source["runtime_file_sha256_after"] or not source["runtime_file_sha256"]:
                raise ValueError(f"{directory}: missing or unstable runtime manifest")
            if "novacore-shaders/skin_mesh.comp.spv" not in source["runtime_file_sha256"]:
                raise ValueError(f"{directory}: compute shader SHA256 was not recorded")
            executables = {k: source["binaries"][k]["sha256"] for k in ("client", "server")}
            pooled, reports, excluded = [], [], []
            accepted = [r for r in source["runs"] if r["status"] == "complete"]
            if len(accepted) != 3:
                raise ValueError(f"{directory}: expected three qualified rounds, found {len(accepted)}")
            for record in source["runs"]:
                run_dir = directory / f"run-{record['run']:02d}"
                if record["status"] != "complete":
                    excluded.append(diagnostic(run_dir, record))
                    continue
                current = {"binary_sha256": executables, "runtime_sha256": source["runtime_file_sha256"],
                           "size": source["size"], "host_tick_window": source["measurement_host_ticks"],
                           "gpu": record["vulkan_device"], "present_mode": record["present_mode_actual"],
                           "platform": source["platform"], "cpu": source["cpu"]}
                if (identity is not None and current != identity) or record["binary_sha256"] != executables:
                    raise ValueError(f"{directory}: executable hashes, runtime assets or hardware conditions differ")
                identity = current
                frames = load_frames(run_dir, record)
                reports.append({"run": record["run"], **summarize(frames, [record])})
                pooled.extend(frames)
            series[directory.name] = {"runs": reports, "pooled": summarize(pooled, accepted),
                                      "excluded_attempts": excluded}
    return {"frame_budget_ms": FRAME_BUDGET_MS,
            "scope": {"present_interval_ms": "Renderer-return to renderer-return for consecutive submissions. Display scanout is unmeasured.",
                      "outside_accounted_work_ms": "Signed return interval minus fixed ticks and app-through-renderer work. Includes uninstrumented work, post-return probes, event handling, preemption and waits; causes cannot be isolated.",
                      "gpu": "Sum of completed timestamped passes joined by submission. Phase timings can overlap app work.",
                      "phases": "Nested scopes overlap. Values use raw pooled frames. Median uses the central value(s), percentiles use nearest rank.",
                      "lod": "Sum of saved indices divided by sum of submitted plus saved indices, across the measured submissions."},
            "verified_identity": identity, "series": series, "cpu_gpu_qualified_pairs": comparisons}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = collect(args.root)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
