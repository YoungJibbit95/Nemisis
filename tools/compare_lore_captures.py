"""Compare two existing image or timing surveys on matched camera ticks, without launching the game."""
import argparse
import hashlib
import json
import re
from pathlib import Path

from profile_lore import camera_path, capture_frames, rebuild_summary
from report_render_work import FRAME_BUDGET_MS


def read_capture(directory):
    summary = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
    frames, paths = {}, {}
    size = tuple(map(int, summary["size"].split("x")))
    for pair in summary["pairs"]:
        scene, light = pair["map"], pair["lighting"]
        key = (scene, light)
        if key in paths:
            raise ValueError(f"{directory}: duplicate map and lighting {key}")
        paths[key] = camera_path(directory / f"{scene}-{light}-on.log", scene, light, summary["size"])
        if paths[key] != camera_path(directory / f"{scene}-{light}-off.log", scene, light, summary["size"]):
            raise ValueError(f"{directory}: control has a different camera path for {key}")
        if set(map(int, pair["frames"])) != set(capture_frames(scene)):
            raise ValueError(f"{directory}: incomplete station and LOD captures for {key}")
        for number, hashes in pair["frames"].items():
            if (hashes["different_pixels"] != 0 or hashes["on_rgb_sha256"] != hashes["off_rgb_sha256"]
                    or not re.fullmatch(r"[0-9a-f]{64}", hashes["on_rgb_sha256"])):
                raise ValueError(f"{directory}: culling control changed pixels at {key} frame {number}")
            frames[scene, light, int(number)] = hashes["on_rgb_sha256"]
    return size, paths, frames


def read_rgb(path, size, digest):
    from PIL import Image

    with Image.open(path) as source:
        image = source.convert("RGB")
    if image.size != size or hashlib.sha256(image.tobytes()).hexdigest() != digest:
        raise ValueError(f"{path}: PNG does not match the capture manifest")
    return image


def compare(before, after):
    from PIL import ImageChops, ImageStat

    size, paths, previous = read_capture(before)
    new_size, new_paths, current = read_capture(after)
    if size != new_size or paths != new_paths or previous.keys() != current.keys() or not previous:
        raise ValueError("The captures differ in size, survey paths or recorded frame IDs")
    changes = []
    for key in sorted(previous):
        scene, light, frame = key
        name = f"{scene}-{light}-{frame}.png"
        row = {"map": scene, "lighting": light, "frame": frame, "identical_rgb": previous[key] == current[key]}
        if (before / name).is_file() and (after / name).is_file():
            a = read_rgb(before / name, size, previous[key])
            b = read_rgb(after / name, size, current[key])
            diff = ImageChops.difference(a, b)
            red, green, blue = diff.split()
            maximum = ImageChops.lighter(red, ImageChops.lighter(green, blue))
            histogram = maximum.histogram()
            row["changed_pixels"] = sum(histogram[1:])
            row["pixels_with_channel_delta_over_8"] = sum(histogram[9:])
            row["mean_abs_channel_delta_8bit"] = sum(ImageStat.Stat(diff).mean) / 3
        changes.append(row)
    return {"size": list(size), "frames": changes}


def compare_timing(before, after):
    reports = [rebuild_summary(directory, verbose=False) for directory in (before, after)]
    matrices = [{(p["map"], p["lighting"], p["pair"]): p["on"] for p in report["pairs"]} for report in reports]
    size = reports[0]["size"]
    if size != reports[1]["size"] or matrices[0].keys() != matrices[1].keys():
        raise ValueError("Timing captures differ in extent or paired runs")
    records = []
    for key in sorted(matrices[0]):
        scene, light, repeat = key
        old, new = (matrix[key] for matrix in matrices)
        window = ("first_submission", "last_submission", "last_wall_submission", "measured_wall_frames")
        if (any(old[field] != new[field] for field in window)
                or camera_path(before / old["log"], scene, light, size) != camera_path(after / new["log"], scene, light, size)):
            raise ValueError(f"Changed camera path or measurement window for {key}")
        row = {"map": scene, "lighting": light, "pair": repeat}
        for role, sample in (("before", old), ("after", new)):
            row[role] = {field: sample[field] for field in ("measured_wall_frames", "paired_submissions",
                         "effective_fps", "over_165hz_budget_frames", "fraction_over_165hz")}
            row[role]["p95_ms"] = {field: sample[field]["p95"] for field in
                                   ("frame_ms", "scene_wall_ms", "renderer_wall_ms", "gpu_total_ms")}
            row[role]["frame_p99_ms"] = sample["frame_ms"]["p99"]
            row[role]["frame_max_ms"] = sample["frame_ms"]["max"]
        records.append(row)
    return {"size": size, "before_exe_sha256": reports[0]["exe_sha256"], "after_exe_sha256": reports[1]["exe_sha256"],
            "simulation_ticks_per_frame": 1, "simulation_tick_hz": 60, "culling": "on",
            "frame_budget_ms": FRAME_BUDGET_MS, "pairs": records}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--timing", action="store_true", help="compare existing timing logs with camera culling enabled")
    args = parser.parse_args()
    operation = compare_timing if args.timing else compare
    print(json.dumps(operation(args.before, args.after), indent=2))
