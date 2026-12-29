"""Loopback acceptance for a two-map series, a replay and an ungraceful exit."""
import contextlib
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from local_match import read_listing

A = "--series-round=aurelia,duel,1,7,4,0"
B = "--series-round=nysa,tdm,2,11,5,2"


def main(server, client):
    with contextlib.ExitStack() as stack:
        home = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        env = dict(os.environ, HOME=str(home), LOCALAPPDATA=str(home), NEMISIS_MATCH_FEEDBACK="1")
        directory = home / "Nemisis/LocalServers"
        host = [server, "--bind=127.0.0.1", "--match-server=0"]
        bad = [(A,), (A, B, "--match-bots=0"), ("--round=aurelia,duel,1,7,4", B),
               (A, B.replace("2,11", "6,11")), (A, B[:-1] + "4"), (B, A.replace("7,4", "0,4")),
               (A, B + ",1"), (B,) * 65]
        for args in bad:
            p = subprocess.run([*host, *args], env=env, cwd=ROOT, capture_output=True, timeout=5)
            assert p.returncode == 2 and b"MATCH_LISTEN" not in p.stdout and p.stderr, args
        print("Rejected", len(bad), "invalid configurations before listen")
        processes = []

        def launch(*args):
            output = stack.enter_context(tempfile.TemporaryFile(mode="w+t", encoding="utf-8"))
            proc = stack.enter_context(subprocess.Popen(args, cwd=ROOT, env=env, stdout=output,
                                                        stderr=subprocess.STDOUT))
            stack.callback(lambda: proc.kill() if proc.poll() is None else None)
            print("PID", proc.pid, *args, flush=True)
            processes.append((proc, output))
            return proc

        def listing():
            return next((row for path in directory.glob("*.live") if (row := read_listing(path))), None)

        browser = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        browser.bind(("127.0.0.1", 0))
        browser.settimeout(.3)
        proc = launch(*host, A, B)
        logs = []
        observed = []
        try:
            deadline = time.monotonic() + 10
            while not (initial := listing()) and proc.poll() is None and time.monotonic() < deadline:
                time.sleep(.025)
            assert initial and initial.state == "waiting" and initial.rules.map_id == "aurelia"
            target = ("127.0.0.1", initial.port)
            clients = [launch(client, f"--join=127.0.0.1:{initial.port}") for _ in range(2)]
            deadline = time.monotonic() + 48
            query = 0
            while time.monotonic() < deadline and any(p.poll() is None for p in clients):
                assert proc.poll() is None and all(p.poll() in (None, 0) for p in clients)
                time.sleep(.08)
                row = listing()
                if not row:
                    continue
                assert (row.id, row.port) == (initial.id, initial.port)
                if row.state not in ("playing", "rematch"):
                    continue
                query += 1
                browser.sendto(struct.pack("<IQQ", 0x4C425905, query, 0), target)
                packet, source = browser.recvfrom(128)
                kind, reply, map_id, mode, size, phase, humans, bots, ready, free = struct.unpack("<IQ8B", packet)
                assert source == target and (kind, reply) == (0x4C425906, query)
                if row != listing():  # transition during observation
                    continue
                # UDP remains live even when the local disk is stalled.
                # Keep this exact reply and require its publication within
                # two 500 ms heartbeats. Never substitute a later UDP sample.
                published = time.monotonic() + 1
                expected = ("waiting", "playing", "rematch", "finished")[phase]
                while (not row or row.state != expected or row.players != humans or
                       row.rules.bots != bots or (phase == 2 and row.ready != ready)):
                    assert time.monotonic() < published, (query, expected, humans, bots, ready, row)
                    time.sleep(.01)
                    row = listing()
                assert (row.id, row.port) == (initial.id, initial.port)
                r = row.rules
                assert (map_id, mode, size, r.score, r.seconds) == (
                    (4, 0, 1, 7, 4) if r.map_id == "aurelia" else (3, 1, 2, 11, 5))
                if phase == 0:
                    assert free == 2 * r.team - row.players - r.bots
                    continue
                assert (phase, humans, bots, free) == (
                    1 if row.state == "playing" else 2, row.players, r.bots, 2 * r.team - row.players)
                assert row.joinable == bool(free)
                if phase == 2:
                    assert row.ready == ready
                state = (r.map_id, row.state, humans, bots, free)
                if not observed or state != observed[-1]:
                    observed.append(state)
                    print("LISTING + UDP", *state, flush=True)
            assert all(p.wait(timeout=2) == 0 for p in clients)
            (directory / (initial.id + ".stop")).touch()
            assert proc.wait(timeout=4) == 0
        finally:
            for p, log in processes:
                if p.poll() is None:
                    p.kill()
                    p.wait(timeout=3)
                log.seek(0)
                logs.append(log.read())
                print(logs[-1], flush=True)
        assert [s for s in observed if s[1] == "playing"] == [
            ("aurelia", "playing", 2, 0, 0), ("nysa", "playing", 2, 2, 2),
            ("nysa", "playing", 2, 2, 2), ("aurelia", "playing", 1, 1, 1)]
        announced = [s.split() for s in logs[0].splitlines() if s.startswith("MATCH_SERIES 1 ")]
        results = [s.split() for s in logs[0].splitlines() if s.startswith("MATCH_SERIES_RESULT 1 ")]
        assert [line[3:6] for line in announced[:4]] == [["1", "1", "2"], ["2", "2", "2"],
                                                       ["3", "2", "2"], ["4", "1", "2"]]
        assert len(results) >= 3
        assert int(results[0][5]) > 0, "Aurelia must score before the Nysa reset"
        for i, line in enumerate(results[:3], start=1):
            assert line[3:5] == announced[i-1][3:5] and line[7] == "0"
            for log in logs[1:]:
                assert f"RESULT run={i} blue={line[5]} red={line[6]}" in log and "SPLIT held" in log
        assert any("DROP without LEAVE" in log for log in logs)
        assert any("PLAY run=4 slot=0 humans=1 bots=1" in log for log in logs)
        print("PASS series, next, replay, silent exit, backfill, browser and results")
        small = launch(*host, "--series-round=outer-facility,tdm,2,100,2,1", A)
        deadline = time.monotonic() + 8
        while not (initial := listing()) and small.poll() is None and time.monotonic() < deadline:
            time.sleep(.025)
        assert initial and initial.rules.map_id == "outer-facility"
        subprocess.run([client, f"--join=127.0.0.1:{initial.port}", "--smaller-map"], cwd=ROOT, env=env,
                       check=True, timeout=28)
        (directory / (initial.id + ".stop")).touch()
        assert small.wait(timeout=4) == 0


if __name__ == "__main__":
    main(*sys.argv[1:])
