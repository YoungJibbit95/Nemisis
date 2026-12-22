"""Audit a recorded Aurelia route. No renderer, drivers or asset mounts required."""
import argparse
import csv
import hashlib
import io
import json
import math
import re
import statistics
from pathlib import Path


CPU = ("cpu_fence_ms", "cpu_prepare_ms", "cpu_record_ms", "cpu_present_ms")
GPU = ("gpu_skin_ms", "gpu_shadow_ms", "gpu_world_ms", "gpu_post_ms", "gpu_ui_ms")
VISIBILITY = ("rejected_draws", "rejected_indices", "mdi_calls", "compacted", "occluded")
GEOMETRY = ("mesh_indices", "shadow_mesh_indices", "lod_saved", "shadow_lod_saved")
SUBMITTED = (*GEOMETRY, "budget_rejects", "material_fallback_draws")
FEATURES = ("taa", "hdr", "gi", "ssr")
PROFILE = ("width", "height", *FEATURES)
HASHES = ("exe_sha256", "map_sha256", "catalog_sha256", "route_sha256", "render_config_sha256")
KEYS = ("route_frame", "submitted", "gpu_frame", "reject_frame")
FIELDS = (*KEYS, "wall_ms", *CPU, *GPU, *VISIBILITY, *SUBMITTED, *PROFILE)
BUDGET_MS = 1000 / 165
READBACK_TAIL = 4


def read_frames(data):
    with io.TextIOWrapper(io.BytesIO(data), encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        names = reader.fieldnames or []
        missing = set(FIELDS).difference(names)
        if missing or len(names) != len(set(names)):
            raise ValueError(f"duplicate columns or missing fields {sorted(missing)}")
        for line, raw in enumerate(reader, 2):
            if None in raw or None in raw.values():
                raise ValueError(f"malformed CSV row {line}")
            try:
                row = {key: (float if key.endswith("_ms") else int)(raw[key])
                       for key in FIELDS}
            except ValueError as exc:
                raise ValueError(f"invalid number on row {line}") from exc
            for key, value in row.items():
                if value < 0 or (key.endswith("_ms") and not math.isfinite(value)):
                    raise ValueError(f"invalid {key} on row {line}")
            yield row


def completions(rows, key, required):
    # Timestamps and indirect visibility can retire separately. Never assume
    # either has a fixed offset from the line on which the CPU reads it.
    completed = {}
    for row in rows:
        frame = row[key]
        if frame > row["submitted"]:
            raise ValueError(f"future {key} {frame}")
        if frame not in required:
            continue
        if frame in completed:
            raise ValueError(f"duplicate {key} {frame}")
        completed[frame] = row
    if len(completed) != len(required):
        raise ValueError(f"missing {key} {next(f for f in required if f not in completed)}")
    return completed


def align(rows, count):
    if type(count) is not int or count < 1 or len(rows) != count + READBACK_TAIL:
        raise ValueError("expected a nonempty route and four readback rows")
    first = rows[0]["submitted"]
    if first < 1 or any(rows[0][key] not in (0, 1) for key in FEATURES):
        raise ValueError("expected positive submission IDs and binary feature flags")
    for i, row in enumerate(rows):
        if row["route_frame"] != i or row["submitted"] != first + i:
            raise ValueError(f"non-contiguous route or submission at {i}")
    required = range(first, first + count)
    timings = completions(rows, "gpu_frame", required)
    visibility = completions(rows, "reject_frame", required)
    frames = []
    for row in rows[:count]:
        frame = row["submitted"]
        if row["wall_ms"] <= 0 or any(row[k] != rows[0][k] for k in PROFILE):
            raise ValueError(f"invalid interval or changed render profile at {frame}")
        # Keep submitted geometry separate. Rejections include shadow and
        # view-model commands, so they cannot be subtracted from world alone.
        frames.append({**{k: row[k] for k in ("route_frame", "submitted", "wall_ms", *CPU, *SUBMITTED)},
                       **{k: timings[frame][k] for k in GPU},
                       **{k: visibility[frame][k] for k in VISIBILITY}})
    return frames


def summarize(frames):
    ordered = sorted(row["wall_ms"] for row in frames)
    streak = longest = 0
    for row in frames:
        streak = streak + 1 if row["wall_ms"] > BUDGET_MS else 0
        longest = max(streak, longest)
    return {
        "first": frames[0]["route_frame"], "last": frames[-1]["route_frame"],
        "intervals": len(frames), "application_fps": 1000 / statistics.fmean(ordered),
        "p99_ms": ordered[math.ceil(0.99 * len(ordered)) - 1], "max_ms": ordered[-1],
        "misses_165": sum(ms > BUDGET_MS for ms in ordered),
        "longest_miss_streak": longest,
        "fallback_frames": sum(bool(r["material_fallback_draws"]) for r in frames),
        "peak_budget_reject_counter": max(r["budget_rejects"] for r in frames),
        "mean": {k: statistics.fmean(r[k] for r in frames)
                 for k in ("wall_ms", *CPU, *GPU, *VISIBILITY, *GEOMETRY)},
    }


def worst_window(frames, width):
    if not 1 <= width <= len(frames):
        raise ValueError("window must fit inside the selected range")
    # Integer nanoseconds retain the recorder's six fractional ms digits
    # without cumulative drift. Equal windows resolve to the earliest one.
    ns = [round(row["wall_ms"] * 1_000_000) for row in frames]
    best = current = sum(ns[:width])
    start = 0
    for i in range(width, len(frames)):
        current += ns[i] - ns[i - width]
        if current > best:
            best, start = current, i + 1 - width
    return frames[start:start + width]


def report(folder, first=0, stop=None, window=165):
    manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8-sig"))
    if not isinstance(manifest, dict) or manifest.get("capture_layer") is not False:
        raise ValueError("use a timing run without a capture layer")
    for key in HASHES:
        if not isinstance(manifest[key], str) or not re.fullmatch("[a-fA-F0-9]{64}", manifest[key]):
            raise ValueError(f"invalid SHA-256 in {key}")
    for key in ("image_budget_mib", "width", "height"):
        if type(manifest[key]) is not int or manifest[key] < 1:
            raise ValueError(f"expected a positive integer in {key}")
    data = (folder / "frames.csv").read_bytes()
    rows = list(read_frames(data))
    frames = align(rows, manifest["expected_samples"])
    if stop is None:
        stop = len(frames)
    if not 0 <= first < stop <= len(frames):
        raise ValueError("expected a nonempty, fully recorded [first, stop) interval")
    if any(rows[0][key] != manifest[key] or rows[0][key] <= 0 for key in ("width", "height")):
        raise ValueError("measured world dimensions differ from the manifest")
    segment = frames[first:stop]
    return {
        "domain": "Application submission intervals, not display refreshes",
        "source": {k: manifest[k] for k in (*HASHES, "image_budget_mib")},
        "csv_sha256": hashlib.sha256(data).hexdigest(),
        "profile": {k: rows[0][k] for k in PROFILE},
        "segment": summarize(segment),
        "worst_window": summarize(worst_window(segment, window)),
        "slowest": max(segment, key=lambda row: row["wall_ms"]),
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--stop", type=int, help="first excluded route frame")
    parser.add_argument("--window", type=int, default=165, help="consecutive application intervals")
    args = parser.parse_args()
    try:
        print(json.dumps(report(**vars(args)), indent=2, allow_nan=False))
    except (OSError, KeyError, ValueError, csv.Error) as error:
        parser.error(str(error))
