"""Join application and Vulkan CPU scopes to measured multiplayer submissions."""
import csv
import math


def extract(lines, directory, tag):
    rows = [line.split(",", 1)[1] for line in lines if line.startswith(f"match_profile_{tag},")]
    if not rows:
        return []
    with (directory / f"{tag}.csv").open("w", encoding="utf-8", newline="") as output:
        records = list(csv.reader(rows))
        csv.writer(output).writerows(records)
    names, *values = records
    if names[0] != "submitted" or len(set(names)) != len(names):
        raise ValueError(f"Invalid {tag} timing header")
    return [dict(zip(names, row, strict=True)) for row in values]


def summarize(cpu, backend, frames, team_size, force_cpu, distribution):
    if not cpu or not backend:
        raise ValueError("Missing application or Vulkan CPU profiling samples")
    submissions = {int(row[3]): int(row[0]) for row in frames}
    cpu_ids = [int(row["submitted"]) for row in cpu]
    backend_ids = [int(row["submitted"]) for row in backend if int(row["submitted"])]
    attempts = [int(row["attempted"]) for row in backend]
    if (cpu_ids != list(submissions) or backend_ids != cpu_ids or
            any(b != a + 1 for a, b in zip(attempts, attempts[1:]))):
        raise ValueError("CPU or Vulkan timings skip or repeat a measured submission or backend attempt")
    remotes = 2 * team_size - 1
    counts = ("remote_visible", "remote_moving", "remote_pose_updates", "remote_visible_moving_pose")
    for row in cpu:
        values = [int(row[name]) for name in counts]
        if (int(row["host_tick"]) != submissions[int(row["submitted"])] or
                any(value < 0 or value > remotes for value in values) or values[-1] > min(values[:-1])):
            raise ValueError(f"Invalid remote workload at submission {row['submitted']}")
    peak_moving_visible = max(int(row["remote_visible_moving_pose"]) for row in cpu)
    if team_size == 6 and peak_moving_visible < 2:
        raise ValueError("No two animated remote players moved in view simultaneously in the 6v6 window")
    palette = {field: sum(int(row[field]) for row in cpu) for field in ("local_palette_accepts", "remote_palette_accepts")}
    if force_cpu and any(palette.values()):
        raise ValueError("CPU skinning was requested, but the renderer accepted GPU palettes")

    def times(rows):
        result = {}
        for field in rows[0]:
            if field.endswith("_ms"):
                values = [float(row[field]) for row in rows]
                if any(not math.isfinite(value) or value < 0 for value in values):
                    raise ValueError(f"Invalid CPU timing in {field}")
                result[field] = distribution(values)
        return result

    return {
        "cpu_ms": times(cpu), "backend_cpu_ms": times(backend), "backend_attempts": len(backend),
        "backend_unsubmitted_attempts": len(backend) - len(backend_ids),
        "backend_unaccepted_attempts": sum(row["present_accepted"] == "0" for row in backend),
        "remote_peak": {field: max(int(row[field]) for row in cpu) for field in counts},
        "frames_with_multiple_animated_remotes_in_view": sum(int(row["remote_visible_moving_pose"]) >= 2 for row in cpu),
        "animated_vertices_submitted": {field: sum(int(row[field]) for row in cpu)
                                        for field in ("local_vertices", "remote_vertices")},
        "gpu_palette_accepts": palette,
    }
