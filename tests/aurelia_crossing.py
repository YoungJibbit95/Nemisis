"""Verify an M4 miss and hit on a moving bot over real, reordered loopback UDP."""

from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import heapq
import math
import os
from pathlib import Path
import select
import socket
import subprocess
import sys
import time

from match_consensus import compare, forecasts, states


ROOT = Path(__file__).resolve().parents[1]
LOOPBACK = "127.0.0.1"
AUTHORED = (0x4D415408).to_bytes(4, "little")


def relay(sock, host, probe, deadline):
    """Keep the original datagrams intact. Send a duplicate one poll later and a stale copy."""
    queued, client = [], None
    sent_result = False
    counts = [[0] * 3 for _ in range(2)]
    while probe.poll() is None and time.monotonic() < deadline:
        now = time.monotonic()
        while queued and queued[0][0] <= now:
            _, direction, copy, destination, packet = heapq.heappop(queued)
            sock.sendto(packet, destination)
            counts[direction][copy] += 1
        timeout = min(.05, queued[0][0] - now) if queued else .05
        if not select.select([sock], [], [], timeout)[0]:
            continue
        try:
            packet, source = sock.recvfrom(65535)
        except ConnectionResetError as error:
            # Winsock reports a delayed send to the probe's closed UDP port
            # here, sometimes before process exit. Still require both clean
            # exits and matching results in the caller.
            if getattr(error, "winerror", None) != 10054 or not sent_result:
                raise
            break
        from_host = source == host
        if not from_host and client is None:
            client = source
        assert source in (host, client)
        destination = client if from_host else host
        # A snapshot's phase follows the protocol, type, token and slot.
        # Disturb only commands (4) and Playing snapshots (5) for authored maps.
        match_packet = packet.startswith(AUTHORED) and len(packet) >= 15
        if not match_packet or packet[4] != (5 if from_host else 4) or (from_host and packet[14] != 1):
            sock.sendto(packet, destination)
            if from_host and match_packet and packet[4] == 5 and packet[14] == 2:
                sent_result = True
            continue
        assert len(packet) <= 1200
        received = time.monotonic()
        for copy, delay in enumerate((.018, .035, .168)):
            heapq.heappush(queued, (received + delay, from_host, copy, destination, packet))
    print("UDP originals/duplicates/stale", "commands", counts[0], "snapshots", counts[1])
    assert min(counts[0] + counts[1]) >= 60, counts


def play_crossing(server, env, disturbed):
    deadline = time.monotonic() + 40
    with ThreadPoolExecutor(max_workers=2) as pool, ExitStack() as stack:
        def left():
            return max(0, deadline - time.monotonic())

        def start(*args):
            child = stack.enter_context(subprocess.Popen(
                [server, *args], cwd=ROOT, env=dict(env, NEMISIS_MATCH_AUDIT="crossing"),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)))
            stack.callback(child.kill)
            return child

        # A Debug client replaying pending inputs may produce fewer commands
        # than server ticks. Keep both trigger indices and two more crossings.
        host = start("--match-test-server=0", "--bind=127.0.0.1", "--match-bots=1", "--round=aurelia,duel,1,100,6")
        first = pool.submit(host.stdout.readline).result(timeout=left())
        assert first.startswith("MATCH_LISTEN "), first
        port = int(first.split()[1])
        host_log = pool.submit(host.stdout.read)
        if disturbed:
            sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
            sock.bind((LOOPBACK, 0))
        target = sock.getsockname()[1] if disturbed else port
        probe = start(f"--match-probe={LOOPBACK}:{target}")
        probe_log = pool.submit(probe.stdout.read)
        if disturbed:
            relay(sock, (LOOPBACK, port), probe, deadline)
        for child, log in ((probe, probe_log), (host, host_log)):
            code = child.wait(timeout=left())
            assert code == 0, (code, log.result(timeout=left())[-1000:])
        return host_log.result(timeout=left()), probe_log.result(timeout=left())


def rows(report, name):
    return [line.split()[1:] for line in report.splitlines() if line.startswith(name + " ")]


def check_crossing(server, env):
    for disturbed in (False, True):
        print("Aurelia crossing", "disturbed" if disturbed else "control")
        host, probe = play_crossing(server, env, disturbed)
        truth, seen = states(host, 1), states(probe, 1)
        assert rows(probe, "MATCH_SLOT") == [["0"]]
        assert list(truth) == list(range(1, 361))
        assert len(seen) >= 120 and max(seen) == 360
        assert rows(host, "MATCH_RESULT") == rows(probe, "MATCH_RESULT") != []
        for tick, actors in seen.items():
            for slot, actor in actors.items():
                compare(actor, truth[tick][slot], 0)
        peak, _ = forecasts(probe, seen, 0)
        xs = [actors[1].x for actors in truth.values()]
        assert min(xs) < -93.8 and max(xs) > -92.2, (min(xs), max(xs))
        sides = []
        for x in xs:
            side = 1 if x > -92.35 else -1 if x < -93.65 else 0
            if side and (not sides or sides[-1] != side):
                sides.append(side)
        assert sides == [1, -1, 1, -1, 1, -1, 1], sides
        print("bot x", min(xs), max(xs), "sides", sides, "peak pending", peak)

        print(*rows(host, "MATCH_STATS")[0])
        shots = [tuple(map(int, row)) for row in rows(host, "MATCH_SHOT")]
        assert [row[0] for row in shots] == [0, 0], shots
        shots = [row[1:] for row in shots]
        assert [command for command, _, _ in shots] == [60, 150], shots
        assert [(command, viewed) for command, viewed, _ in shots] == [
            tuple(map(int, row)) for row in rows(probe, "MATCH_AIM")]
        for command, viewed, fired in shots:
            assert viewed in seen and 0 < fired - viewed <= 12 and truth[fired][0].ack == command, shots
            confirmed = next(t for t, frame in seen.items() if frame[0].ack >= command)
            p, target = seen[confirmed][0], seen[confirmed][1]
            assert (p.magazine, p.hits, target.hp) == ((29, 0, 150) if command == 60 else (28, 1, 122))
            print("input", command, "observed", viewed, "server", fired, "received", confirmed,
                  "ack", p.ack, "ammo", p.magazine, "hits", p.hits, "target HP", target.hp)
        for tick, frame in truth.items():
            p, bot = frame[0], frame[1]
            assert p.weapon == "ar_01" and math.dist((p.x, p.y, p.z), (-94.1, 0, -38.8)) < .02, p
            assert bot.ack == tick and abs(bot.z + 48) < .02 and abs(bot.x + 93) < 1.15, bot
            assert 0 <= p.ack - truth[max(1, tick - 1)][0].ack <= 1, p
            hit = int(tick >= shots[1][2])
            assert (p.magazine, p.hits, bot.hp) == (30 - int(tick >= shots[0][2]) - hit, hit, 150 - 28 * hit), (p, bot)

        # MATCH_STATE suppresses repeated ticks. Count actual reconciliation calls separately.
        late = [tuple(map(int, row)) for row in rows(probe, "MATCH_LATE")]
        same = sum(t == current for t, current in late)
        older = sum(t < current for t, current in late)
        stale = int(rows(host, "MATCH_STALE_BATCHES")[0][0])
        print("received duplicate/older snapshots", same, older, "stale command batches", stale)
        if disturbed:
            assert min(same, older, stale) > 0
        applied, replayed, corrections = [], 0, []
        for tick, count, distance in rows(probe, "MATCH_APPLY"):
            applied.append(int(tick))
            replayed += int(count)
            corrections.append(float(distance))
        print("applied", len(applied), "duplicates", len(applied) - len(set(applied)),
              "replays", replayed, "corrections >1mm", sum(d > .001 for d in corrections),
              "peak metres", max(corrections, default=0))
        assert applied == list(seen), "Reconciliation must consume each observed tick exactly once"
        assert all(math.isfinite(d) for d in corrections)
        if disturbed:
            assert replayed > 0


if __name__ == "__main__":
    check_crossing(Path(sys.argv[1]).resolve(), os.environ)
