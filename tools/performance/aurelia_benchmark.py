"""Run one private Aurelia duel from the CLion build, with no external server."""
from contextlib import ExitStack
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from match_report import report

ROOT = Path(__file__).resolve().parents[2]


def wait_for(process, path, prefix, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        for line in path.read_text("utf-8", errors="replace").splitlines(keepends=True):
            if line.endswith("\n") and line.startswith(prefix):
                return line.strip()
        if process.poll() is not None:
            break
        time.sleep(0.05)
    raise RuntimeError(f"No {prefix.strip()} in {path.name}")


def stop(process):
    if process.poll() is None:
        process.kill()
    process.wait(timeout=5)


def verify_bot(log, slot):
    lines = log.read_text("utf-8", errors="replace").splitlines()
    if (f"MATCH_SLOT {slot}" not in lines or not any(
            x.startswith("MATCH_PROFILE_FINISH tick=600 interrupted=0 ") for x in lines)):
        raise RuntimeError(f"Unfinished route in {log.name}")


def failed_client(log):
    """Distinguish a rejected sample from a failed join. Never score a failed run."""
    ready = False
    summary = {}
    with log.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            if "World ready:" in line:
                ready = True
            if line.startswith("MATCH_PROFILE "):
                summary = dict(field.split("=", 1) for field in line.split()[1:] if "=" in field)
    if summary:
        def count(name):
            value = summary.get(name, "")
            return int(value) if value.isascii() and value.isdigit() and len(value) <= 10 else None

        width, height = count("drawable_width"), count("drawable_height")
        if width and height and ((width, height) != (1920, 1080) or count("extent_mismatches")):
            return (f"Sample rejected. Final drawable {width}x{height}, "
                    f"size mismatches: {count('extent_mismatches') or 0}. "
                    "Keep the client at 1920x1080 throughout the run. See client.log.")
        return "Client profile rejected. Check MATCH_PROFILE and the final error in client.log."
    if ready:
        return "World loaded but the client stopped before reporting. Check client.log."
    return "Could not confirm world readiness. Check client.log and host.log."


def capture(check):
    build = Path(os.environ["NEMISIS_MATCH_BIN"]).resolve(strict=True)
    server = build / "nemisis_match_server.exe"
    client = build / "nemisis_game.exe"
    output = build / "benchmarks"
    output.mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix=datetime.now().strftime("%Y%m%d-%H%M%S-"), dir=output))
    print("Aurelia 1v1  |  " + ("CPU check" if check else "High native 1920 x 1080"), flush=True)
    print(folder, flush=True)
    env = dict(os.environ, NOVACORE_PRESENT_MODE="immediate", LOCALAPPDATA=str(folder), APPDATA=str(folder))
    if not check and (env.get("VK_SCREENSHOT_FRAMES") or "screenshot" in env.get("VK_INSTANCE_LAYERS", "").lower()):
        raise RuntimeError("Disable screenshot capture before benchmarking.")
    with ExitStack() as cleanup:
        def launch(path, command):
            stream = cleanup.enter_context((folder / path).open("wb"))
            proc = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stream, stderr=subprocess.STDOUT)
            cleanup.callback(stop, proc)
            return proc

        host = launch("host.log", [server, "--bind=127.0.0.1", "--match-test-server=0",
                                   "--round=aurelia,duel,1,100,10"])
        listen = wait_for(host, folder / "host.log", "MATCH_LISTEN ", 30)
        endpoint = "127.0.0.1:" + str(int(listen.split()[1]))
        route = [server, "--match-profile-bot=" + endpoint]
        bot = launch("opponent.log", route)
        if wait_for(bot, folder / "opponent.log", "MATCH_SLOT ", 15) != "MATCH_SLOT 0":
            raise RuntimeError("Opponent did not take slot 0")
        game = launch("client.log", route if check else
                      [client, "--join=" + endpoint, "--profile-match", "--profile-match-video=high-native"])
        if game.wait(timeout=120):
            reason = "CPU client failed. Check client.log." if check else failed_client(folder / "client.log")
            raise RuntimeError(reason)
        if bot.wait(timeout=15):
            raise RuntimeError("Opponent stopped with an error. Check opponent.log.")
    verify_bot(folder / "opponent.log", 0)
    if check:
        verify_bot(folder / "client.log", 1)
        print("Two CPU clients finished the 600-tick route.")
        return
    with (folder / "client.log").open(encoding="utf-8", errors="replace") as stream:
        result = report(stream)
    expected = dict(map="aurelia", players="2", slot="1", settings="high-native",
                    drawable_width="1920", drawable_height="1080", world_width="1920", world_height="1080")
    for field, value in expected.items():
        if result["match"].get(field) != value:
            raise RuntimeError(f"Unexpected {field}. See client.log.")
    result["hashes"] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in
                        (server, client, ROOT / "configs/maps/aurelia-study.world.json",
                         ROOT / "configs/assets/nemisis_assets.json")}
    path = folder / "results.json"
    path.write_text(json.dumps(result, indent=2, allow_nan=False), encoding="utf-8")
    print("\nPresent interval        Median    P99      Within 165 Hz    Longest late streak")
    for key, label in (("full", "Ticks 120-479"), ("from_tick_240", "Ticks 240-479")):
        part = result[key]
        if part is not None:
            ms = part["metrics"]["present_interval_ms"]
            print(f"{label:<23} {ms['p50']:6.2f}   {ms['p99']:6.2f} ms  {part['within_percent']:6.1f}%"
                  f"          {part['longest_over_budget']:4d} frames")
    print(path)


if __name__ == "__main__":
    if sys.argv[1:] not in ([], ["--check"]):
        sys.exit(2)
    try:
        capture(bool(sys.argv[1:]))
    except (OSError, KeyError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        sys.exit(f"Benchmark failed. {error}")
