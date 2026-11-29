"""Summarize per-submission Vulkan counters and timestamp queries from a profiling log."""
import argparse
import json
import math
import statistics
from pathlib import Path


WORK_FIELDS = ("instances", "culled_instances", "candidate_primitives", "culled_primitives",
               "world_draws", "world_indices", "shadow_draws", "dynamic_shadow_draws",
               "world_pipeline_binds", "world_descriptor_binds", "culled_range_indices")
GPU_FIELDS = ("shadow_ms", "world_ms", "post_ms", "ui_ms")
WALL_FIELDS = ("frame_ms", "pre_frame_wall_ms", "scene_wall_ms", "renderer_wall_ms")
FRAME_BUDGET_MS = 1000 / 165


def summarize(values):
    ordered = sorted(values)
    return {"mean": statistics.mean(ordered), "p50": statistics.median(ordered),
            "p95": ordered[math.ceil(0.95 * len(ordered)) - 1],
            "p99": ordered[math.ceil(0.99 * len(ordered)) - 1],
            "p99_9": ordered[math.ceil(0.999 * len(ordered)) - 1], "max": ordered[-1]}


def render_report(path, warmup):
    if warmup < 0:
        raise ValueError("warmup must be nonnegative")
    work, timings, intervals, scenes = {}, {}, {}, {}
    stations = {}
    samples_by_tag = {"render_work": work, "render_gpu": timings, "range_frame": intervals, "render_scene": scenes}
    content = path.read_text(encoding="utf-8", errors="replace")
    if "screenshot: Queued" in content or "screenshot: Saved image:" in content:
        raise ValueError(f"{path}: screenshot capture changes frame timing")
    for line in content.splitlines():
        tag, _, payload = line.partition(",")
        if tag == "survey_camera":
            number, _, station, *_ = payload.split(",")
            submission = int(number) + 1
            if submission in stations:
                raise ValueError(f"{path}: repeated survey sample for submission {submission}")
            stations[submission] = station
            continue
        if tag not in samples_by_tag:
            continue
        frame, *columns = payload.split(",")
        # App frame 0 issues submission 1. A GPU query carries its own earlier submission ID.
        index = int(frame) + (tag == "range_frame")
        samples = samples_by_tag[tag]
        if index < 1 or index in samples:
            raise ValueError(f"{path}: invalid or repeated {tag} ID {index}")
        if tag == "render_scene":
            requested, ready, shadows, lights, density = columns
            if (any(flag not in ("0", "1") for flag in (requested, ready, shadows)) or int(lights) < 0
                    or not math.isfinite(float(density)) or float(density) < 0):
                raise ValueError(f"{path}: invalid scene state for submission {index}")
            scenes[index] = (requested == "0" or ready == "1", shadows == "1", int(lights), float(density))
            continue
        if tag == "range_frame":
            if len(columns) != 5 or int(columns[0]) < 0:
                raise ValueError(f"{path}: invalid range_frame for submission {index}")
            columns = columns[1:]
            fields, conversion = WALL_FIELDS, float
        else:
            fields, conversion = (WORK_FIELDS, int) if tag == "render_work" else (GPU_FIELDS, float)
        if len(columns) != len(fields):
            raise ValueError(f"{path}: incomplete {tag} for submission {index}")
        samples[index] = dict(zip(fields, map(conversion, columns)))
        if any(v < 0 or not math.isfinite(v) for v in samples[index].values()):
            raise ValueError(f"{path}: invalid {tag} values for submission {index}")
        if tag == "range_frame":
            frame_ms, *parts = samples[index].values()
            if frame_ms <= 0 or not math.isclose(sum(parts), frame_ms, rel_tol=0.00003, abs_tol=0.001):
                raise ValueError(f"{path}: inconsistent wall intervals for submission {index}")

    measured = sorted(index for index in intervals if index > warmup)
    if not measured or not timings:
        raise ValueError(f"{path}: no matching work, GPU and frame samples beyond warmup {warmup}")
    if (len(measured) != measured[-1] - measured[0] + 1 or
            any(index not in work or index not in scenes for index in measured)):
        raise ValueError(f"{path}: missing wall, work or scene samples inside the measurement")
    eligible = [index for index in measured if scenes[index][0]]
    if not eligible:
        raise ValueError(f"{path}: environment never became ready")
    if len(eligible) != measured[-1] - eligible[0] + 1:
        raise ValueError(f"{path}: environment became unavailable after measurement started")
    selected = [index for index in eligible if index in timings]
    if not selected or selected != eligible[:len(selected)]:
        raise ValueError(f"{path}: missing GPU timestamps inside measured submissions")
    observed = [work[index] for index in eligible]
    wall = {key: summarize(intervals[index][key] for index in eligible) for key in WALL_FIELDS}
    misses = sum(intervals[i]["frame_ms"] > FRAME_BUDGET_MS for i in eligible)
    candidates = sum(row["candidate_primitives"] for row in observed)
    rejected = sum(row["culled_primitives"] for row in observed)
    result = {
        "log": path.name, "paired_submissions": len(selected),
        "first_submission": selected[0], "last_submission": selected[-1],
        "first_wall_record": min(intervals), "measured_wall_frames": len(eligible), "last_wall_submission": eligible[-1],
        "unretired_gpu_tail_frames": len(eligible) - len(selected),
        "initial_environment_wait_frames": len(measured) - len(eligible),
        "shadow_ready_frames": sum(scenes[i][1] for i in eligible),
        "active_lights_range": [min(scenes[i][2] for i in eligible), max(scenes[i][2] for i in eligible)],
        "fog_density_range": [min(scenes[i][3] for i in eligible), max(scenes[i][3] for i in eligible)],
        "effective_fps": 1000 / wall["frame_ms"]["mean"],
        "over_165hz_budget_frames": misses, "fraction_over_165hz": misses / len(eligible),
        "culled_primitive_percent": 100 * rejected / candidates if candidates else 0,
        **wall,
        "gpu_total_ms": summarize(sum(timings[index].values()) for index in selected),
        **{key: summarize(timings[index][key] for index in selected) for key in GPU_FIELDS},
        **{key: summarize(row[key] for row in observed) for key in WORK_FIELDS},
    }
    if stations:
        groups = {}
        for index in eligible:
            if index not in stations:
                raise ValueError(f"{path}: missing camera sample for submission {index}")
            groups.setdefault(stations[index], []).append(index)
        result["stations"] = {}
        for station, indices in groups.items():
            frame_times = [intervals[i]["frame_ms"] for i in indices]
            result["stations"][station] = {
                "wall_frames": len(indices),
                "over_165hz_budget_frames": sum(t > FRAME_BUDGET_MS for t in frame_times),
                "frame_p95_ms": summarize(frame_times)["p95"],
                "scene_wall_p95_ms": summarize(intervals[i]["scene_wall_ms"] for i in indices)["p95"],
                "renderer_wall_p95_ms": summarize(intervals[i]["renderer_wall_ms"] for i in indices)["p95"],
            }
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--warmup", type=int, default=12, help="ignore this many initial submissions")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    results = json.dumps([render_report(path, args.warmup) for path in args.logs], indent=2)
    if args.output:
        args.output.write_text(results + "\n", encoding="utf-8")
    else:
        print(results)
