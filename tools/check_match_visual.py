"""Capture a Helion 6v6 roster with independent Vulkan clients and UDP bots."""

import argparse
import contextlib
import heapq
import json
import math
import os
from pathlib import Path
import tempfile
import time

from profile_match import (END_TICK, MAP, SIZE, binary_info, bot_name, checkout_state, distribution, fields, file_sha256,
                           inspect_roster, launch, one_line, runtime_hashes, wait_for_exit, wait_for_line,
                           write_json)
from sdk_log import strip_screenshot_notices
from match_test_network import lagged_endpoint


LAYER = "VK_LAYER_LUNARG_screenshot"
SDK_SOURCE = "https://github.com/LunarG/VulkanTools/blob/vulkan-sdk-1.4.350.0/layersvt/screenshot.cpp"
TIERS = ("near", "medium", "far")
COLOR_LOD_CUTOFFS = (165, 80)  # NovaCore GeometryLod.hpp world thresholds.
COUNTERS = ("scene_mesh_submissions", "world_indexed_draws", "shadow_caster_draws", "shadow_dynamic_caster_draws",
            "world_indices", "world_lod_saved_indices", "shadow_mesh_indices", "shadow_lod_saved_indices")


def tier_for(pixels):
    if pixels >= COLOR_LOD_CUTOFFS[0]:
        return "near"
    if pixels >= COLOR_LOD_CUTOFFS[1]:
        return "medium"
    return "far"


def parse_visual_frames(client_log, observer_slot=11):
    frames = {}
    for line in strip_screenshot_notices(client_log).splitlines():
        if not line.startswith("match_visual_frame,"):
            continue
        entry = line.split(",")[1:]
        count = len(COUNTERS) + 2
        submission, tick, *values = map(int, entry[:count])
        if submission in frames or not 120 <= tick < 480:
            raise ValueError(f"Duplicate or out-of-window visual submission {submission}")
        remote_coverage = {}
        for pair in entry[count:]:
            slot, pixels = pair.split(":")
            slot = int(slot)
            pixels = float(pixels)
            if slot in remote_coverage or not 0 <= slot < 12 or slot == observer_slot or not math.isfinite(pixels) or pixels <= 0:
                raise ValueError(f"Invalid coverage in submission {submission}: {pair}")
            remote_coverage[slot] = {"projected_height_pixels": pixels, "tier": tier_for(pixels)}
        row = dict(zip(COUNTERS, values, strict=True))
        for name in ("world_indices", "shadow_mesh_indices", "world_lod_saved_indices", "shadow_lod_saved_indices"):
            if row[name] < 0 or row[name] % 3:
                raise ValueError(f"Invalid geometry counter in submission {submission}: {name}={row[name]}")
        row["world_triangles"] = row["world_indices"] // 3
        row["shadow_mesh_triangles"] = row["shadow_mesh_indices"] // 3
        frames[submission] = {"submission": submission, "host_tick": tick, **row, "visible_remotes": remote_coverage}
    if not frames:
        raise ValueError("Client emitted no visual telemetry; rebuild nemisis_game with the visual capture probe")
    return frames


def choose_images(captures, frames, output):
    from PIL import Image

    def tier_coverages(row, tier):
        return [remote["projected_height_pixels"] for remote in row["visible_remotes"].values()
                if remote["tier"] == tier]

    eligible = []
    for path in sorted(captures.glob("*.ppm")):
        if not path.stem.isdecimal():
            continue
        sdk_frame = int(path.stem)
        # LunarG SDK 1.4.350.0 numbers its vkQueuePresentKHR calls from zero.
        row = frames.get(sdk_frame + 1)
        if row and row["visible_remotes"] and row["world_indices"] and row["shadow_mesh_indices"]:
            eligible.append((sdk_frame, row, path))
    selected = {}
    for tier in TIERS:
        candidates = []
        for sdk_frame, row, path in eligible:
            coverage = tier_coverages(row, tier)
            if coverage and (tier == "near" or row["world_lod_saved_indices"] > 0):
                score = (len(coverage), len(row["visible_remotes"]), max(coverage), -sdk_frame)
                candidates.append((score, sdk_frame, row, path))
        if candidates:
            _, sdk_frame, row, path = max(candidates, key=lambda candidate: candidate[0])
            selected.setdefault(sdk_frame, (row, path, []))[2].append(tier)

    images = []
    for sdk_frame, (row, path, tiers) in selected.items():
        png = output / f"{'-'.join(tiers)}-submission-{row['submission']}.png"
        with Image.open(path) as image:
            if image.size != SIZE:
                raise ValueError(f"Screenshot {path.name} has unexpected size {image.size}")
            image.save(png)
        images.append({**row, "tiers_selected": tiers, "sdk_frame": sdk_frame, "filename": png.name,
                       "png_sha256": file_sha256(png)})
    return images, len(eligible)


def synchronized_views(captures, output, observers, logs):
    """Find the smallest measured host-tick span covered by all native observers."""
    from PIL import Image

    timeline = {}
    for name, view in observers.items():
        frames = parse_visual_frames(logs[name], view["slot"])
        points = []
        for path in (captures / name).glob("*.ppm"):
            if path.stem.isdecimal():
                row = frames.get(int(path.stem) + 1)
                if row and row["visible_remotes"]:
                    points.append((row["host_tick"], row["submission"], path, row))
        if not points:
            raise ValueError(f"No synchronized image candidates for {name}")
        timeline[name] = sorted(points)
    start = {name: 0 for name in timeline}
    heap = [(points[0][0], name) for name, points in timeline.items()]
    heapq.heapify(heap)
    high = max(tick for tick, _ in heap)
    best_span = math.inf
    while heap:
        low, name = heapq.heappop(heap)
        if high - low < best_span:
            best_span, best = high - low, start.copy()
        start[name] += 1
        if start[name] == len(timeline[name]):
            break
        tick = timeline[name][start[name]][0]
        high = max(high, tick)
        heapq.heappush(heap, (tick, name))
    result = {}
    for name, index in best.items():
        tick, submission, path, row = timeline[name][index]
        png = output / name / f"sync-{submission}.png"
        with Image.open(path) as image:
            if image.size != SIZE:
                raise ValueError(f"Unexpected capture size in {path}")
            image.save(png)
        result[name] = dict(slot=observers[name]["slot"], host_tick=tick, submission=submission,
                            visible_slots=sorted(row["visible_remotes"]), path=png.relative_to(output).as_posix(),
                            png_sha256=file_sha256(png))
    return {"host_tick_span": best_span, "views": result}


def retain_failed_views(output, captures, report):
    """Preserve attributed native images for diagnosis when a roster or timing gate failed."""
    logs, observers = {}, {}
    for directory in sorted(captures.glob("client*")):
        log_path = output / (directory.name + ".log")
        if not log_path.is_file():
            continue
        try:
            log = log_path.read_text(encoding="utf-8", errors="replace")
            slot = int(fields(strip_screenshot_notices(log).splitlines(), "MATCH_PROFILE ")["slot"])
            frames = parse_visual_frames(log, slot)
            destination = output / directory.name
            destination.mkdir(exist_ok=True)
            images, _ = choose_images(directory, frames, destination)
            if images:
                observers[directory.name] = {"slot": slot, "images": images}
                logs[directory.name] = log
        except (KeyError, ValueError, OSError):
            continue
    if observers:
        report["diagnostic_views"] = observers
        report["diagnostic_synchronized"] = synchronized_views(captures, output, observers, logs)


def run(args, report, captures):
    cleanup = contextlib.ExitStack()
    bot_count = 12 - args.graphical_clients
    views = ["client" if index == 0 else f"client-{index}" for index in range(args.graphical_clients)]
    deadline = time.monotonic() + args.timeout
    commands = report["commands"] = {"server": [str(args.server), "--match-test-server=0", "--bind=127.0.0.1",
         f"--round={MAP},tdm,6,100,{END_TICK // 60}"]}
    with cleanup:
        host_path = args.output / "server.log"
        host = launch(commands["server"], host_path, args.runtime_root, cleanup)
        port = int(wait_for_line(host_path, "MATCH_LISTEN ", host, deadline).split()[1])
        endpoint = report["udp_endpoint"] = f"127.0.0.1:{port}"
        def participant_endpoint(role, index):
            if args.impair_seed is None:
                return endpoint
            metrics = report.setdefault("link_conditions", {}).setdefault(role, {})
            local_port, _, _ = cleanup.enter_context(lagged_endpoint(("127.0.0.1", port),
                seed=args.impair_seed + index, metrics=metrics))
            return f"127.0.0.1:{local_port}"

        bots = {}
        for index in range(bot_count):
            role = bot_name(index)
            commands[role] = [str(args.server), f"--match-profile-bot={participant_endpoint(role, index)}"]
            log = args.output / f"{role}.log"
            bots[role] = launch(commands[role], log, args.runtime_root, cleanup)
            if wait_for_line(log, "MATCH_SLOT ", bots[role], deadline) != f"MATCH_SLOT {index}":
                raise ValueError(f"Bot failed to obtain network slot {index}")
        environment = {"NOVACORE_PRESENT_MODE": "immediate", "SDL_JOYSTICK_DIRECTINPUT": "0",
                       "NEMISIS_MATCH_VISUAL_CAPTURE": "1", "VK_INSTANCE_LAYERS": LAYER,
                       "VK_SCREENSHOT_FRAMES": ",".join(str(i) for i in range(6, args.max_sdk_frame, args.capture_every))}
        report["client_environment"] = environment
        clients = {}
        for index, view in enumerate(views):
            participant = participant_endpoint(view, bot_count + index)
            commands[view] = [str(args.client), f"--join={participant}", "--vulkan", "--profile-match"]
            view_captures = captures / view
            view_captures.mkdir()
            clients[view] = launch(commands[view], args.output / f"{view}.log", args.runtime_root, cleanup,
                                   {**os.environ, **environment, "VK_SCREENSHOT_DIR": str(view_captures)})
        processes = {"server": host, **bots, **clients}
        report["process_ids"] = {role: process.pid for role, process in processes.items()}
        wait_for_exit(processes, deadline)

    for role, links in report.get("link_conditions", {}).items():
        if any(not link["dropped"] or not link["forwarded"] or not link["relay_hold_ms"] for link in links.values()):
            raise ValueError(f"Missing impaired traffic for {role}")

    logs = {name: (args.output / f"{name}.log").read_text(encoding="utf-8", errors="replace") for name in commands}
    roster = inspect_roster(logs["server"].splitlines(), [logs[bot_name(i)].splitlines() for i in range(bot_count)], 6)
    report["roster"] = roster
    for role in (*bots, *clients):
        if one_line(strip_screenshot_notices(logs[role]).splitlines(), "MATCH_RESULT ").split() != roster["server_result"]:
            raise ValueError(f"Terminal state for {role} disagrees with authority")
    report["matched_terminal_fields_per_peer"] = len(roster["server_result"])
    inspected = {}
    for view in views:
        destination = args.output if len(views) == 1 else args.output / view
        destination.mkdir(exist_ok=True)
        inspected[view] = inspect_observer(logs[view], roster, captures / view, destination)
    slots = sorted(item["slot"] for item in inspected.values())
    if slots != list(range(bot_count, 12)):
        raise ValueError(f"Expected one independently rendered view for every remaining slot, found {slots}")
    if len(views) == 1:
        report.update(inspected[views[0]])
    else:
        report["clients"] = inspected
        report["synchronized"] = synchronized_views(captures, args.output, inspected, logs)


def inspect_observer(log, roster, captures, destination):
    lines = strip_screenshot_notices(log).splitlines()
    summary = fields(lines, "MATCH_PROFILE ")
    slot = int(summary["slot"])
    expected = {"map": MAP, "role": "network", "backend": "vulkan-world", "players": "12",
                "complete": "1", "skipped": "0", "recreates": "0", "drawable_width": str(SIZE[0]),
                "drawable_height": str(SIZE[1])}
    if any(summary.get(key) != value for key, value in expected.items()):
        raise ValueError(f"Cannot correlate capture with the full 6v6 Vulkan submission stream: {summary}")
    if not 0 <= slot < 12 or int(summary["input_ack"]) != roster["input_acks"][slot]:
        raise ValueError("Graphical participant did not match the server acknowledgement")
    device = [line.split("Vulkan backend active: ", 1)[1] for line in lines
              if "Vulkan backend active: " in line]
    if len(device) != 1:
        raise ValueError(f"Expected a single active Vulkan device, found {device}")
    frames = parse_visual_frames(log, slot)
    images, matched = choose_images(captures, frames, destination)
    seen = {remote["tier"] for row in frames.values() for remote in row["visible_remotes"].values()}
    pictured = {tier for image in images for tier in image["tiers_selected"]}
    if not images:
        raise ValueError("No saved SDK frame included verified remote geometry")
    samples = [line.split(",") for line in lines if line.startswith("match_profile_frame,") and line.split(",")[1].isdigit()]
    submission_ids = [int(row[4]) for row in samples]
    if not samples or submission_ids != list(frames) or any(b != a + 1 for a, b in zip(submission_ids, submission_ids[1:])):
        raise ValueError("Timed submissions do not match the observed visual frame stream")
    remote_ids = sorted({remote for row in frames.values() for remote in row["visible_remotes"]})
    visible_pose_frames = int(summary["visible_moving_pose_frames"])
    if not visible_pose_frames:
        raise ValueError(f"No visibly moving updated remote in slot {slot}'s profile")
    cpu = [line.split(",") for line in lines if line.startswith("match_profile_cpu,") and line.split(",")[1].isdigit()]
    if [int(row[1]) for row in cpu] != submission_ids:
        raise ValueError("Client CPU timing does not align with the observed submissions")
    gpu_ms = [float(row[3]) for row in samples if row[3]]
    return dict(cpu_work_ms=distribution(float(row[4]) for row in cpu),
                gpu_completed_ms=distribution(gpu_ms), gpu_completed_samples=len(gpu_ms), slot=slot, input_ack=int(summary["input_ack"]), visible_moving_pose_frames=visible_pose_frames,
                visible_remote_slots=remote_ids, backend=summary["backend"], device=device[0],
                wall_ms_with_capture=distribution(float(row[2]) for row in samples),
                submissions=int(summary["submitted"]), visual_telemetry_frames=len(frames),
                sdk_ppms=sum(1 for _ in captures.glob("*.ppm")), sdk_ppms_matched_with_visible_remotes=matched,
                tiers_seen=[tier for tier in TIERS if tier in seen],
                tiers_without_png=[tier for tier in TIERS if tier not in pictured], images=images)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--graphical-clients", type=int, choices=range(1, 13), default=1,
                        help="Independent Vulkan participants on the 12-player roster (default 1)")
    parser.add_argument("server", type=Path)
    parser.add_argument("client", type=Path)
    parser.add_argument("output", type=Path, help="New directory for evidence")
    parser.add_argument("--runtime-root", type=Path)
    parser.add_argument("--engine-root", type=Path)
    parser.add_argument("--impair-seed", type=int, help="Independent loss, latency and jitter for every UDP participant")
    parser.add_argument("--capture-every", type=int, default=17)
    parser.add_argument("--max-sdk-frame", type=int, default=6500)
    parser.add_argument("--timeout", type=float, default=180)
    args = parser.parse_args()
    if args.capture_every <= 0 or args.max_sdk_frame <= 6 or not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("Capture frequency, frame range and timeout must be positive")
    from PIL import Image  # Fail before launching processes if PNG conversion is unavailable.
    args.server = args.server.resolve(strict=True)
    args.client = args.client.resolve(strict=True)
    args.runtime_root = (args.runtime_root or args.client.parent).resolve(strict=True)
    args.output = args.output.resolve()
    project = Path(__file__).resolve().parents[1]
    engine = (args.engine_root or project.parent / "Novacore-Engine").resolve()
    sdk = os.environ.get("VULKAN_SDK")
    sdk_layer = Path(sdk) / "Bin" / "VkLayer_screenshot.json" if sdk else None
    sdk_info = {"root": sdk, "source": SDK_SOURCE}
    if sdk_layer and sdk_layer.is_file():
        sdk_info["manifest_sha256"] = file_sha256(sdk_layer)
        library = sdk_layer.parent / json.loads(sdk_layer.read_text(encoding="utf-8"))["layer"]["library_path"]
        if library.is_file():
            sdk_info["library_sha256"] = file_sha256(library)
    report = {"scenario": "Helion 6v6 visual evidence", "capture_mode": "visual_only", "size": SIZE,
              "impair_seed": args.impair_seed, "graphical_clients": args.graphical_clients, "headless_udp_bots": 12 - args.graphical_clients,
              "project": checkout_state(project),
              "engine": checkout_state(engine), "server": binary_info(args.server), "client": binary_info(args.client),
              "runtime_root": str(args.runtime_root), "runtime_sha256": runtime_hashes(args.runtime_root, args.client),
              "sdk": sdk_info, "pillow": Image.__version__,
              "sdk_to_submission": "SDK frame + 1; one swapchain and no skips or recreates",
              "color_lod_cutoffs_pixels": dict(zip(TIERS[:2], COLOR_LOD_CUTOFFS, strict=True)),
              "coverage": "projected world-mesh height, gated by the profile's pose and line-of-sight probe"}
    args.output.mkdir(parents=True, exist_ok=False)
    try:
        with tempfile.TemporaryDirectory(prefix="nemisis-6v6-sdk-") as directory:
            capture_root = Path(directory)
            try:
                run(args, report, capture_root)
            except (OSError, ValueError, TimeoutError):
                try:
                    retain_failed_views(args.output, capture_root, report)
                except (OSError, ValueError) as image_error:
                    report["diagnostic_image_error"] = str(image_error)
                raise
        after = runtime_hashes(args.runtime_root, args.client)
        report["runtime_files_changed"] = sorted(name for name in after.keys() | report["runtime_sha256"].keys()
            if after.get(name) != report["runtime_sha256"].get(name))
        if (report["runtime_files_changed"] or file_sha256(args.client) != report["client"]["sha256"] or
                file_sha256(args.server) != report["server"]["sha256"]):
            raise ValueError("The runtime or executables changed during visual capture")
    except (OSError, ValueError, TimeoutError) as error:
        report["error"] = str(error)
        raise SystemExit(str(error))
    finally:
        write_json(args.output / "summary.json", report)
    if args.graphical_clients == 1:
        print(json.dumps({"images": [item["filename"] for item in report["images"]],
                          "tiers_without_png": report["tiers_without_png"]}))
    else:
        print(f"Completed 6v6 from {args.graphical_clients} independent Vulkan clients. See {args.output / 'summary.json'}")


if __name__ == "__main__":
    main()
