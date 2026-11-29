"""Check combat and Vulkan presentation in a real Helion duel."""

import argparse
import contextlib
import math
import os
import re
import subprocess
import tempfile
import time
from pathlib import Path

from profile_match import binary_info, fields, file_sha256, launch, one_line, wait_for_exit, wait_for_line, write_json
from sdk_log import strip_screenshot_notices
from match_test_network import lagged_endpoint


MAP = "helion"
END_TICK = 600
LAYOUT = ("assets/maps/prototypes/helion.map", "assets/maps/multiplayer/helion.match")
COMBAT_FRAME = re.compile(
    r"\bMATCH_COMBAT_FRAME submitted=(\d+) tick=(\d+) fp_flash=([01]) "
    r"remote_fire=([01]) remote_body_weapon=([01])\b"
)
LIFE_VIEW = re.compile(r"^MATCH_LIFE_VIEW actor=1 tick=(\d+) submitted=(\d+) dead=([01]) spawn_tick=(\d+)$")


def inspect_host(host):
    if one_line(host, "MATCH_ROUND ") != f"{MAP} duel 1":
        raise ValueError("Unexpected hosted map or mode")
    result = one_line(host, "MATCH_RESULT ").split()
    if len(result) != 22 or tuple(map(int, result[:2])) != (END_TICK, 0):
        raise ValueError("The authoritative duel did not finish by timer at tick 600")
    if sum(line.startswith("MATCH_COMBAT_SLOT ") for line in host) != 2:
        raise ValueError("Missing authoritative combat records for two distinct slots")
    combat = []
    for slot in range(2):
        counters = fields(host, f"MATCH_COMBAT_SLOT slot={slot} ")
        shots, hits = int(counters["shots"]), int(counters["hits"])
        ack = int(result[2 + 8 * slot + 4])
        if not 0 < hits <= shots or hits != int(result[2 + 8 * slot + 3]) or ack <= 0:
            raise ValueError(f"Slot {slot} has inconsistent repeated evidence of shots, hits or input")
        combat.append({"slot": slot, "shots": shots, "hits": hits, "input_ack": ack})

    return result, combat


def inspect_bot(bot, expected_ack):
    if one_line(bot, "MATCH_SLOT ") != "0":
        raise ValueError("Unexpected bot slot")
    route = fields(bot, "MATCH_COMBAT_ROUTE ")
    distance = float(route["distance_m"])
    moving, visible, samples = (int(route[name]) for name in ("moving", "visible", "samples"))
    if (route.get("slot") != "0" or not math.isfinite(distance) or distance <= 0
            or not 0 < moving <= samples or not 0 <= visible <= samples):
        raise ValueError(f"Missing or inconsistent bot movement: {route}")
    finish = fields(bot, "MATCH_COMBAT_FINISH ")
    expected_finish = {"tick": str(END_TICK), "interrupted": "0", "ack": str(expected_ack)}
    if any(finish.get(key) != value for key, value in expected_finish.items()):
        raise ValueError(f"Bot did not receive the authoritative match end: {finish}")

    return {"moving_samples": moving, "samples": samples, "distance_m": distance}


def inspect_view(client, combat):
    view = fields(client, "MATCH_COMBAT_VIEW ")
    slot = int(view["slot"])
    if slot not in (0, 1):
        raise ValueError(f"Unexpected duel slot {slot}")
    expected = {"map": MAP, "backend": "vulkan-world", "complete": "1"}
    if any(view.get(key) != value for key, value in expected.items()):
        raise ValueError(f"Missing completed Vulkan client combat evidence: {view}")
    device = [line.split("Vulkan backend active: ", 1)[1] for line in client
              if "Vulkan backend active: " in line]
    if len(device) != 1:
        raise ValueError("Expected one active Vulkan device in client stdout")
    counts = {key: int(view[key]) for key in (
        "fp_flash_frames", "fp_weapon_frames", "remote_fire_frames", "remote_body_weapon_frames",
        "submitted_frames", "confirmed_hits", "input_ack",
    )}
    submitted = counts["submitted_frames"]
    if (not 0 < counts["fp_flash_frames"] <= counts["fp_weapon_frames"] <= submitted
            or not 0 < counts["remote_fire_frames"] <= counts["remote_body_weapon_frames"] <= submitted
            or counts["confirmed_hits"] != combat[slot]["hits"]
            or counts["input_ack"] != combat[slot]["input_ack"]):
        raise ValueError(f"Inconsistent client submission or confirmed-hit evidence: {counts}")

    flash_submissions, remote_submissions = [], []
    previous_submission = 0
    for line in client:
        frame = COMBAT_FRAME.search(line)
        if not frame:
            continue
        submission, tick, flash, fire, body_weapon = map(int, frame.groups())
        if submission <= previous_submission or not 0 < tick < END_TICK or (fire and not body_weapon):
            raise ValueError(f"Invalid combat frame evidence: {frame[0]}")
        previous_submission = submission
        if flash:
            flash_submissions.append(submission)
        if fire:
            remote_submissions.append(submission)
    if (len(flash_submissions) != counts["fp_flash_frames"]
            or len(remote_submissions) != counts["remote_fire_frames"]):
        raise ValueError("Combat frame records disagree with the submitted frame counts")

    return {"slot": slot, "backend": view["backend"], "vulkan_device": device[0], **counts,
            "fp_flash_submissions": flash_submissions, "remote_fire_submissions": remote_submissions}


def life_samples(client):
    return [tuple(map(int, match.groups())) for line in client if (match := LIFE_VIEW.fullmatch(line))]


def inspect_life(client, death, respawn):
    samples = life_samples(client)
    previous_tick, previous_submission = 0, 0
    first = {}
    for tick, submission, dead, spawn_tick in samples:
        if not previous_tick < tick < END_TICK or submission <= previous_submission:
            raise ValueError(f"Out-of-order life sample at tick {tick}, submission {submission}")
        expected_dead = death <= tick < respawn
        if dead != expected_dead or spawn_tick != (respawn if tick >= respawn else 0):
            raise ValueError(f"Observed life differs from authority at tick {tick}: {dead=}, {spawn_tick=}")
        phase = "respawned" if spawn_tick else "eliminated" if dead else "alive"
        first.setdefault(phase, {"host_tick": tick, "submission": submission})
        previous_tick, previous_submission = tick, submission
    if len(first) != 3:
        raise ValueError("Client did not submit the initial, eliminated and restored lives of slot 1")
    return first


def inspect_combat(logs):
    result, combat = inspect_host(logs["server"])
    evidence = {"authoritative_tick": END_TICK, "authority": combat}
    if "bot" in logs:
        evidence["bot"] = inspect_bot(logs["bot"], combat[0]["input_ack"])
        evidence["client"] = inspect_view(logs["client"], combat)
        if evidence["client"]["slot"] != 1:
            raise ValueError("Expected the graphical client in slot 1")
        return evidence

    host_events = [fields([line], "MATCH_LIFE ") for line in logs["server"] if line.startswith("MATCH_LIFE ")]
    if [(row["actor"], row["dead"]) for row in host_events] != [("1", "1"), ("1", "0")]:
        raise ValueError(f"Expected one elimination and respawn for actor 1: {host_events}")
    death, respawn = (int(row["tick"]) for row in host_events)
    if not 0 < death < respawn < END_TICK:
        raise ValueError(f"Invalid authoritative life transition ticks: {host_events}")
    clients = {}
    for role in ("client-a", "client-b"):
        clients[role] = inspect_view(logs[role], combat)
        clients[role]["life_first_observed"] = inspect_life(logs[role], death, respawn)
        received = one_line(logs[role], "MATCH_RESULT ").split()
        if received != result:
            raise ValueError(f"{role} terminal state differs from host: {received} vs {result}")
    if {client["slot"] for client in clients.values()} != {0, 1}:
        raise ValueError("The two graphical processes did not observe distinct player slots")
    return {**evidence, "clients": clients, "terminal_result": result, "host_life": host_events}


def archive_shot_images(captures, output, client_log):
    from PIL import Image

    states = {int(sub): (int(tick), fp, remote, body)
              for sub, tick, fp, remote, body in COMBAT_FRAME.findall(client_log)}
    selected = {}
    for path in sorted(captures.glob("*.ppm"), key=lambda p: int(p.stem)):
        index = int(path.stem)
        state = states.get(index)
        # Require both adjacent submission IDs to agree on the tick and effect.
        if state is None or state != states.get(index + 1):
            continue
        tick, fp, remote, body = state
        if (fp, remote) == ("1", "0"):
            name = "first-person-fire.png"
        elif (fp, remote, body) == ("0", "1", "1"):
            name = "remote-fire.png"
        else:
            continue
        if name not in selected:
            with Image.open(path) as image:
                image.save(output / name)
            selected[name] = {"filename": name, "sdk_frame": index, "host_tick": tick,
                              "png_sha256": file_sha256(output / name)}
        if len(selected) == 2:
            return list(selected.values())
    raise ValueError("Missing matched FP and remote shot images. Check the Vulkan SDK screenshot layer and client.log")


def archive_field_sequence(captures, output, client_log):
    """Keep a short, tick-timed native camera sequence through the shared apron."""
    from bisect import bisect_right
    from PIL import Image

    samples = life_samples(client_log.splitlines())
    submissions = [row[1] for row in samples]
    frames, ticks, records = [], [], []
    for path in sorted(captures.glob("*.ppm"), key=lambda f: int(f.stem)):
        frame = int(path.stem)
        i = bisect_right(submissions, frame) - 1
        if i < 0:
            continue
        tick = samples[i][0]
        if not 230 <= tick <= 395 or (ticks and tick < ticks[-1] + 4):
            continue
        with Image.open(path) as image:
            frames.append(image.convert("RGB").resize((960, 540), Image.Resampling.LANCZOS))
        ticks.append(tick)
        records.append({"sdk_frame": frame, "observed_tick": tick})
    if len(frames) < 2:
        raise ValueError("Insufficient native frames for the A1 presentation sequence")
    durations = [round((b - a) * 1000 / 60) for a, b in zip(ticks, ticks[1:])]
    movie = output / "field-sequence.webp"
    frames[0].save(movie, save_all=True, append_images=frames[1:], duration=[*durations, durations[-1]],
                   loop=0, quality=88, method=3)
    return {"filename": movie.name, "sha256": file_sha256(movie), "frames": records}


def archive_life_images(captures, output, client_log):
    from bisect import bisect_right
    from PIL import Image

    samples = life_samples(client_log.splitlines())
    submissions = [row[1] for row in samples]
    terminal = fields(client_log.splitlines(), "MATCH_COMBAT_VIEW ")
    # The last playing present closes the final tick even if the next snapshot ends the match.
    end = int(terminal.get("last_playing_submission", submissions[-1] - 1)) + 1
    images = {}
    for path in sorted(captures.glob("*.ppm"), key=lambda p: int(p.stem)):
        frame = int(path.stem)
        sample = bisect_right(submissions, frame) - 1
        next_submission = submissions[sample + 1] if sample + 1 < len(samples) else end
        if sample < 0 or frame + 1 >= next_submission:
            continue
        tick, _, dead, spawn_tick = samples[sample]
        if not dead and not spawn_tick:
            continue
        state = "eliminated" if dead else "respawned"
        if state not in images:
            name = f"actor-1-{state}.png"
            with Image.open(path) as image:
                image.save(output / name)
            images[state] = {"actor": 1, "filename": name, "sdk_frame": frame, "host_tick": tick,
                             "png_sha256": file_sha256(output / name)}
        if len(images) == 2:
            return list(images.values())
    raise ValueError("Missing independently tick-matched elimination or respawn capture")


def run_combat(args, report, captures=None):
    views = ("client-a", "client-b") if args.two_clients else ("client",)
    roles = ("server", *views) if args.two_clients else ("server", "bot", *views)
    logs = {role: args.output / f"{role}.log" for role in roles}
    deadline = time.monotonic() + args.timeout
    commands = report["commands"] = {
        "server": [str(args.server), "--match-test-server=0", "--bind=127.0.0.1",
                   f"--round={MAP},duel,1,100,{END_TICK // 60}"],
    }
    with contextlib.ExitStack() as cleanup:
        server = launch(commands["server"], logs["server"], args.runtime_root, cleanup)
        port = int(wait_for_line(logs["server"], "MATCH_LISTEN ", server, deadline).split()[1])
        if not 1 <= port <= 65535:
            raise ValueError(f"Host did not bind a usable UDP port: {port}")
        endpoint = report["udp_endpoint"] = f"127.0.0.1:{port}"
        processes = {"server": server}
        if not args.two_clients:
            commands["bot"] = [str(args.server), f"--match-combat-bot={endpoint}"]
            processes["bot"] = launch(commands["bot"], logs["bot"], args.runtime_root, cleanup)
            if wait_for_line(logs["bot"], "MATCH_SLOT ", processes["bot"], deadline) != "MATCH_SLOT 0":
                raise ValueError("Headless bot did not take the first slot")
        for index, role in enumerate(views):
            check = "--match-respawn-check" if args.two_clients else "--match-combat-check"
            route = endpoint
            if args.impair_seed is not None:
                metrics = report.setdefault("link_conditions", {}).setdefault(role, {})
                relay_port, _, _ = cleanup.enter_context(lagged_endpoint(
                    ("127.0.0.1", port), seed=args.impair_seed + 2 * index, metrics=metrics))
                route = f"127.0.0.1:{relay_port}"
            commands[role] = [str(args.client), f"--join={route}", "--vulkan", check]
            if args.a1_match_presentation:
                commands[role].append("--a1-match-presentation")
            if args.size != "1280x720":
                commands[role].append(f"--profile-size={args.size}")
            environment = None
            if captures is not None:
                directory = captures / role
                directory.mkdir()
                environment = {**os.environ, "VK_INSTANCE_LAYERS": "VK_LAYER_LUNARG_screenshot",
                               "VK_SCREENSHOT_DIR": str(directory),
                               "VK_SCREENSHOT_FRAMES": ",".join(str(i) for i in range(6, 6000, args.capture_every))}
            processes[role] = launch(commands[role], logs[role], args.runtime_root, cleanup, environment)
        wait_for_exit(processes, deadline)
    content = {role: path.read_text(encoding="utf-8", errors="replace") for role, path in logs.items()}
    for role in views:
        content[role] = strip_screenshot_notices(content[role])
    report.update(inspect_combat({role: text.splitlines() for role, text in content.items()}))
    for role, measured in report.get("link_conditions", {}).items():
        for direction, link in measured.items():
            if not (link["dropped"] and link["forwarded"] and link["relay_hold_ms"]):
                raise ValueError(f"No measured active loss and delay for {role}/{direction}")
    if captures is not None:
        if args.two_clients:
            report["screenshots"] = {}
            for role in views:
                directory = args.output / role
                directory.mkdir()
                report["screenshots"][role] = (archive_shot_images(captures / role, directory, content[role])
                                               + archive_life_images(captures / role, directory, content[role]))
                if args.a1_match_presentation:
                    report.setdefault("sequences", {})[role] = archive_field_sequence(captures / role, directory, content[role])
        else:
            report["screenshots"] = archive_shot_images(captures / "client", args.output, content["client"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("server", type=Path, help="Dedicated nemisis_match_server executable")
    parser.add_argument("client", type=Path, help="Vulkan nemisis_game executable")
    parser.add_argument("output", type=Path, help="New directory for process logs and summary.json")
    parser.add_argument("--runtime-root", type=Path, help="Runtime assets/config CWD (default: client directory)")
    parser.add_argument("--size", choices=("1280x720", "1920x1080"), default="1280x720",
                        help="Native graphical client dimensions")
    parser.add_argument("--two-clients", action="store_true",
                        help="Run two graphical clients through a death and respawn and compare both results to the host")
    parser.add_argument("--impair-seed", type=int, metavar="N",
                        help="Add seeded 20–46 ms one-way jitter on both duel links, dropping every 11th input-side and 13th host-side datagram")
    parser.add_argument("--a1-match-presentation", action="store_true", help="Use the opt-in A1 field kit on both graphical clients")
    parser.add_argument("--screenshots", action="store_true",
                        help="Save matched firing images, and life transitions in two-client mode, using the Vulkan SDK and Pillow")
    parser.add_argument("--capture-every", type=int, default=9, metavar="N",
                        help="Sample every Nth frame during a screenshot run (default 9)")
    parser.add_argument("--timeout", type=float, default=240, help="Timeout in seconds")
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    if args.capture_every < 1:
        parser.error("--capture-every must be positive")
    if args.impair_seed is not None and not args.two_clients:
        parser.error("--impair-seed requires --two-clients")
    args.server = args.server.resolve(strict=True)
    args.client = args.client.resolve(strict=True)
    args.runtime_root = (args.runtime_root or args.client.parent).resolve(strict=True)
    for relative in LAYOUT:
        if not (args.runtime_root / relative).is_file():
            parser.error(f"--runtime-root lacks {relative}")
    args.output = args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=False)
    report = {
        "status": "incomplete",
        "scenario": "helion-duel-two-client-respawn" if args.two_clients else "helion-duel-combat",
        "runtime_root": str(args.runtime_root),
        "layout_sha256": {relative: file_sha256(args.runtime_root / relative) for relative in LAYOUT},
        "binaries": {"server": binary_info(args.server), "client": binary_info(args.client)},
        "impair_seed": args.impair_seed,
    }
    try:
        with contextlib.ExitStack() as cleanup:
            captures = None
            if args.screenshots:
                from PIL import Image  # Check the optional dependency before starting the game.
                captures = Path(cleanup.enter_context(tempfile.TemporaryDirectory(dir=args.output)))
            run_combat(args, report, captures)
            if captures is not None:
                from PIL import Image
                requested = tuple(map(int, args.size.split("x")))
                for path in args.output.rglob("*.png"):
                    with Image.open(path) as frame:
                        if frame.size != requested:
                            raise ValueError(f"Unexpected dimensions {frame.size} for {path.name}")
                report["capture_size"] = requested
        report["status"] = "complete"
    except (ImportError, OSError, ValueError, TypeError, KeyError, subprocess.SubprocessError) as error:
        report["error"] = str(error)
        raise SystemExit(f"Combat check failed: {error}. Logs: {args.output}") from error
    finally:
        report["log_sha256"] = {path.name: file_sha256(path) for path in sorted(args.output.glob("*.log"))}
        write_json(args.output / "summary.json", report)
    print(f"Combat check passed at host tick {report['authoritative_tick']}. Logs: {args.output}", flush=True)


if __name__ == "__main__":
    main()
