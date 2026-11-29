"""Measure the 1080p Helion duel or 6v6 match with one Vulkan client and real UDP peers."""

import argparse
import contextlib
import csv
import hashlib
import json
import math
import os
import platform
import re
import statistics
import struct
import subprocess
import time
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import unquote

import profile_match_cpu
from analyze_match_frames import analyze as analyze_frame_cohorts


SIZE = (1920, 1080)
FIRST_TICK, LAST_TICK, END_TICK = 120, 479, 600
FRAME_BUDGET_MS = 1000 / 165
MAP = "helion"
PRESENT_REQUEST = "immediate"
FRAME_COLUMNS = (
    "host_tick", "wall_ms", "gpu_ms", "submitted", "drawable_width", "drawable_height",
    "remote_visible", "remote_moving", "remote_pose_updated",
)
GPU_PASS_COLUMNS = ("submitted", "shadow_ms", "world_ms", "post_ms", "ui_ms")
PRESENT_MODE = re.compile(r"\bpresent=(\w+)", re.IGNORECASE)
REQUESTED_MODE = re.compile(r"\brequested=(\w+)", re.IGNORECASE)


class CombatWorkloadRejected(ValueError):
    """A completed round lacked the requested authoritative combat activity."""


@dataclass(frozen=True)
class Frame:
    host_tick: int
    wall_ms: float
    gpu_ms: float | None
    submission_id: int
    width: int
    height: int
    remote_visible: int
    remote_moving: int
    remote_pose_updated: int


def launch(command, log_path, runtime_root, cleanup, environment=None):
    with log_path.open("wb") as log:
        process = subprocess.Popen(
            command, cwd=runtime_root, env=environment, stdin=subprocess.DEVNULL,
            stdout=log, stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
        )

    def stop():
        if process.poll() is None:
            process.kill()
        process.wait(timeout=5)

    cleanup.callback(stop)
    return process


def wait_for_line(path, prefix, process, deadline):
    while True:
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith(prefix):
                return line
        if process.poll() is not None:
            raise ValueError(f"{path.name} exited ({process.returncode}) before {prefix}")
        if time.monotonic() >= deadline:
            raise TimeoutError(f"{path.name} timed out waiting for {prefix}")
        time.sleep(0.05)


def wait_for_exit(processes, deadline):
    while True:
        codes = {name: process.poll() for name, process in processes.items()}
        failed = [name for name, code in codes.items() if code not in (0, None)]
        if failed:
            raise ValueError(", ".join(f"{name} exited {codes[name]}" for name in failed))
        if all(code == 0 for code in codes.values()):
            return
        if time.monotonic() >= deadline:
            raise TimeoutError(f"Match profile processes timed out: {codes}")
        time.sleep(0.05)


def one_line(lines, prefix):
    matches = [line[len(prefix):] for line in lines if line.startswith(prefix)]
    if len(matches) != 1:
        raise ValueError(f"Expected one {prefix.strip()} record, got {len(matches)}")
    return matches[0]


def fields(lines, prefix):
    return dict(value.split("=", 1) for value in one_line(lines, prefix).split())


def write_raw_rows(lines, path, prefix, columns):
    rows = list(csv.reader(
        line.split(",", 1)[1] for line in lines if line.startswith(prefix)
    ))
    if rows and prefix == "match_profile_gpu," and len(rows[0]) == len(columns) + 1:
        columns = (*columns, "skinning_ms")
    if rows and tuple(rows[0]) == columns:
        rows.pop(0)
    with path.open("w", encoding="utf-8", newline="") as destination:
        writer = csv.writer(destination)
        writer.writerow(columns)
        writer.writerows(rows)
    return rows


def inspect_frames(rows, gpu_rows, summary):
    frames = []
    previous_submission = 0
    previous_tick = FIRST_TICK
    for row in rows:
        tick, wall, gpu, *flags = row
        frame = Frame(int(tick), float(wall), float(gpu) if gpu else None, *map(int, flags))
        if (not math.isfinite(frame.wall_ms) or frame.wall_ms <= 0
                or (frame.gpu_ms is not None and
                    (not math.isfinite(frame.gpu_ms) or frame.gpu_ms <= 0))
                or any(flag not in (0, 1) for flag in (
                    frame.remote_visible, frame.remote_moving, frame.remote_pose_updated
                ))
                or (frame.width, frame.height) != SIZE
                or frame.submission_id <= previous_submission
                or not previous_tick <= frame.host_tick <= LAST_TICK):
            raise ValueError(f"Invalid profile frame: {row}")
        previous_submission = frame.submission_id
        previous_tick = frame.host_tick
        frames.append(frame)

    ticks = {frame.host_tick for frame in frames}
    if not ticks or any(b.submission_id != a.submission_id + 1 for a, b in zip(frames, frames[1:])):
        raise ValueError("Measured submissions are empty or discontinuous")
    bracket_fields = ("before_window_tick", "before_window_submission", "after_window_tick", "after_window_submission")
    brackets = {field: int(summary[field]) for field in bracket_fields if field in summary}
    if brackets:
        if (len(brackets) != len(bracket_fields) or not 0 <= brackets["before_window_tick"] < FIRST_TICK
                or brackets["after_window_tick"] <= LAST_TICK or brackets["before_window_submission"] != frames[0].submission_id - 1
                or brackets["after_window_submission"] != frames[-1].submission_id + 1):
            raise ValueError(f"Adjacent submits do not bracket the configured profile window: {brackets}")
    elif min(ticks) > FIRST_TICK + 2 or max(ticks) < LAST_TICK - 2:
        raise ValueError("Legacy samples missing a window edge lack adjacent submissions to verify it")
    gpu_frames = [frame for frame in frames if frame.gpu_ms is not None]
    if len({frame.host_tick for frame in gpu_frames}) < 2:
        raise ValueError("Missing completed GPU timestamp samples across the measurement window")
    moving_visible = [frame for frame in frames if frame.remote_visible and frame.remote_moving]
    moving_pose_updates = sum(frame.remote_pose_updated for frame in moving_visible)
    if len({frame.host_tick for frame in moving_visible}) < 2 or not moving_pose_updates:
        raise ValueError("Missing an animated remote opponent moving in view during measurement")

    counts = {
        "frames": len(frames), "gpu_samples": len(gpu_frames), "visible_moving_pose_frames": moving_pose_updates,
    }
    submitted = int(summary.get("submitted", -1))
    skipped = int(summary.get("skipped", -1))
    if (any(int(summary.get(key, -1)) != value for key, value in counts.items())
            or submitted < previous_submission or skipped < 0):
        raise ValueError(f"Client frame counts disagree with raw rows: {counts}")
    wall = distribution(frame.wall_ms for frame in frames)
    gpu = distribution(frame.gpu_ms for frame in gpu_frames)
    return {
        **counts,
        "first_observed_host_tick": min(ticks),
        "last_observed_host_tick": max(ticks),
        "distinct_host_ticks": len(ticks),
        "largest_host_tick_gap": max((b.host_tick - a.host_tick for a, b in zip(frames, frames[1:])), default=0),
        "first_tick_offset": min(ticks) - FIRST_TICK, "last_tick_offset": LAST_TICK - max(ticks),
        "measured_wall_sum_ms": math.fsum(frame.wall_ms for frame in frames),
        "window_validation": "adjacent_submissions" if brackets else "legacy_two_tick_edges",
        "window_brackets": brackets,
        "total_client_submitted_frames": submitted,
        "total_client_skipped_frames": skipped,
        "remote_visible_frames": sum(frame.remote_visible for frame in frames),
        "remote_moving_visible_frames": len(moving_visible),
        "gpu_sample_fraction_of_submissions": len(gpu_frames) / len(frames),
        "gpu_unpaired_submissions": len(frames) - len(gpu_frames),
        "wall_frame_ms": wall,
        "gpu_frame_ms": gpu,
        "gpu_pass_ms": inspect_gpu_passes(gpu_rows, gpu_frames),
        "mean_wall_fps": 1000 / wall["mean"],
    }


def inspect_gpu_passes(rows, gpu_frames):
    totals = {frame.submission_id: frame.gpu_ms for frame in gpu_frames}
    passes = {}
    for row in rows:
        submitted, *parts = row
        if len(parts) not in (4, 5) or (passes and len(parts) != len(next(iter(passes.values())))):
            raise ValueError(f"Inconsistent GPU pass columns: {row}")
        submission = int(submitted)
        timings = tuple(map(float, parts))
        if (submission in passes or submission not in totals
                or any(not math.isfinite(value) or value < 0 for value in timings)):
            raise ValueError(f"Invalid GPU pass sample: {row}")
        # The client prints the sum and its four operands independently at six significant digits.
        if not math.isclose(math.fsum(timings), totals[submission], rel_tol=1e-5, abs_tol=1e-6):
            raise ValueError(f"GPU pass sum disagrees with frame timestamp for submission {submission}")
        passes[submission] = timings
    if passes.keys() != totals.keys():
        raise ValueError(f"Missing GPU pass data for {len(totals.keys() - passes.keys())} paired submissions")
    return {
        field: distribution(timing[index] for timing in passes.values())
        for index, field in enumerate((*GPU_PASS_COLUMNS[1:], "skinning_ms")[:len(next(iter(passes.values())))])
    }


def distribution(values):
    samples = sorted(values)
    over_budget = sum(sample > FRAME_BUDGET_MS for sample in samples)
    return {
        "samples": len(samples),
        "mean": statistics.fmean(samples),
        **{name: samples[math.ceil(len(samples) * fraction) - 1]
           for name, fraction in (("p50", .50), ("p95", .95), ("p99", .99), ("p99_9", .999))},
        "max": samples[-1],
        "over_165_hz_budget": over_budget,
        "fraction_over_165_hz_budget": over_budget / len(samples),
    }


def presentation(lines, requested=PRESENT_REQUEST):
    modes = set()
    requests = set()
    for line in lines:
        if "Vulkan swapchain created:" not in line:
            continue
        match = PRESENT_MODE.search(line)
        if match:
            modes.add(match[1].lower().removeprefix("vk_present_mode_").removesuffix("_khr"))
        request = REQUESTED_MODE.search(line)
        if request:
            requests.add(request[1].lower())
    if len(modes) > 1:
        raise ValueError(f"Swapchain presentation mode changed during the run: {sorted(modes)}")
    if requests and requests != {requested}:
        raise ValueError(f"Renderer present-mode request differs from {requested}: {sorted(requests)}")
    actual = next(iter(modes), "unknown")
    preferred = "mailbox" if requested == "auto" else requested
    return {
        "present_mode_actual": actual,
        "present_mode_renderer_requested": next(iter(requests), "unknown"),
        "present_mode_fallback": actual != preferred if actual != "unknown" else None,
    }


def inspect_snapshot_work(host, players):
    stats = fields(host, "MATCH_STATS ")
    ticks, packets, total, largest = (int(stats[name]) for name in ("ticks", "datagrams", "snapshot_bytes", "max_datagram"))
    # Playing broadcasts every second tick to each connected peer. Start and finish can add sends.
    if (ticks != END_TICK or packets < players * (END_TICK // 2) or packets % players or
            not 0 < largest <= 1200 or not largest <= total <= packets * largest):
        raise ValueError(f"Invalid authoritative snapshot work for {players} peers: {stats}")
    return stats


def inspect_roster(host, bots, team_size, combat_duel=False):
    players = 2 * team_size
    mode = "duel" if team_size == 1 else "tdm"
    if one_line(host, "MATCH_ROUND ") != f"{MAP} {mode} {team_size}":
        raise ValueError("Unexpected authoritative round")
    result = one_line(host, "MATCH_RESULT ").split()
    if len(result) != 2 + 10 * players or tuple(map(int, result[:2])) != (END_TICK, 0):
        raise ValueError("Authoritative round did not finish by timer after 600 ticks")
    acknowledgements = [int(result[2 + 8 * slot + 4]) for slot in range(players)]
    if min(acknowledgements) <= 0:
        raise ValueError("A player had no acknowledged input")
    routes = []
    for slot, lines in enumerate(bots):
        if one_line(lines, "MATCH_SLOT ") != str(slot):
            raise ValueError(f"Unexpected network slot for bot {slot}")
        label = "MATCH_COMBAT" if combat_duel else "MATCH_PROFILE"
        finish = fields(lines, f"{label}_FINISH ")
        route = fields(lines, f"{label}_ROUTE ")
        distance = float(route["distance_m"])
        first, last, samples = int(route["first_tick"]), int(route["last_tick"]), int(route["samples"])
        moving, visible, both = (int(route[field]) for field in ("moving", "visible", "moving_visible"))
        # A few isolated snapshots cannot establish activity across a six-second workload.
        expected_snapshots = (LAST_TICK - FIRST_TICK + 1) // 2
        if (not FIRST_TICK <= first < last <= LAST_TICK or not expected_snapshots // 2 <= samples <= last - first + 1
                or not 1 <= both <= min(moving, visible) or max(moving, visible) > samples):
            raise ValueError(f"Invalid observed bot window: {route}")
        if "before_window_tick" in route or "after_window_tick" in route:
            if not (0 < int(route["before_window_tick"]) < FIRST_TICK and int(route["after_window_tick"]) > LAST_TICK):
                raise ValueError(f"Missing adjacent bot snapshots: {route}")
            route["window_evidence"] = "adjacent_snapshot_ticks"
        elif first <= FIRST_TICK + 2 and last >= LAST_TICK - 2:
            route["window_evidence"] = "legacy_two_tick_edges"
        elif first <= FIRST_TICK + 4 and last >= LAST_TICK - 4:
            # The server sends one UDP snapshot every two ticks. A single lost
            # edge snapshot is tolerable in dense bot activity telemetry. The
            # independent graphical submission window remains strictly verified.
            route["window_evidence"] = "legacy_one_missing_edge_snapshot"
        else:
            raise ValueError(f"Unverified bot route edges: {route}")
        if (finish["interrupted"] != "0" or int(finish["tick"]) != END_TICK or int(finish["ack"]) != acknowledgements[slot]
                or int(route["slot"]) != slot or not math.isfinite(distance) or distance <= 0):
            raise ValueError(f"Bot {slot} did not finish with movement and sight of its opponent: {route}")
        routes.append(route)
    report = {"server_result": result, "input_acks": acknowledgements, "bot_routes": routes,
              "server_stats": inspect_snapshot_work(host, players)}
    if team_size == 6 or combat_duel:
        ready = fields(host, "MATCH_ROSTER ")
        if ready != {"team0": str(team_size), "team1": str(team_size), "ready": str(players)}:
            raise ValueError(f"Unexpected server roster: {ready}")
        combat = [dict(pair.split("=", 1) for pair in line.split()[1:])
                  for line in host if line.startswith("MATCH_WINDOW_COMBAT ")]
        if (len(combat) != players or any(int(row["slot"]) != slot or int(row["shots"]) <= 0
                or not 0 <= int(row["hits"]) <= int(row["shots"]) for slot, row in enumerate(combat))):
            raise CombatWorkloadRejected(f"Missing authoritative combat during the measured interval: {combat}")
        if any(sum(int(row["hits"]) for row in combat[team::2]) == 0 for team in range(2)):
            raise CombatWorkloadRejected("Both teams must land authoritative hits during the measurement")
        report.update(ready_roster=ready, measured_combat=combat)
    return report


def inspect_run(logs, rows, gpu_rows, team_size=1, combat_duel=False, present_mode=PRESENT_REQUEST):
    client, host = logs["client"], logs["server"]
    graphical_slot = 2 * team_size - 1
    bots = [logs[bot_name(slot)] for slot in range(graphical_slot)]
    roster = inspect_roster(host, bots, team_size, combat_duel)
    summary = fields(client, "MATCH_PROFILE ")
    expected = {
        "map": MAP, "role": "network", "backend": "vulkan-world", "settings": "builtin", "slot": str(graphical_slot),
        "warmup_ticks": str(FIRST_TICK), "sample_first_tick": str(FIRST_TICK), "sample_last_tick": str(LAST_TICK),
        "drawable_width": str(SIZE[0]), "drawable_height": str(SIZE[1]), "complete": "1",
    }
    if team_size > 1:
        expected.update(team_size=str(team_size), players=str(team_size * 2))
    if combat_duel:
        expected["scripted_combat"] = "1"
    mismatch = {key: (value, summary.get(key)) for key, value in expected.items() if summary.get(key) != value}
    if mismatch or not 0 <= int(summary.get("ready_tick", -1)) < FIRST_TICK:
        raise ValueError(f"Client profile did not match the requested workload: {mismatch or summary}")
    if int(summary.get("input_ack", 0)) != roster["input_acks"][graphical_slot]:
        raise ValueError("Graphical client input acknowledgement disagrees with the server")
    devices = [line.split("Vulkan backend active: ", 1)[1]
               for line in client if "Vulkan backend active: " in line]
    if len(devices) != 1:
        raise ValueError("Expected one active Vulkan device in the client log")
    return {
        "client_report": summary,
        "bot_route": roster["bot_routes"][0],
        **roster,
        "vulkan_device": devices[0],
        "graphics_log": [line for line in client if any(marker in line for marker in (
            "Vulkan runtime detected:", "Vulkan swapchain created:", "Launch profile:",
            "Material texture preview:", "Directional shadow preview:",
        ))],
        **presentation(client, present_mode),
        **inspect_frames(rows, gpu_rows, summary),
    }


def bot_name(slot):
    return "bot" if slot == 0 else f"bot-{slot:02d}"


def launch_bots(server_exe, endpoint, count, root, directory, commands, cleanup, deadline, combat_duel=False):
    bots = {}
    for slot in range(count):
        role = bot_name(slot)
        bot_kind = "--match-combat-bot" if combat_duel else "--match-profile-bot"
        commands[role] = [str(server_exe), f"{bot_kind}={endpoint}"]
        log = directory / f"{role}.log"
        bots[role] = launch(commands[role], log, root, cleanup)
        if wait_for_line(log, "MATCH_SLOT ", bots[role], deadline) != f"MATCH_SLOT {slot}":
            raise ValueError(f"Bot failed to obtain network slot {slot}")
    return bots


def run_match(args, directory, record):
    count = 2 * args.team_size - 1
    combat_duel = args.team_size == 1 and not args.no_combat
    roles = ["server", "client", *(bot_name(i) for i in range(count))]
    paths = {role: directory / f"{role}.log" for role in roles}
    started = time.monotonic()
    deadline = started + args.timeout
    record["present_mode_requested"] = args.present_mode
    record["commands"] = commands = {
        "server": [str(args.server), "--match-test-server=0", "--bind=127.0.0.1",
                   f"--round={MAP},{'duel' if args.team_size == 1 else 'tdm'},{args.team_size},100,{END_TICK // 60}"],
    }
    try:
        with contextlib.ExitStack() as cleanup:
            server = launch(commands["server"], paths["server"], args.runtime_root, cleanup)
            port = int(wait_for_line(paths["server"], "MATCH_LISTEN ", server, deadline).split()[1])
            if not 1 <= port <= 65535:
                raise ValueError(f"Host did not bind a usable UDP port: {port}")
            endpoint = f"127.0.0.1:{port}"
            record["udp_endpoint"] = endpoint
            bots = launch_bots(args.server, endpoint, count, args.runtime_root, directory, commands, cleanup,
                               deadline, combat_duel)
            commands["client"] = [str(args.client), f"--join={endpoint}", "--vulkan", "--profile-match"]
            if combat_duel:
                commands["client"].append("--profile-match-combat")
            if args.cpu_skinning:
                commands["client"].append("--cpu-skinning")
            environment = {**os.environ, "NOVACORE_PRESENT_MODE": args.present_mode}
            if os.name == "nt":
                # Scripted clients have no physical controller. USB enumeration can
                # block the first SDL input poll before the network round begins.
                environment["SDL_JOYSTICK_DIRECTINPUT"] = "0"
                record["sdl_joystick_directinput"] = environment["SDL_JOYSTICK_DIRECTINPUT"]
            client = launch(commands["client"], paths["client"], args.runtime_root, cleanup, environment)
            wait_for_exit({"server": server, **bots, "client": client}, deadline)
    finally:
        record["duration_seconds"] = time.monotonic() - started
        logs = {role: path.read_text(encoding="utf-8", errors="replace").splitlines() if path.exists() else []
                for role, path in paths.items()}
        rows = write_raw_rows(logs["client"], directory / "frametimes.csv", "match_profile_frame,", FRAME_COLUMNS)
        gpu_rows = write_raw_rows(logs["client"], directory / "gpu_passes.csv", "match_profile_gpu,", GPU_PASS_COLUMNS)
        cpu = profile_match_cpu.extract(logs["client"], directory, "cpu")
        backend = profile_match_cpu.extract(logs["client"], directory, "backend")
    record.update(inspect_run(logs, rows, gpu_rows, args.team_size, combat_duel, args.present_mode))
    record.update(profile_match_cpu.summarize(cpu, backend, rows, args.team_size, args.cpu_skinning, distribution))
    write_json(directory / "frame_cohorts.json", analyze_frame_cohorts(directory))


def checkout_state(path):
    try:
        revision = subprocess.check_output(
            ["git", "-C", path, "rev-parse", "HEAD"], text=True, stderr=subprocess.DEVNULL
        ).strip()
        dirty = bool(subprocess.check_output(
            ["git", "-C", path, "status", "--porcelain"], text=True, stderr=subprocess.DEVNULL
        ).strip())
        return {"path": str(path), "head": revision, "dirty": dirty}
    except (OSError, subprocess.CalledProcessError):
        return {"path": str(path), "head": None, "dirty": None}


def file_sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def gltf_dependencies(asset):
    if asset.suffix.lower() == ".glb":
        with asset.open("rb") as source:
            header = source.read(20)
            if len(header) != 20 or header[:4] != b"glTF" or header[16:20] != b"JSON":
                raise ValueError(f"Invalid cooked glTF container: {asset}")
            length = struct.unpack_from("<I", header, 12)[0]
            document = json.loads(source.read(length))
    elif asset.suffix.lower() == ".gltf":
        document = json.loads(asset.read_text(encoding="utf-8"))
    else:
        return []
    uris = (entry.get("uri") for field in ("buffers", "images") for entry in document.get(field, ()))
    return [asset.parent / unquote(uri) for uri in uris if uri and not uri.startswith("data:")]


def runtime_hashes(root, executable=None):
    inputs = [
        root / relative for relative in (
            "assets/maps/prototypes/helion.map", "assets/maps/multiplayer/helion.match",
            "configs/assets/nemisis_assets.json", "configs/render/dev_range_render.json",
            "configs/maps/duel/helion.json", "configs/movement/player_movement.json",
            "configs/weapons/core_trio.json",
        )
    ]
    inputs.extend(root.glob("assets/generated/lore_maps/map_helion*"))
    rooted = {path.relative_to(root).as_posix(): path for path in inputs if path.is_file()}
    if executable is not None:
        # NovaCore opens SPIR-V files at runtime from its CMake binary directory.
        for build_root in (executable.parent, executable.parent.parent):
            shader_root = build_root / "Novacore-Engine/generated/novacore/shaders"
            if shader_root.is_dir():
                for path in shader_root.glob("*.spv"):
                    rooted["novacore-shaders/" + path.name] = path
                break
    # The game first checks its working directory, then its generated build assets.
    candidates = [root] if executable is None else [root, executable.parent, executable.parent.parent]
    ready = Path("project-fps-candidate/ready_assets.json")
    assets_root = next((candidate for candidate in candidates if (candidate / ready).is_file()), None)
    if assets_root is None:
        raise ValueError(f"Cannot fingerprint authored character meshes: {ready} missing from runtime or build")
    ready_files = list(assets_root.glob("project-fps-candidate/*ready*"))
    for entry in json.loads((assets_root / ready).read_text(encoding="utf-8"))["assets"]:
        mesh = assets_root / entry["cooked"]
        ready_files.extend((mesh, *gltf_dependencies(mesh)))
    for path in ready_files:
        rooted[path.relative_to(assets_root).as_posix()] = path
    return {name: file_sha256(path) for name, path in sorted(rooted.items())}


def binary_info(path):
    info = {"path": str(path), "sha256": file_sha256(path)}
    for directory in (path.parent, path.parent.parent):
        cache = directory / "CMakeCache.txt"
        if cache.is_file():
            names = {"CMAKE_CXX_COMPILER", "CMAKE_BUILD_TYPE", "CMAKE_CONFIGURATION_TYPES"}
            entries = {}
            for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
                key, _, entry = line.partition(":")
                if key in names:
                    entries[key] = entry.partition("=")[2]
            config = entries.get("CMAKE_BUILD_TYPE")
            if not config and path.parent.name in entries.get("CMAKE_CONFIGURATION_TYPES", "").split(";"):
                config = path.parent.name
            info.update(compiler=entries.get("CMAKE_CXX_COMPILER"), configuration=config or None)
            break
    return info


def write_json(path, record):
    pending = path.with_suffix(".tmp")
    pending.write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    pending.replace(path)


def resume_report(directory, requested):
    summary = directory / "summary.json"
    original = summary.read_bytes()
    prior = json.loads(original)
    conditions = ("scenario", "size", "measurement_host_ticks", "frame_budget_165_hz_ms", "runtime_root",
                  "runtime_file_sha256", "present_mode_requested", "platform", "cpu")
    if (any(prior[key] != requested[key] for key in conditions)
            or prior.get("runtime_files_changed") != [] or prior.get("runtime_file_sha256_after") != prior["runtime_file_sha256"]
            or any(prior["binaries"][role]["sha256"] != requested["binaries"][role]["sha256"] for role in ("server", "client"))):
        raise ValueError("Cannot resume: binary, asset hashes, mode or capture conditions changed")
    for number, record in enumerate(prior["runs"], 1):
        path = directory / f"run-{number:02d}" / "summary.json"
        if number != record["run"] or json.loads(path.read_bytes()) != record:
            raise ValueError(f"Cannot resume: {path} is missing or differs from the recorded attempt")
    archive = directory / f"series-through-attempt-{len(prior['runs']):02d}.json"
    if archive.exists():
        if archive.read_bytes() != original:
            raise ValueError(f"Existing archive differs: {archive}")
    else:
        with archive.open("xb") as output:
            output.write(original)
    return prior


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("server", type=Path, help="Dedicated nemisis_match_server executable")
    parser.add_argument("client", type=Path, help="Vulkan nemisis_game executable")
    parser.add_argument("output", type=Path, help="New explicit directory for logs, CSV and JSON")
    parser.add_argument("--runtime-root", type=Path, help="Read-only runtime CWD (default: client executable directory)")
    parser.add_argument("--engine-root", type=Path, help="NovaCore source checkout whose revision is recorded")
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--resume", action="store_true", help="Append new attempts until --runs qualified rounds have been captured")
    parser.add_argument("--retry-combat", type=int, default=0, help="Maximum extra attempts after a completed round lacks required combat")
    parser.add_argument("--team-size", type=int, choices=(1, 6), default=1)
    parser.add_argument("--present-mode", choices=("immediate", "auto"), default=PRESENT_REQUEST,
                        help="Use uncapped presentation or the normal game's mailbox/FIFO policy")
    parser.add_argument("--no-combat", action="store_true", help="Use the historical movement-only 1v1 route")
    parser.add_argument("--cpu-skinning", action="store_true", help="Force CPU skinning on the graphical client")
    parser.add_argument("--timeout", type=float, default=240, help="Per-run timeout in seconds")
    args = parser.parse_args()
    if args.no_combat and args.team_size != 1:
        parser.error("--no-combat is only defined for the historical duel")
    if args.runs < 1 or args.retry_combat < 0 or not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--runs and --timeout must be positive; --retry-combat must be nonnegative")
    args.server = args.server.resolve(strict=True)
    args.client = args.client.resolve(strict=True)
    args.runtime_root = (args.runtime_root or args.client.parent).resolve(strict=True)
    layout = ("assets/maps/prototypes/helion.map", "assets/maps/multiplayer/helion.match")
    for relative in layout:
        if not (args.runtime_root / relative).is_file():
            parser.error(f"--runtime-root lacks {relative}")
    args.output = args.output.resolve()
    source_root = Path(__file__).resolve().parents[1]
    engine_root = (args.engine_root or source_root.parent / "Novacore-Engine").resolve()
    if not args.resume:
        args.output.mkdir(parents=True, exist_ok=False)
    report = {
        "scenario": {"map": MAP, "mode": "duel" if args.team_size == 1 else "tdm", "client_slots": 2 * args.team_size,
                     "graphical": 1, "headless": 2 * args.team_size - 1,
                     "combat": not args.no_combat, "skinning_requested": "cpu" if args.cpu_skinning else "auto_gpu",
                     "reference_budget_client_slots": 12},
        "size": list(SIZE),
        "measurement_host_ticks": [FIRST_TICK, LAST_TICK],
        "frame_budget_165_hz_ms": FRAME_BUDGET_MS,
        "wall_frame_scope": "render-loop start-to-start intervals of submitted frames",
        "gpu_frame_scope": "sum of timed passes paired with completed Vulkan submission IDs",
        "full_gpu_frame_timestamp_coverage": "unknown",
        "remote_visibility_scope": "animated remote in frustum with static geometry line of sight",
        "present_mode_requested": args.present_mode,
        "runtime_root": str(args.runtime_root),
        "runtime_file_sha256": runtime_hashes(args.runtime_root, args.client),
        "platform": platform.platform(),
        "cpu": platform.processor() or "unknown",
        "source_checkouts": {"nemisis": checkout_state(source_root), "novacore": checkout_state(engine_root)},
        "binaries": {"server": binary_info(args.server), "client": binary_info(args.client)},
        "runs": [],
    }
    if args.resume:
        report = resume_report(args.output, report)
    try:
        run_series(args, report)
    finally:
        final_hashes = runtime_hashes(args.runtime_root, args.client)
        recorded = report["runtime_file_sha256"]
        report["runtime_file_sha256_after"] = final_hashes
        report["runtime_files_changed"] = sorted(
            path for path in recorded.keys() | final_hashes.keys() if recorded.get(path) != final_hashes.get(path)
        )
        write_json(args.output / "summary.json", report)
    if report["runtime_files_changed"]:
        raise SystemExit(f"Runtime inputs changed during the series: {report['runtime_files_changed']}")


def run_series(args, report):
    completed = [r for r in report["runs"] if r["status"] == "complete"]
    reference = (completed[0]["vulkan_device"], completed[0]["present_mode_actual"]) if completed else None
    if any((r["vulkan_device"], r["present_mode_actual"]) != reference for r in completed):
        raise ValueError("Recorded device or present mode changed between qualified runs")
    remaining = args.runs - len(completed)
    if remaining <= 0:
        return
    allowed_retries = args.retry_combat
    binaries = {"server": args.server, "client": args.client}
    expected_hashes = {role: report["binaries"][role]["sha256"] for role in binaries}
    while remaining:
        number = len(report["runs"]) + 1
        directory = args.output / f"run-{number:02d}"
        directory.mkdir()
        record = {"run": number, "status": "incomplete"}
        report["runs"].append(record)
        try:
            record["binary_sha256"] = {role: file_sha256(path) for role, path in binaries.items()}
            if record["binary_sha256"] != expected_hashes:
                raise ValueError("A profile executable changed before this run")
            run_match(args, directory, record)
            if {role: file_sha256(path) for role, path in binaries.items()} != expected_hashes:
                raise ValueError("A profile executable changed during this run")
            actual = (record["vulkan_device"], record["present_mode_actual"])
            if reference is not None and actual != reference:
                raise ValueError(f"Vulkan device or present mode changed between runs: {reference} -> {actual}")
            reference = actual
            record["status"] = "complete"
            remaining -= 1
        except (OSError, ValueError, TypeError, KeyError, subprocess.SubprocessError) as error:
            record["error"] = str(error)
            if isinstance(error, CombatWorkloadRejected) and allowed_retries:
                allowed_retries -= 1
                print(f"Attempt {number}: {error}; diagnostic retained, retrying.", flush=True)
                continue
            raise SystemExit(f"Run {number}: {error}. Logs and raw CSV: {directory}") from error
        finally:
            write_json(directory / "summary.json", record)
            write_json(args.output / "summary.json", report)
        print(f"Run {number}  {record['frames']} frames  {record['mean_wall_fps']:.1f} FPS  "
              f"wall p99 {record['wall_frame_ms']['p99']:.3f} ms  "
              f"GPU p99 {record['gpu_frame_ms']['p99']:.3f} ms  "
              f"present {record['present_mode_actual']}", flush=True)


if __name__ == "__main__":
    main()
