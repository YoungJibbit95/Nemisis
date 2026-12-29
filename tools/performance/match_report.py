"""Summarize one network match per file, preserving submission and tick identity."""
import argparse
import json
import math
from pathlib import Path

GPU_FIELDS = "submitted shadow_ms world_ms post_ms ui_ms skinning_ms".split()
BUDGET = 1000 / 165


def read_trace(lines):
    headers = {"gpu": GPU_FIELDS}
    tables = {name: {} for name in ("cpu", "gpu", "frame", "backend")}
    meta = {}
    for number, line in enumerate(lines, 1):
        if line.startswith("MATCH_PROFILE "):
            if meta:
                raise ValueError("two matches in one log")
            meta = dict(item.split("=", 1) for item in line.split()[1:])
        if not line.startswith("match_profile_"):
            continue
        tag, *cells = line.strip().split(",")
        key = tag.removeprefix("match_profile_")
        if key not in tables:
            continue
        if cells and cells[0] in ("submitted", "host_tick"):
            if key in headers or len(set(cells)) != len(cells):
                raise ValueError(f"duplicate header at line {number}")
            headers[key] = cells
            continue
        if key not in headers or len(headers[key]) != len(cells):
            raise ValueError(f"bad {key} row at line {number}")
        row = dict(zip(headers[key], cells))
        if key == "backend" and row["present_accepted"] == "0":
            continue
        seq = int(row["submitted"])
        if seq in tables[key]:
            raise ValueError(f"duplicate {key} submission {seq}")
        tables[key][seq] = row
    if meta.get("role") != "network" or meta.get("complete") != "1":
        raise ValueError("incomplete network match")
    cpu, frames = tables["cpu"], tables["frame"]
    first = int(meta["before_window_submission"]) + 1
    stop = int(meta["after_window_submission"])
    if (len(cpu) != int(meta["frames"]) or not cpu or len(cpu) != stop - first
            or frames.keys() != cpu.keys() or not tables["gpu"].keys() <= cpu.keys()
            or len(tables["gpu"]) != int(meta["gpu_samples"])):
        raise ValueError("inconsistent submission counts")
    lo, hi = int(meta["sample_first_tick"]), int(meta["sample_last_tick"])
    if int(meta["before_window_tick"]) >= lo or int(meta["after_window_tick"]) <= hi:
        raise ValueError("unbracketed tick interval")
    rows = []
    prev = lo
    for seq, c in cpu.items():
        frame = frames[seq]
        tick = int(c["host_tick"])
        if seq != first + len(rows) or not prev <= tick <= hi or tick != int(frame["host_tick"]):
            raise ValueError(f"tick or sequence mismatch at {seq}")
        prev = tick
        if any(frame[k] != meta[k] for k in ("drawable_width", "drawable_height")):
            raise ValueError(f"drawable changed at {seq}")
        row = dict(submitted=seq, tick=tick)
        for data, cols in (
            (c, ("present_interval_ms", "work_ms", "world_indices", "shadow_indices")),
            (tables["gpu"].get(seq), GPU_FIELDS[1:]),
            (tables["backend"].get(seq), ("prepare_ms", "fence_wait_ms", "present_ms")),
        ):
            if data is not None:
                for field in cols:
                    value = int(data[field]) if field.endswith("_indices") else float(data[field])
                    if not math.isfinite(value) or value < 0:
                        raise ValueError(f"invalid {field} at {seq}")
                    row[field] = value
        if row["present_interval_ms"] == 0:
            raise ValueError(f"missing present interval at {seq}")
        # Optional columns from newer clients. Keep legacy runs comparable
        # and distinguish unavailable timestamps from actual zero work.
        for data in (c, tables["backend"].get(seq, {}), frame):
            for field, raw in data.items():
                if field.endswith("_ms") and field not in row and raw != "":
                    value = float(raw)
                    if not math.isfinite(value) or value < 0:
                        raise ValueError(f"invalid {field} at {seq}")
                    row[field] = value
        rows.append(row)
    return meta, rows


def percentiles(values):
    data = sorted(values)
    if not data:
        return None
    return {"samples": len(data), "p50": data[(len(data)-1)//2],
            "p95": data[math.ceil(0.95*len(data))-1],
            "p99": data[math.ceil(0.99*len(data))-1], "max": data[-1]}


def window(rows):
    if not rows:
        return None
    slow, fast = [], []
    streak = longest = 0
    worst = max(rows, key=lambda row: row["present_interval_ms"])
    for row in rows:
        if row["present_interval_ms"] > BUDGET:
            slow.append(row)
            streak += 1
            longest = max(longest, streak)
        else:
            fast.append(row)
            streak = 0
    dist = {k: percentiles(r[k] for r in rows if k in r)
            for k in sorted(set().union(*(r.keys() for r in rows)) - {"submitted", "tick"})}
    return dict(first_tick=rows[0]["tick"], last_tick=rows[-1]["tick"], frames=len(rows),
                over_budget=len(slow), longest_over_budget=longest, worst=worst,
                within_percent=round(100*len(fast)/len(rows), 3),
                late_world_indices=percentiles(r["world_indices"] for r in slow),
                timely_world_indices=percentiles(r["world_indices"] for r in fast),
                metrics=dist)


def report(lines):
    meta, rows = read_trace(lines)
    return dict(match=meta, budget_ms=BUDGET, full=window(rows),
                from_tick_240=window([row for row in rows if row["tick"] >= 240]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    args = parser.parse_args()
    output = []
    for path in args.logs:
        try:
            with path.open(encoding="utf-8-sig", errors="replace") as stream:
                output.append(dict(file=str(path), **report(stream)))
        except (ValueError, KeyError, OSError) as exc:
            parser.error(f"{path}: {exc}")
    print(json.dumps(output, indent=2, allow_nan=False))


if __name__ == "__main__":
    main()
