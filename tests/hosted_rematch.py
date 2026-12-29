"""Two persistent game clients, one loopback server and delayed real round-one packets."""
import contextlib
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from local_match import read_listing


def forward(sock, server, stop, events):
    """Impair player zero only. The other player connects to the host directly."""
    client = token = offer = result = command = consent = None
    while not stop.is_set():
        try:
            data, source = sock.recvfrom(1500)
        except socket.timeout:
            continue
        version, = struct.unpack_from("<I", data)
        if source == server:
            if version == 0x4C425903 and "new" not in events:
                offer = data
            if version == 0x4D415407 and data[4] == 5:
                session, = struct.unpack_from("<Q", data, 5)
                token = token or session
                phase = data[14]
                if session == token and phase == 2:
                    result = data
                if session != token and phase == 0 and "new" not in events:
                    events.add("new")
                    continue  # lose the first new lobby packet
                if session != token and phase == 1 and "replayed" not in events:
                    assert command and result and offer and consent
                    for packet in (command, consent, struct.pack("<IBQ", version, 10, token)):
                        sock.sendto(packet, server)
                    for packet in (offer, result):
                        sock.sendto(packet, client)
                    events.add("replayed")
            sock.sendto(data, client)
        else:
            client = source
            if version == 0x4D415407 and data[4] == 4 and "new" not in events:
                command = data
            if version == 0x4C425904 and "new" not in events:
                revision, = struct.unpack_from("<Q", data, 20)
                if revision == 1:
                    consent = data
                if revision == 2 and consent:
                    sock.sendto(data, server)
                    sock.sendto(consent, server)  # superseded vote arrives after cancellation
                    events.add("withdrawn")
                    continue
            if version == 0x4D415407 and data[4] == 6 and "new" in events and "ready" not in events:
                events.add("ready")
                continue  # lose one map acknowledgement too
            sock.sendto(data, server)


def main(server, client):
    root = Path(__file__).resolve().parents[1]
    with contextlib.ExitStack() as stack:
        home = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        env = dict(os.environ, HOME=str(home), LOCALAPPDATA=str(home), NEMISIS_MATCH_FEEDBACK="1")
        directory = home / "Nemisis/LocalServers"
        processes = []

        def launch(*args):
            output = stack.enter_context(tempfile.TemporaryFile(mode="w+t", encoding="utf-8"))
            proc = stack.enter_context(subprocess.Popen(args, cwd=root, env=env, stdout=output,
                                                        stderr=subprocess.STDOUT))
            stack.callback(lambda: proc.kill() if proc.poll() is None else None)
            print("PID", proc.pid, *args, flush=True)
            processes.append((proc, output))
            return proc

        def listing():
            return next((row for path in directory.glob("*.live") if (row := read_listing(path))), None)

        def wait(predicate, seconds=6):
            end = time.monotonic() + seconds
            while time.monotonic() < end:
                row = listing()
                if row and predicate(row):
                    return row
                time.sleep(.025)
            raise AssertionError(f"Expected server transition, last listing {listing()}")

        host = launch(server, "--bind=127.0.0.1", "--match-server=0", "--round=outer-facility,duel,1,100,5",
                      "--match-bots=1")
        server_row = wait(lambda row: row.state == "waiting")
        proxy = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        proxy.bind(("127.0.0.1", 0))
        proxy.settimeout(.1)
        stop, events = threading.Event(), set()
        relay = threading.Thread(target=forward, args=(proxy, ("127.0.0.1", server_row.port), stop, events))
        relay.start()
        stack.callback(relay.join, 1)
        stack.callback(stop.set)
        first = launch(client, f"--join=127.0.0.1:{proxy.getsockname()[1]}")
        wait(lambda row: row.state == "playing" and row.rules.bots == 1)
        second = launch(client, f"--join=127.0.0.1:{server_row.port}")
        logs = []
        try:
            previous = None
            decisions = []
            deadline = time.monotonic() + 42
            while time.monotonic() < deadline:
                row = listing()
                if row and row != previous:
                    assert row.id == server_row.id and row.port == server_row.port
                    if row.state == "rematch":
                        print("DECISION", row.players, row.ready, row.rules.bots, row.blue, row.red, flush=True)
                        assert row.blue and row.joinable == (row.players < 2)
                        decisions.append((row.players, row.ready, row.rules.bots))
                    previous = row
                if first.poll() is not None or second.poll() not in (0, None):
                    break
                time.sleep(.025)
            assert first.wait(timeout=2) == second.wait(timeout=2) == 0
            (directory / (server_row.id + ".stop")).touch()
            assert host.wait(timeout=4) == 0
        finally:
            for proc, log in processes:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait(timeout=3)
                log.seek(0)
                logs.append(log.read())
                print(logs[-1], flush=True)
        assert events == {"withdrawn", "new", "ready", "replayed"}, events
        assert decisions[:4] == [(2, 0, 0), (2, 1, 0), (2, 0, 0), (2, 1, 0)], decisions
        assert (1, 0, 1) in decisions
        assert logs[0].count("MATCH_RESULT 300 0 ") == 2
        for index, log in enumerate(logs[1:]):
            assert f"RESET round=2 slot={index} timer=300 score=0:0 ack=0" in log
            assert log.count("RESULT round=") == 2
        assert "REJOIN same result slot=1" in logs[2] and "REFILL slot=0 bots=1" in logs[1]
        print("PASS rematch, cancellation, delayed packets, rejoin and bot refill", flush=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
