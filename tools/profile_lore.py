"""Compare camera culling on matched day/night survey frames from the same Vulkan executable."""
import argparse
import hashlib
import json
import math
import os
import re
import subprocess
import tempfile
from pathlib import Path

from report_render_work import render_report
from sdk_log import strip_screenshot_notices

STATIONS = {
    "helion": ("customs_lane", "wreck_tear", "cargo_crane", "customs_door_light", "wreck_lod"),
    "nysa": ("lab_gate", "field_leaves", "field_roots", "salvage", "field_lod"),
}


def arguments(executable, scene, light, size, mode):
    command = [str(executable), f"--map={scene}", f"--time={light}", "--map-reference-run=survey",
               f"--profile-size={size}"]
    if mode == "off":
        command.append("--profile-no-frustum")
    return command


def capture_frames(scene):
    # The adjacent LOD frames straddle the authored 22 m switch for each map.
    lod_frames = (426, 427) if scene == "nysa" else (425, 426)
    return (88, 184, 280, 376, *lod_frames, 472)


def compare_images(executable, destination, scene, light, size):
    from PIL import Image, ImageChops

    frames = capture_frames(scene)
    examples = {("nysa", "day"): 184, ("nysa", "night"): 88,
                ("helion", "day"): 280, ("helion", "night"): 376}
    results = {}
    with tempfile.TemporaryDirectory() as temp:
        base = Path(temp)
        paths = {}
        for mode in ("on", "off"):
            directory = base / mode
            directory.mkdir()
            env = {**os.environ, "VK_INSTANCE_LAYERS": "VK_LAYER_LUNARG_screenshot",
                   "VK_SCREENSHOT_DIR": str(directory), "VK_SCREENSHOT_FRAMES": ",".join(map(str, frames))}
            path = destination / f"{scene}-{light}-{mode}.log"
            with path.open("wb") as log:
                subprocess.run(arguments(executable, scene, light, size, mode), cwd=executable.parent,
                               stdout=log, stderr=subprocess.STDOUT, env=env, check=True, timeout=240)
            paths[mode] = camera_path(path, scene, light, size)
        if paths["on"] != paths["off"]:
            raise ValueError(f"Camera paths differ in the {scene} {light} capture")
        for frame in frames:
            with Image.open(base / "on" / f"{frame}.ppm") as actual, Image.open(base / "off" / f"{frame}.ppm") as control:
                if actual.size != control.size or actual.size != tuple(map(int, size.split("x"))):
                    raise ValueError(f"Unexpected capture size for {scene} {frame}")
                channels = ImageChops.difference(actual, control).split()
                mask = ImageChops.lighter(channels[0], ImageChops.lighter(channels[1], channels[2]))
                results[frame] = {"different_pixels": actual.width * actual.height - mask.histogram()[0],
                                  "on_rgb_sha256": hashlib.sha256(actual.tobytes()).hexdigest(),
                                  "off_rgb_sha256": hashlib.sha256(control.tobytes()).hexdigest()}
                if results[frame]["different_pixels"] or frame == examples[scene, light]:
                    actual.save(destination / f"{scene}-{light}-{frame}.png")
                if results[frame]["different_pixels"]:
                    control.save(destination / f"{scene}-{light}-{frame}-control.png")
    return {"map": scene, "lighting": light, "frames": results}


def camera_path(log, scene, light, size):
    content = log.read_text(encoding="utf-8", errors="replace")
    lines = strip_screenshot_notices(content).splitlines()
    launches = [line.split("Launch profile: ", 1)[1].split() for line in lines if "Launch profile: " in line]
    extents = [match[1] for line in lines if (match := re.search(r"Vulkan swapchain created: (\d+x\d+)\b", line))]
    if (len(launches) != 1 or not {f"start_screen={scene}", f"time={light}", "renderer=vulkan"}.issubset(launches[0])
            or extents != [size]):
        raise ValueError(f"{log}: launch map, lighting or swapchain does not match {scene} {light} {size}")
    frames = [line for line in lines if line.startswith("survey_camera,")]
    if len(frames) != 480:
        raise ValueError(f"{log}: incomplete five-station camera survey")
    for index, frame in enumerate(frames):
        _, number, tick, station, *pose = frame.split(",")
        if (int(number) != index or int(tick) != index or station != STATIONS[scene][index // 96]
                or len(pose) != 5 or not all(math.isfinite(float(component)) for component in pose)):
            raise ValueError(f"{log}: invalid camera sample at frame {index}")
    return frames


def run_pair(executable, destination, scene, light, size, repeat):
    logs = {}
    for mode in (("on", "off") if repeat % 2 else ("off", "on")):
        log = destination / f"{scene}-{light}-{repeat}-{mode}.log"
        command = arguments(executable, scene, light, size, mode)
        with log.open("wb") as output:
            subprocess.run(command, cwd=executable.parent, stdout=output,
                           stderr=subprocess.STDOUT, check=True, timeout=240)
        logs[mode] = log
    return summarize_pair(logs, scene, light, size, repeat)


def summarize_pair(logs, scene, light, size, repeat, *, verbose=True):
    if camera_path(logs["on"], scene, light, size) != camera_path(logs["off"], scene, light, size):
        raise ValueError(f"Camera path changed in {logs}")

    # Start both reports after the requested environment is ready in BOTH runs.
    reports = {mode: render_report(log, 12) for mode, log in logs.items()}
    first = max(report["first_submission"] for report in reports.values())
    for mode, report in reports.items():
        trim = first - report["first_submission"]
        if trim:
            aligned = render_report(logs[mode], first - 1)
            aligned["initial_environment_wait_frames"] = report["initial_environment_wait_frames"]
            reports[mode] = aligned
        reports[mode]["comparison_trim_frames"] = trim
    a, b = reports["on"], reports["off"]
    if (a["first_submission"] != b["first_submission"] or a["paired_submissions"] != b["paired_submissions"]
            or a["last_submission"] != b["last_submission"]
            or any(r["first_wall_record"] != 13 or r["last_wall_submission"] != 480
                   or r["unretired_gpu_tail_frames"] > 2 for r in (a, b))
            or a["shadow_ready_frames"] != b["shadow_ready_frames"]
            or not a["culled_primitives"]["max"] or b["culled_primitives"]["max"] != 0):
        raise ValueError(f"Invalid culling control or unmatched submissions in {logs}")
    if verbose:
        print(f"{scene} {light} pair {repeat}: {a['measured_wall_frames']} wall / {a['paired_submissions']} GPU, "
              f"wall p95 {b['frame_ms']['p95']:.2f} -> {a['frame_ms']['p95']:.2f} ms, "
              f"GPU p50 {b['gpu_total_ms']['p50']:.2f} -> {a['gpu_total_ms']['p50']:.2f} ms", flush=True)
    return {"map": scene, "lighting": light, "pair": repeat, **reports}


def rebuild_summary(directory, *, verbose=True):
    """Re-read a timing capture without using the currently installed game binary."""
    original = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
    checksum, size = original["exe_sha256"], original["size"]
    if not re.fullmatch(r"[0-9a-f]{64}", checksum) or not original["pairs"]:
        raise ValueError(f"{directory}: incomplete timing capture metadata")
    reports, seen = [], set()
    for pair in original["pairs"]:
        scene, light, repeat = pair["map"], pair["lighting"], pair["pair"]
        key = (scene, light, repeat)
        if scene not in STATIONS or light not in ("day", "night") or repeat < 1 or key in seen:
            raise ValueError(f"{directory}: invalid recorded pair {key}")
        seen.add(key)
        logs = {mode: directory / f"{scene}-{light}-{repeat}-{mode}.log" for mode in ("on", "off")}
        reports.append(summarize_pair(logs, scene, light, size, repeat, verbose=verbose))
    return {"exe_sha256": checksum, "size": size, "pairs": reports}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="game executable, or timing capture directory with --read-logs")
    parser.add_argument("output", type=Path, help="new output directory")
    parser.add_argument("--read-logs", action="store_true", help="recalculate all recorded pairs without starting the game")
    parser.add_argument("--maps", nargs="+", choices=["helion", "nysa"], default=["helion", "nysa"])
    parser.add_argument("--lighting", nargs="+", choices=["day", "night"], default=["day", "night"])
    parser.add_argument("--pairs", type=int, default=2)
    parser.add_argument("--size", default="1920x1080")
    parser.add_argument("--images", action="store_true", help="pixel comparison using the Vulkan SDK screenshot layer instead of timing")
    args = parser.parse_args()
    if args.read_logs:
        if args.images:
            parser.error("--read-logs needs timing logs")
        report = rebuild_summary(args.source)
        args.output.mkdir(parents=True, exist_ok=False)
        (args.output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        raise SystemExit(0)
    if args.pairs < 1:
        parser.error("--pairs must be positive")
    executable = args.source.resolve(strict=True)
    args.output.mkdir(parents=True, exist_ok=False)
    report = {"exe_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(), "size": args.size, "pairs": []}
    if args.images:
        for scene in args.maps:
            for light in args.lighting:
                report["pairs"].append(compare_images(executable, args.output, scene, light, args.size))
                (args.output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        differences = any(frame["different_pixels"] for pair in report["pairs"] for frame in pair["frames"].values())
        raise SystemExit(1 if differences else 0)
    for repeat in range(1, args.pairs + 1):
        for scene in args.maps:
            for light in args.lighting:
                report["pairs"].append(run_pair(executable, args.output, scene, light, args.size, repeat))
                (args.output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
