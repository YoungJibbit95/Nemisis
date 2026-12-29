"""Headless loopback host, real UDP client, authoritative bot seats and cooperative stop."""
import contextlib
import os
from pathlib import Path
import queue
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from match_test_network import lagged_endpoint
from local_match import read_listing


def wait_state(directory, phase, seats=None, timeout=6):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        for path in directory.glob("*.live"):
            try:
                fields = path.read_text().split()
            except OSError:
                continue
            if len(fields) == 13 and fields[10] == phase and (seats is None or fields[8:10] == seats):
                assert fields[0] == "NEM2" and path.stem == fields[1] and 0 < int(fields[-1]) < 2**64
                return fields
        time.sleep(.04)
    raise RuntimeError(f"No {phase} advertisement with seats {seats} in {directory}")


def live_join(server, env, directory):
    """Block READY, try a competing join, then drop and replace the second client."""
    env = dict(env, NEMISIS_MATCH_FEEDBACK="1")
    with contextlib.ExitStack() as cleanup:
        def launch(*args, watch=False):
            output = subprocess.PIPE if watch else cleanup.enter_context(tempfile.TemporaryFile(mode="w+t", encoding="utf-8"))
            proc = cleanup.enter_context(subprocess.Popen(
                [server, *args], env=env, stdout=output, stderr=subprocess.STDOUT, text=True))
            cleanup.callback(lambda: proc.kill() if proc.poll() is None else None)
            if watch:
                output = queue.Queue()
                def collect():
                    for line in proc.stdout:
                        output.put(line)
                threading.Thread(target=collect, daemon=True).start()
            return proc, output

        host, status = launch("--match-server=0", "--bind=127.0.0.1",
                              "--round=outer-facility,duel,1,100,16", "--match-bots=1")
        row = wait_state(directory, "waiting", ["1", "0"])
        port = row[2]
        probe = "--match-probe=" + port
        first, first_log = launch(probe)
        wait_state(directory, "playing", ["1", "1"])
        listing = directory / (row[1] + ".live")
        assert read_listing(listing).joinable
        release, held = threading.Event(), queue.Queue()
        relay, _, admitted = cleanup.enter_context(lagged_endpoint(
            ("127.0.0.1", int(port)), ready_release=release, held_snapshots=held))
        second, second_log = launch(f"--match-probe={relay}", watch=True)
        assert admitted.wait(3)
        wait_state(directory, "playing", ["0", "2"])
        assert not read_listing(listing).joinable
        initial = held.get(timeout=3)
        contender = subprocess.run([server, probe], env=env, text=True, capture_output=True, timeout=3)
        assert contender.returncode and " full" in contender.stdout, contender
        later = held.get(timeout=3)
        assert initial[:2] == later[:2] == (0, 0) and 0 < initial[2] < later[2], (initial, later)
        release.set()
        # A fixed sleep can race the lossy ready packet. Wait for the first
        # command acknowledgement before simulating an abrupt disconnect.
        deadline = time.monotonic() + 4
        log = ""
        while "MATCH_RECONCILE slot=1" not in log:
            log += second_log.get(timeout=max(0, deadline - time.monotonic()))
        assert " loading" in log, log
        second.kill()
        second.wait(timeout=2)
        restored = wait_state(directory, "playing", ["1", "1"], timeout=10)
        assert restored[1:4] == row[1:4] and int(restored[11]) < int(row[11])
        guest, guest_log = launch(probe)
        wait_state(directory, "playing", ["0", "2"])
        for client, stream, slot in [(first, first_log, 0), (guest, guest_log, 1)]:
            assert client.wait(timeout=10) == 0
            stream.seek(0)
            log = stream.read()
            assert f"MATCH_RECONCILE slot={slot}" in log and "MATCH_RESULT 960 0 " in log, log
        # The final snapshot precedes the host result and its next lobby.
        assert wait_state(directory, "waiting")[1] == row[1]
        (directory / (row[1] + ".stop")).touch()
        assert host.wait(timeout=4) == 0
        status.seek(0)
        trace = status.read()
        prefix = f"MATCH_STATUS 2 {port} playing outer-facility duel 1 "
        assert prefix+"2 1 0 " in trace and prefix+"2 2 0 " in trace, trace
        assert "MATCH_DISCONNECT slot=1" in trace and trace.count("MATCH_RESULT ") == 1, trace
        print("Late join, load reservation, contention, timeout, refill and rejoin passed")


def main():
    server = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as home:
        env = dict(os.environ, LOCALAPPDATA=home, HOME=home)
        directory = Path(home) / "Nemisis/LocalServers"
        for invalid in (["--match-bots=2"], ["--match-bots=1", "--bind=0.0.0.0"],
                        ["--match-bots=-1"], ["--match-bots=0", "--match-bots=1"],
                        ["--bot-difficulty="], ["--bot-difficulty=unknown"],
                        ["--bot-difficulty=easy", "--bot-difficulty=hard"],
                        ["--bind=127.0.0.1", "--bind=0.0.0.0"]):
            result = subprocess.run([server, "--match-server=0", *invalid], env=env, timeout=3)
            assert result.returncode == 2, invalid

        with subprocess.Popen([server, "--match-server=0", "--bind=127.0.0.1",
                               "--round=dev-range,tdm,2,100,7", "--match-bots=3",
                               "--bot-difficulty=normal"], env=env) as host:
            try:
                row = wait_state(directory, "waiting")
                assert row[3:10] == ["dev-range", "tdm", "2", "100", "7", "3", "0"]
                with subprocess.Popen([server, "--match-probe=" + row[2]], env=env,
                                      stdout=subprocess.PIPE, text=True) as client:
                    try:
                        playing = wait_state(directory, "playing")
                        assert playing[1:3] == row[1:3] and playing[9] == "1"
                        text, _ = client.communicate(timeout=18)
                        print(text)
                        assert client.returncode == 0 and "MATCH_RECONCILE" in text
                    finally:
                        if client.poll() is None:
                            client.kill()
                result = text.split("MATCH_RESULT ")[-1].split()
                assert int(result[0]) == 420
                # Every bot submitted a normal command for each authoritative
                # tick. Require evidence of combat as well as an occupied seat.
                bots = [result[2 + 8*i:10 + 8*i] for i in range(1, 4)]
                assert all(int(actor[4]) == 420 for actor in bots)
                assert any(int(actor[3]) > 0 for actor in bots)
                again = wait_state(directory, "waiting")
                assert again[1] == row[1] and again[-1] != row[-1]
                (directory / (row[1] + ".stop")).touch()
                assert host.wait(timeout=4) == 0 and not list(directory.glob("*.live"))
            finally:
                if host.poll() is None:
                    host.kill()
        live_join(server, env, directory)


if __name__ == "__main__":
    main()
