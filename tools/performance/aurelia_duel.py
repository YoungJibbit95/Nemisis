"""Play or verify the Aurelia crossing with an actual loopback host and two clients."""
import argparse
from contextlib import ExitStack
import math
import os
from pathlib import Path
import subprocess
import tempfile

from aurelia_benchmark import ROOT, stop, wait_for


def check_host(lines):
    """Verify every authoritative tick, including the shot that caused no damage."""
    # MatchAudit::state emits two records per tick, in slot order.
    records = (line.split() for line in lines if line.startswith("MATCH_STATE "))
    expected = [(30, 0, 30, 0), (29, 0, 30, 0), (28, 1, 30, 0), (28, 1, 29, 1)]
    changes = []
    market = bridge = turned = False
    tick = 0
    for player in records:
        opponent = next(records, [])
        tick += 1
        if (len(player) != 26 or len(opponent) != 26 or player[1] != str(tick)
                or player[1:6] != opponent[1:6] or (player[6], opponent[6]) != ("0", "1")):
            raise RuntimeError(f"Incomplete server trace at tick {tick}")
        x, z = float(player[17]), float(player[19])
        market |= math.hypot(x + 20, z - 11) < .6
        bridge |= market and math.hypot(x + 97, z + 29) < .6
        stopped = (bridge and math.hypot(x + 94.1, z + 38.8) < .6
                   and math.hypot(float(opponent[17]) + 93, float(opponent[19]) + 48) < .6
                   and math.hypot(float(player[20]), float(player[22])) < .1)
        for actor, target in ((player, opponent), (opponent, player)):
            if (actor[14] != "ar_01" or actor[8:11] != ["0"] * 3
                    or float(target[11]) != 150 - 28 * int(actor[13])):
                raise RuntimeError(f"Unexpected weapon, respawn or damage at tick {tick}")
        state = (int(player[15]), int(player[13]), int(opponent[15]), int(opponent[13]))
        if not changes or changes[-1][1] != state:
            if (len(changes) >= len(expected) or state != expected[len(changes)]
                    or (changes and not stopped)):
                raise RuntimeError(f"Wrong shot order or position at tick {tick}: {state}")
            changes.append((tick, state))
        turned |= stopped and len(changes) == 4 and abs(float(player[24]) - 27.3) < 1
    if (not turned or player[2:4] != ["0", "2"] or not math.hypot(x + 127.95, z + 37.82) < .6
            or not .3 < float(player[18]) < .5 or abs(float(player[24]) - 24) > 1):
        raise RuntimeError("The host did not confirm the turn and arrival at the shore.")
    miss, hit, reply = [t for t, _ in changes[1:]]
    print(f"Host ticks | miss {miss}, hit {hit}, reply {reply}, shore confirmed", flush=True)
    return tick, (player, opponent), (hit, reply)


def check_view(lines, seat, confirmed):
    """A hit cue is visible for 14 server ticks from the confirmed snapshot."""
    aimed = seen = expired = False
    for line in lines:
        if not line.startswith("AURELIA_VIEW "):
            continue
        view = dict(field.split("=", 1) for field in line.split()[1:])
        tick = int(view["tick"])
        aimed |= view["shots"] == "0" and float(view["ads"]) >= .98
        visible = view["cue"] == "1"
        if (int(view["slot"]) != seat or visible != (confirmed <= tick < confirmed + 14)
                or (visible and view["hits"] != "1")):
            raise RuntimeError(f"Wrong hit cue at tick {tick}, seat {seat}")
        seen |= visible
        expired |= seen and tick >= confirmed + 14
    if not (aimed and seen and expired):
        raise RuntimeError(f"Incomplete ADS or hit cue for seat {seat}")


def verify(path, seat, result, rendered):
    tick, actors, confirmations = result
    log = path.read_text("utf-8", errors="replace")
    rows = [line for line in log.splitlines() if line.startswith("AURELIA_DUEL ")]
    if len(rows) != 1:
        raise RuntimeError(f"No unique route result in {path}")
    data = dict(field.split("=", 1) for field in rows[0].split()[1:])
    print(rows[0], flush=True)
    if (int(data["slot"]) != seat or data["done"] != "1" or int(data["layout"]) == 0
            or int(data["shots"]) != (2 if seat == 0 else 1) or int(data["hits"]) != 1
            or int(data["tick"]) != tick or float(data["health"]) != float(actors[seat][11])
            or not math.hypot(float(data["x"]) - float(actors[seat][17]),
                              float(data["z"]) - float(actors[seat][19])) < .02):
        raise RuntimeError(f"Unexpected match result in {path}")
    if rendered:
        feedback = [dict(x.split("=", 1) for x in line.split()[1:])
                    for line in log.splitlines() if line.startswith("MATCH_FEEDBACK ")]
        if (len(feedback) != 1 or feedback[0]["hits"] != "1"
                or not confirmations[seat] <= int(feedback[0]["tick"]) <= tick):
            raise RuntimeError(f"Missing, premature or duplicate confirmation in {path}")
        check_view(log.splitlines(), seat, int(feedback[0]["tick"]))
    return data["layout"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--play", action="store_true", help="Control the first seat with the keyboard and mouse.")
    mode.add_argument("--cpu", action="store_true", help="Use two headless network clients.")
    mode.add_argument("--both", action="store_true", help="Render both perspectives in separate windows.")
    parser.add_argument("--bin", type=Path, default=ROOT / "build/playtest-vulkan")
    parser.add_argument("--output", type=Path)
    options = parser.parse_args()
    build = options.bin.resolve()
    suffix = ".exe" if os.name == "nt" else ""
    server, game = build / ("nemisis_match_server" + suffix), build / ("nemisis_game" + suffix)
    for binary in ([server] if options.cpu else [server, game]):
        if not binary.is_file():
            parser.error(f"Build playtest-vulkan first. Missing {binary}")
    output = options.output or Path(tempfile.mkdtemp(prefix="Aurelia-Duel-"))
    output.mkdir(parents=True, exist_ok=True)
    print(f"Aurelia 1v1 | logs in {output.resolve()}", flush=True)
    seconds = 240 if options.play else 55 if options.cpu else 70
    with ExitStack() as cleanup:
        def launch(name, command):
            folder = output / name
            folder.mkdir()
            env = dict(os.environ, LOCALAPPDATA=str(folder.resolve()), APPDATA=str(folder.resolve()))
            if name == "host":
                env["NEMISIS_MATCH_AUDIT"] = "1"
            if "VK_SCREENSHOT_FRAMES" in env:
                env["VK_SCREENSHOT_DIR"] = str(folder.resolve()) + os.sep
            log = folder / "session.log"
            stream = cleanup.enter_context(log.open("wb"))
            # Vulkan layers may write diagnostics in the middle of a buffered telemetry line.
            errors = cleanup.enter_context((folder / "stderr.log").open("wb"))
            proc = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stream, stderr=errors)
            cleanup.callback(stop, proc)
            return proc, log

        host, host_log = launch("host", [server, "--bind=127.0.0.1", "--match-test-server=0",
                                         f"--round=aurelia,duel,1,100,{seconds}"])
        port = int(wait_for(host, host_log, "MATCH_LISTEN ", 45).split()[1])
        endpoint = f"127.0.0.1:{port}"
        client = [game, "--join=" + endpoint]
        replay = [*client, "--aurelia-match-run"]
        peer = [server, "--match-aurelia-peer=" + endpoint]
        first, first_log = launch("player", peer if options.cpu else client if options.play else replay)
        if wait_for(first, first_log, "MATCH_SLOT ", 90) != "MATCH_SLOT 0":
            raise RuntimeError("The first player did not acquire the initial seat.")
        second, second_log = launch("observer", replay if options.both else peer)
        if first.wait(timeout=None if options.play else seconds + 120):
            raise RuntimeError(f"Player stopped early. See {first_log}")
        if options.play:
            return
        if second.wait(timeout=30) or host.wait(timeout=30):
            raise RuntimeError(f"Observer or host failed. See {output}")
        with host_log.open(encoding="utf-8", errors="replace") as stream:
            result = check_host(stream)
        if verify(first_log, 0, result, not options.cpu) != verify(second_log, 1, result, options.both):
            raise RuntimeError("The clients disagree on the layout or final tick.")
        print("Both clients completed the same authoritative duel.")


if __name__ == "__main__":
    main()
