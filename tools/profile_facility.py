"""Run and verify comparable Vulkan measurements of the Facility route."""

import argparse
import csv
import hashlib
import json
import math
import statistics
import subprocess
from pathlib import Path


def inspect_log(path, width, height, ticks):
    rows = []
    summaries = []
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        prefix, _, payload = line.partition(",")
        if prefix == "range_frame":
            frame, fixed_ticks, *times = payload.split(",")
            rows.append((int(frame), int(fixed_ticks), *(float(time) for time in times)))
        elif prefix == "facility_profile_summary":
            summaries.append(json.loads(payload))
    if len(summaries) != 1 or not rows:
        raise ValueError(f"{path}: missing frame data or unique run summary")
    summary = summaries[0]
    first_frame = summary["warmup_frames"]
    if (
        not summary["complete"]
        or summary["requested_ticks"] != ticks
        or summary["simulated_ticks"] != ticks
        or summary["measured_frames"] != len(rows)
        or first_frame < 12
        or summary["sky_reflections_requested"] != summary["sky_reflections_ready"]
        or summary["submitted_frames"] != len(rows) + first_frame
        or summary["skipped_frames"] != 0
        or (summary["requested_width"], summary["requested_height"]) != (width, height)
        or (summary["swapchain_width"], summary["swapchain_height"]) != (width, height)
        or sum(row[1] for row in rows) != ticks
        or any(
            len(row) != 6 or row[0] != first_frame + index or row[1] < 0
            or any(not math.isfinite(time) or time < 0 for time in row[2:])
            for index, row in enumerate(rows)
        )
    ):
        raise ValueError(f"{path}: invalid capture or missing ticks")
    return rows, summary


def timing_metrics(rows):
    def distribution(samples):
        samples = sorted(samples)
        return {
            "mean": statistics.mean(samples),
            "p50": samples[math.ceil(len(samples) * 0.50) - 1],
            "p95": samples[math.ceil(len(samples) * 0.95) - 1],
            "p99": samples[math.ceil(len(samples) * 0.99) - 1],
            "p99_9": samples[math.ceil(len(samples) * 0.999) - 1],
            "max": samples[-1],
        }

    frames = [row[2] for row in rows]
    return {
        "mean_fps": 1000.0 / statistics.mean(frames),
        "fraction_over_165hz": sum(time > 1000.0 / 165 for time in frames) / len(frames),
        "over_144hz_frame_budget": sum(time > 1000.0 / 144.0 for time in frames),
        "over_60hz_frame_budget": sum(time > 1000.0 / 60.0 for time in frames),
        "frame_ms": distribution(frames),
        "pre_frame_ms": distribution(row[3] for row in rows),
        "scene_ms": distribution(row[4] for row in rows),
        "renderer_wall_ms": distribution(row[5] for row in rows),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path, help="Nemisis executable beside staged configs and assets")
    parser.add_argument("output", type=Path, help="New directory for raw logs, CSV, and summary JSON")
    parser.add_argument("--ticks", type=int, default=540)
    parser.add_argument("--size", default="1920x1080")
    parser.add_argument("--runs", type=int, default=3)
    args = parser.parse_args()
    try:
        width, height = map(int, args.size.split("x"))
    except ValueError:
        parser.error("--size expects WIDTHxHEIGHT")
    if not (320 <= width <= 3840 and 200 <= height <= 2160 and 1 <= args.ticks <= 36000 and args.runs > 0):
        parser.error("invalid dimensions, tick count, or run count")

    executable = args.executable.resolve(strict=True)
    args.output.mkdir()
    results = {"exe_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(), "runs": []}
    reference_route = None
    with (args.output / "frametimes.csv").open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output)
        writer.writerow(["run", "frame", "fixed_ticks", "frame_ms", "pre_frame_ms", "scene_ms", "renderer_wall_ms"])
        for run in range(1, args.runs + 1):
            log_path = args.output / f"run-{run}.log"
            with log_path.open("wb") as log:
                result = subprocess.run(
                    [str(executable), f"--profile-facility-ticks={args.ticks}", f"--profile-size={width}x{height}"],
                    cwd=executable.parent, stdout=log, stderr=subprocess.STDOUT, timeout=120 + args.ticks / 20,
                )
            if result.returncode != 0:
                raise SystemExit(f"Facility profiling failed ({result.returncode}). See {log_path}")
            rows, summary = inspect_log(log_path, width, height, args.ticks)
            route = (
                summary["route"], summary["end_position"], summary["shots"], summary["hits"],
                summary["shadows_ready"], summary["sky_reflections_ready"], summary["audio_ready"],
            )
            if reference_route is not None and route != reference_route:
                raise SystemExit(f"Facility route or runtime configuration changed between runs. See {log_path}")
            reference_route = route
            metrics = timing_metrics(rows)
            results["runs"].append({"run": run, **summary, **metrics})
            writer.writerows((run, *row) for row in rows)
            print(f"Run {run}  {len(rows)} frames  {args.ticks} ticks  "
                  f"{metrics['mean_fps']:.1f} FPS  p95 {metrics['frame_ms']['p95']:.2f} ms  "
                  f"p99 {metrics['frame_ms']['p99']:.2f} ms", flush=True)
    (args.output / "summary.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
