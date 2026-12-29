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


def series_inputs(build):
    shaders = build / "Novacore-Engine/generated/novacore/shaders"
    files = [build / "nemisis_game.exe", build / "nemisis_match_server.exe",
             ROOT / "configs/maps/aurelia-reference.world.json", ROOT / "configs/assets/nemisis_assets.json"]
    files.extend(sorted(shaders.rglob("*.spv")))
    if len(files) == 4:
        raise RuntimeError("No CLion Vulkan shader set to compare")
    return {str(p.relative_to(build) if p.is_relative_to(build) else p.relative_to(ROOT)):
            hashlib.sha256(p.read_bytes()).hexdigest() for p in files}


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
                        (server, client, ROOT / "configs/maps/aurelia-reference.world.json",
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
    return path


def capture_series():
    """First process start plus three repeats with matching configuration."""
    from shutil import which

    # The desktop launcher owns a kill-on-close job covering all four
    # games, the loopback servers and the optional memory monitor.
    if sys.platform != "win32":
        raise RuntimeError("Series requires the Windows desktop launcher")
    import ctypes
    # JOBOBJECT_BASIC_LIMIT_INFORMATION starts with two LARGE_INTEGERs
    # followed by the DWORD LimitFlags, on both Win32 and Win64.
    limits = ctypes.create_string_buffer(64 if ctypes.sizeof(ctypes.c_void_p) == 8 else 48)
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    if (not kernel.QueryInformationJobObject(None, 2, limits, len(limits), None)
            or not ctypes.c_uint32.from_buffer(limits, 16).value & 0x2000):
        raise RuntimeError("Start the series from Aurelia - Benchmark.cmd -Series")
    run_sequence(Path(os.environ["NEMISIS_MATCH_BIN"]).resolve(strict=True), which("nvidia-smi"))


def run_sequence(build, memory):
    from statistics import median

    baseline = series_inputs(build)
    runs = []
    for index in range(4):
        if index and series_inputs(build) != baseline:
            raise RuntimeError("Benchmark inputs changed between starts")
        # Device-wide sampled usage includes desktop and other applications.
        # Do not present this as allocator or process-private memory.
        with tempfile.TemporaryFile(mode="w+b") as samples:
            probe = None
            if memory:
                try:
                    probe = subprocess.Popen(
                        [memory, "--query-gpu=index,memory.used", "--format=csv,noheader,nounits", "-lms", "250"],
                        stdout=samples, stderr=subprocess.DEVNULL,
                        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
                except OSError:
                    pass
            start = time.monotonic()
            try:
                path = capture(False)
            finally:
                if probe is not None:
                    stop(probe)
            samples.seek(0)
            peaks = {}
            for line in samples.read().decode("ascii", "ignore").splitlines():
                gpu, sep, value = line.partition(",")
                if sep and gpu.strip().isdigit() and value.strip().isdigit():
                    peaks[gpu.strip()] = max(peaks.get(gpu.strip(), 0), int(value))
        result = json.loads(path.read_text(encoding="utf-8"))
        if series_inputs(build) != baseline:
            raise RuntimeError("Game, server, map, catalog or shaders changed during a run")
        profile = {key: result["match"][key] for key in
                   ("backend", "team_size", "scripted_combat", "settings", "hdr", "taa", "fxaa", "texture_limit")}
        # The final frame is outside the measurement window. A cut at
        # match end can invalidate history without changing the AA mode.
        final_history = result["match"].get("native_history")
        if runs and profile != runs[0]["profile"]:
            raise RuntimeError("Renderer or match settings changed between runs")
        if runs and result["hashes"] != runs[0]["hashes"]:
            raise RuntimeError("Executables, map or catalog changed during the series")
        runs.append(dict(profile=profile, final_history=final_history, label="first" if not index else f"warm-{index}", folder=path.parent.name,
                         elapsed_seconds=round(time.monotonic()-start, 3), device_peak_mib=peaks or None,
                         hashes=result["hashes"], full=result["full"]))
        series = path.parents[1] / (runs[0]["folder"] + "-series.json")
        data = dict(profile="high-native", route="aurelia-duel", inputs=baseline,
                    vram_scope="Whole device including other processes, 250 ms samples across startup and play",
                    warm_target=3, warm_completed=len(runs)-1, complete=len(runs)==4, runs=runs)
        if len(runs) == 4:
            data["warm_median_ms"] = {
                key: median(run["full"]["metrics"]["present_interval_ms"][key] for run in runs[1:])
                for key in ("p50", "p95", "p99")}
        series.write_text(json.dumps(data, indent=2, allow_nan=False), encoding="utf-8")
        print(f"Series {len(runs)}/4 {series}", flush=True)


if __name__ == "__main__":
    if sys.argv[1:] not in ([], ["--check"]):
        sys.exit(2)
    try:
        if not sys.argv[1:] and os.getenv("NEMISIS_BENCHMARK_SERIES") == "1":
            capture_series()
        else:
            capture(bool(sys.argv[1:]))
    except (OSError, KeyError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        sys.exit(f"Benchmark failed. {error}")
