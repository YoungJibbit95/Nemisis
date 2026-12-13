"""Compare completed 1080p day/night recordings of the existing colony survey."""

import argparse
import hashlib
import json
import math
import re
import statistics
import sys
from dataclasses import dataclass
from pathlib import Path


WIDTH, HEIGHT = 1920, 1080
QUERY_TAIL = 2  # Vulkan reads timestamp queries when reusing one of two frame slots.
RANGE_WARMUP = 12  # kRangeProfileWarmupFrames governs range_frame emission only.
PASSED_ARGS = (
    "--map=nysa", "--map-reference-run=colony", "--profile-size=1920x1080",
    "--directional-shadows", "--material-textures",
)
GPU_PASS_NAMES = ("shadow_ms", "world_ms", "post_ms", "ui_ms")
HOST_METRIC_NAMES = ("frame_interval_ms", "between_frames_ms", "prepare_ms", "submit_to_end_ms")
WORK_NAMES = (
    "resident_instances", "culled_instances", "candidate_primitives", "culled_primitives",
    "indexed_draws", "submitted_indices", "shadow_casters", "dynamic_shadow_casters",
    "pipeline_binds", "descriptor_binds", "culled_range_indices",
)
SCENES_OF_INTEREST = ("sample_lab_south_entry", "sample_lab_north_entry", "sample_optical_bench")
ROUTE_HEADER = "game/include/nemisis/dev/LoreCameraSurvey.hpp"


@dataclass
class Capture:
    configuration: dict
    identity: dict
    camera: dict
    fov: dict
    work: dict
    scene: dict
    gpu: dict
    shadows: dict
    host: dict


def sha256(path):
    with path.open("rb") as file:
        digest = hashlib.sha256()
        for chunk in iter(lambda: file.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def survey_route(path):
    source = path.read_text(encoding="utf-8-sig")
    ticks = re.search(r"\bkSurveyShotTicks\s*=\s*(\d+)\s*;", source)
    colony = re.search(r"\bkNysaColonySurvey\s*\{\{(.*?)\}\};", source, re.S)
    names = re.findall(r'^\s*\{"([a-z_]+)",', colony[1], re.M) if colony else []
    if not ticks or int(ticks[1]) != 96 or len(names) != 13 or len(set(names)) != 13:
        raise ValueError(f"{path}: expected the 13-station colony route at 96 ticks per station")
    return tuple(names), int(ticks[1])


def count(value):
    if not value.isascii() or not value.isdecimal():
        raise ValueError(f"expected an unsigned counter, got {value!r}")
    return int(value)


def number(value):
    result = float(value)
    if not math.isfinite(result):
        raise ValueError(f"non-finite sample {value!r}")
    return result


def duration(value):
    result = number(value)
    if result < 0:
        raise ValueError(f"negative measurement {value!r}")
    return result


def bit(value):
    if value not in ("0", "1"):
        raise ValueError(f"expected 0 or 1, got {value!r}")
    return value == "1"


def capture_audit(path, phase, binary):
    audit = json.loads(path.read_text(encoding="utf-8-sig"))
    if not isinstance(audit, dict) or type(audit.get("exit_code")) is not int or audit["exit_code"] != 0:
        raise ValueError(f"{path}: capture did not exit successfully")
    command = audit.get("command")
    if not isinstance(command, list) or not all(isinstance(part, str) for part in command):
        raise ValueError(f"{path}: missing captured command")
    expected = (*PASSED_ARGS, f"--time={phase}")
    if (len(command) < len(expected) + 1 or sorted(command[-len(expected):]) != sorted(expected)
            or Path(command[-len(expected)-1]).resolve() != binary.resolve()):
        raise ValueError(f"{path}: expected that binary and exactly the colony reference flags for {phase}")
    return {"audit_sha256": sha256(path), "game_arguments": list(expected)}


def only_line(lines, prefix, optional=False):
    matches = [line[len(prefix):] for line in lines if line.startswith(prefix)]
    if not matches and optional:
        return None
    if len(matches) != 1:
        raise ValueError(f"expected one {prefix.strip()!r} record, got {len(matches)}")
    return matches[0]


def fields(record):
    values = {}
    for word in record.split():
        key, sep, value = word.partition("=")
        if not sep or not key or not value or key in values:
            raise ValueError(f"bad configuration field {word!r}")
        values[key] = value
    return values


def configuration(lines, phase):
    launch = fields(only_line(lines, "[info][game] Launch profile: "))
    expected = {"renderer": "vulkan", "require_vulkan": "true", "start_screen": "nysa", "time": phase}
    if any(launch.get(key) != value for key, value in expected.items()):
        raise ValueError(f"expected the {phase} Vulkan Nysa launch profile")
    del launch["time"]
    swapchain = only_line(lines, "[info][render] Vulkan swapchain created: ")
    extent, _, options = swapchain.partition(" ")
    if extent != f"{WIDTH}x{HEIGHT}":
        raise ValueError(f"expected {WIDTH}x{HEIGHT} drawable, got {extent!r}")
    presentation = fields(options)
    if not {"images", "present", "requested"} <= presentation.keys():
        raise ValueError("incomplete Vulkan swapchain record")
    presentation["images"] = count(presentation["images"])
    if not presentation["images"]:
        raise ValueError("Vulkan swapchain reported no images")
    shadow = fields(only_line(lines, "[info][game] Directional shadow preview: "))
    material = fields(only_line(lines, "[info][game] Material texture preview: "))
    material_budget = count(material["budget_bytes"])
    if not (bit(shadow["ready"]) and count(shadow["resolution"]) and bit(material["ready"]) and material_budget):
        raise ValueError("directional shadows and material textures must initialise")
    return {
        "launch": launch, "extent": [WIDTH, HEIGHT], "presentation": presentation,
        "device": only_line(lines, "[info][render] Vulkan physical device selected: "),
        "vulkan_runtime": only_line(lines, "[info][render] Vulkan runtime detected: "),
        "shadow_resolution": count(shadow["resolution"]),
        "material_image_budget_bytes": material_budget,
        "material_anisotropy": only_line(lines, "[info][render] Material trilinear sampler anisotropy cap: ", optional=True),
    }


def read_camera(values):
    tick, station, x, y, z, yaw, pitch = values
    return count(tick), station, *(number(value) for value in (x, y, z, yaw, pitch))


def read_scene(values):
    environment, environment_ready, shadows, lights, fog = values
    return bit(environment), bit(environment_ready), bit(shadows), count(lights), duration(fog)


def read_lod(values):
    fov, world, shadow = values
    fov = number(fov)
    if not 0 < fov < 180:
        raise ValueError(f"invalid vertical FOV {fov}")
    return fov, count(world), count(shadow)


def read_host(values):
    fixed_ticks, *measurements = values
    times = tuple(map(duration, measurements))
    if count(fixed_ticks) != 1 or times[0] <= 0 or not math.isclose(times[0], sum(times[1:]), abs_tol=0.005, rel_tol=0.0001):
        raise ValueError("invalid fixed cadence or inconsistent host timing components")
    return times


def read_capture(log_path, phase, binary, names, ticks):
    identity = capture_audit(log_path.with_name("audit.json"), phase, binary)
    payload = log_path.read_bytes()
    identity["log_sha256"] = hashlib.sha256(payload).hexdigest()
    lines = payload.decode("utf-8-sig").splitlines()
    config = configuration(lines, phase)
    parsers = {
        "survey_camera": (8, read_camera), "survey_lod": (4, read_lod),
        "render_work": (1 + len(WORK_NAMES), lambda row: tuple(map(count, row))),
        "render_scene": (6, read_scene), "render_gpu": (5, lambda row: tuple(map(duration, row))),
        "render_shadow_indices": (2, lambda row: count(row[0])),
        "range_frame": (6, read_host),
    }
    records = {key: {} for key in parsers}
    for line_number, line in enumerate(lines, start=1):
        name, sep, body = line.partition(",")
        if not sep or name not in parsers:
            continue
        try:
            values = body.split(",")
            width, parse = parsers[name]
            if len(values) != width:
                raise ValueError(f"{name} expected {width} fields, got {len(values)}")
            index = count(values[0])
            if index in records[name]:
                raise ValueError(f"duplicate {name} ID {index}")
            records[name][index] = parse(values[1:])
        except ValueError as error:
            raise ValueError(f"{log_path}:{line_number}: {error}") from error

    count_frames = len(names) * ticks
    frames = range(count_frames)
    submissions = range(1, count_frames + 1)
    for name in ("survey_camera", "survey_lod", "render_work", "render_scene", "render_shadow_indices"):
        # FOV and shadow indices are emitted on the reference production engine with LOD support.
        expected = frames if name.startswith("survey_") else submissions
        if records[name].keys() != set(expected):
            missing = sorted(set(expected) - records[name].keys())
            extra = sorted(records[name].keys() - set(expected))
            raise ValueError(f"{log_path}: incomplete {name}: missing={missing[:5]} extra={extra[:5]}")
    for frame, camera in records["survey_camera"].items():
        if camera[:2] != (frame, names[frame // ticks]):
            raise ValueError(f"{log_path}: incorrect colony tick or station at frame {frame}")
    gpu = records["render_gpu"]
    if len(gpu) < count_frames - QUERY_TAIL or len(gpu) > count_frames or gpu.keys() != set(range(1, len(gpu) + 1)):
        raise ValueError(f"{log_path}: GPU query gap or more than {QUERY_TAIL} missing terminal submissions")
    if any(work[1] <= 0 or not math.isfinite(sum(work)) for work in gpu.values()):
        raise ValueError(f"{log_path}: non-positive GPU world pass or invalid pass sum")
    host = records["range_frame"]
    if host and host.keys() != set(range(RANGE_WARMUP, count_frames)):
        raise ValueError(f"{log_path}: incomplete range_frame records after the {RANGE_WARMUP}-frame warmup")
    return Capture(config, identity, records["survey_camera"], records["survey_lod"],
                   records["render_work"], records["render_scene"], gpu, records["render_shadow_indices"], host)


def distribution(values):
    ordered = sorted(values)
    return {
        "median": statistics.median(ordered),
        "p95": ordered[math.ceil(0.95 * len(ordered)) - 1],
        "p99": ordered[math.ceil(0.99 * len(ordered)) - 1],
    }


def station_summary(run, ids):
    timed = [index for index in ids if index in run.gpu]
    host_frames = [index - 1 for index in ids if index - 1 in run.host]
    result = {
        "gpu_samples": len(timed), "submitted_frames": len(ids),
        "recorded_pass_sum_ms": distribution(sum(run.gpu[index]) for index in timed),
        "shadow_indices": distribution(run.shadows[index] for index in ids),
        "environment_ready_frames": sum(run.scene[index][1] for index in ids),
        "shadows_ready_frames": sum(run.scene[index][2] for index in ids),
        "host_wall_samples": len(host_frames),
        "host_wall_ms": {
            name: distribution(run.host[index][offset] for index in host_frames)
            for offset, name in enumerate(HOST_METRIC_NAMES)
        } if host_frames else None,
    }
    for offset, name in enumerate(GPU_PASS_NAMES):
        result[name] = distribution(run.gpu[index][offset] for index in timed)
    for offset, name in enumerate(WORK_NAMES):
        result[name] = distribution(run.work[index][offset] for index in ids)
    return result


def analyze(day, night, names, ticks):
    mismatches = [key for key, value in day.configuration.items() if night.configuration.get(key) != value]
    if mismatches:
        raise ValueError(f"incompatible Vulkan settings: {', '.join(mismatches)}")
    if day.gpu.keys() != night.gpu.keys():
        raise ValueError("day and night GPU submissions differ")
    if day.host.keys() != night.host.keys():
        raise ValueError("day and night range_frame samples differ")
    for frame, camera in day.camera.items():
        if camera != night.camera[frame] or day.fov[frame][0] != night.fov[frame][0]:
            raise ValueError(f"day and night camera or FOV differ at frame {frame} ({camera[1]})")
        if day.scene[frame + 1][0] != night.scene[frame + 1][0]:
            raise ValueError(f"day and night request different reflection settings at frame {frame}")

    stations = {}
    for i, name in enumerate(names):
        start = i * ticks
        ids = range(start + 1, start + ticks + 1)
        stations[name] = {"frames": [start, start + ticks - 1],
                          "day": station_summary(day, ids), "night": station_summary(night, ids)}
    return {
        "schema_version": 1, "configuration": day.configuration, "capture": {"day": day.identity, "night": night.identity},
        "untimed_terminal_submissions": list(range(len(day.gpu) + 1, len(day.work) + 1)),
        "camera_timeline_sha256": hashlib.sha256(json.dumps(
            [(frame, pose, day.fov[frame][0]) for frame, pose in sorted(day.camera.items())],
            separators=(",", ":")).encode()).hexdigest(),
        "host_wall_timings": bool(day.host), "stations": stations,
    }


def render_summary(report):
    print("Nysa colony at 1920x1080. GPU pass sum in ms. World draws and indices are medians.")
    print("* sample lab portals and optical bench\n")
    print(f"{'Station':28} {'GPU n':>5} {'Day med / p95 / p99':>23} {'Night med / p95 / p99':>23} {'Draws D/N':>13} {'Indices D/N':>21}")
    for name, result in report["stations"].items():
        day, night = result["day"], result["night"]
        timings = [" / ".join(f"{v:.2f}" for v in sample["recorded_pass_sum_ms"].values()) for sample in (day, night)]
        draws = f"{day['indexed_draws']['median']:g}/{night['indexed_draws']['median']:g}"
        indices = f"{day['submitted_indices']['median']:,.1f}/{night['submitted_indices']['median']:,.1f}"
        label = "* " + name if name in SCENES_OF_INTEREST else name
        print(f"{label:28} {day['gpu_samples']:5} {timings[0]:>23} {timings[1]:>23} {draws:>13} {indices:>21}")
    tail = report["untimed_terminal_submissions"]
    print(f"\nUnresolved terminal GPU queries: {len(tail)}.")
    if not report["host_wall_timings"]:
        print("Host wall timings were not reported.")
        return
    print("\nHost frame interval in ms (includes renderer waits and pacing)")
    print(f"{'Station':28} {'Host n':>6} {'Day med / p95 / p99':>23} {'Night med / p95 / p99':>23}")
    for name, result in report["stations"].items():
        day, night = result["day"], result["night"]
        timings = [" / ".join(f"{v:.2f}" for v in sample["host_wall_ms"]["frame_interval_ms"].values())
                   for sample in (day, night)]
        label = "* " + name if name in SCENES_OF_INTEREST else name
        print(f"{label:28} {day['host_wall_samples']:6} {timings[0]:>23} {timings[1]:>23}")


def revision(value):
    if not re.fullmatch(r"[0-9a-f]{40}", value):
        raise argparse.ArgumentTypeError("expected a full lowercase Git SHA")
    return value


def main(argv=None):
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--day", type=Path, required=True, help="day game log beside its audit.json")
    cli.add_argument("--night", type=Path, required=True, help="night game log beside its audit.json")
    cli.add_argument("--binary", type=Path, required=True, help="game executable used by both recordings")
    cli.add_argument("--project-root", type=Path, required=True, help="checkout used to capture both runs")
    cli.add_argument("--game-revision", type=revision, required=True)
    cli.add_argument("--engine-revision", type=revision, required=True)
    cli.add_argument("--build", required=True, help="capture build configuration and toolchain")
    cli.add_argument("--json", type=Path, help="save timings, work counters and evidence identity")
    args = cli.parse_args(argv)
    try:
        root = args.project_root
        names, ticks = survey_route(root / ROUTE_HEADER)
        day = read_capture(args.day, "day", args.binary, names, ticks)
        night = read_capture(args.night, "night", args.binary, names, ticks)
        report = analyze(day, night, names, ticks)
        report["identity"] = {
            "game_revision": args.game_revision, "engine_revision": args.engine_revision, "build": args.build,
            "executable_sha256": sha256(args.binary), "survey_source_sha256": sha256(root / ROUTE_HEADER),
            "map_sha256": sha256(root / "assets/maps/prototypes/nysa.map"),
            "catalog_sha256": sha256(root / "configs/assets/nemisis_assets.json"),
        }
        if args.json:
            args.json.write_text(json.dumps(report, indent=2, allow_nan=False) + "\n", encoding="utf-8")
        render_summary(report)
    except (OSError, ValueError, KeyError) as error:
        cli.exit(1, f"Nysa reference rejected: {error}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
