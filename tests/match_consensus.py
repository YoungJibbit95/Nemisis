"""Compare every observed network frame against its original server tick."""

import contextlib
import math
import os
from collections import namedtuple
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import time


def play(server, client, rules, *, cwd=None, directory=None, timeout=30, env=None, cold_start=False):
    """Drain all peers concurrently. Do not write trace files on the tick path."""
    arena, mode, size, limit, seconds = rules
    deadline = time.monotonic() + timeout
    env = dict(os.environ if env is None else env, NEMISIS_MATCH_AUDIT="1")
    with ThreadPoolExecutor(max_workers=2 * size + 1) as pool, contextlib.ExitStack() as stack:
        def stop(child):
            if child.poll() is None:
                child.kill()
            child.wait(timeout=5)

        def start(program, *flags, environment=env):
            child = subprocess.Popen([program, *flags], cwd=cwd, env=environment, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, errors="replace",
                                     creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            stack.callback(child.stdout.close)
            stack.callback(stop, child)
            return child

        def left():
            return max(0, deadline - time.monotonic())

        host = start(server, "--match-test-server=0", "--bind=127.0.0.1",
                     f"--round={arena},{mode},{size},{limit},{seconds}")
        first = pool.submit(host.stdout.readline).result(timeout=left())
        assert first.startswith("MATCH_LISTEN "), first
        port = int(first.split()[1])
        host_log = pool.submit(host.stdout.read)
        readers = []
        for i in range(2 * size):
            options = dict(env, NEMISIS_MATCH_AUDIT="cold", NEMISIS_MATCH_FEEDBACK="1") if cold_start and i == 0 else env
            peer = start(client, f"--match-probe=127.0.0.1:{port}", environment=options)
            readers.append((f"peer-{i}", peer, pool.submit(peer.stdout.read)))
        reports = []
        for name, child, reader in [*readers, ("host", host, host_log)]:
            code = child.wait(timeout=left())
            report = (first if child is host else "") + reader.result(timeout=left())
            if directory is not None:
                folder = Path(directory)
                folder.mkdir(parents=True, exist_ok=True)
                (folder / f"{name}.log").write_text(report, encoding="utf-8")
            assert code == 0, (name, code, report[-1000:])
            reports.append(report)
        if cold_start:
            marker = "MATCH_COLD_START delay_ms=9000"
            assert reports[0].count(marker) == 1
            before, after = reports[0].split(marker)
            for part in (before, after):
                assert any(line.startswith("MATCH_JOIN ") and line.endswith(" handshake")
                           for line in part.splitlines()), "Cold load did not renegotiate the expired seat"
        return reports


State = namedtuple("State", "tick remaining phase red blue slot ack spawn respawn dead hp score hits "
                            "weapon magazine other x y z vx vy vz mode yaw pitch")


def states(report, size):
    frames = {}
    for line in report.splitlines():
        if not line.startswith("MATCH_STATE "):
            continue
        fields = line.split()[1:]
        assert len(fields) == len(State._fields), line
        row = State(*(value if field == "weapon" else
                      float(value) if field in ("hp", "x", "y", "z", "vx", "vy", "vz", "yaw", "pitch")
                      else int(value) for field, value in zip(State._fields, fields)))
        actors = frames.setdefault(row.tick, {})
        assert row.slot not in actors and 0 <= row.slot < 2 * size, row
        actors[row.slot] = row
    assert frames and all(len(actors) == 2 * size for actors in frames.values()), "Missing state or seat"
    assert list(frames) == sorted(frames), "Snapshot time moved backwards"
    return frames


def compare(actual, expected, observer):
    # SnapshotMessages sends full precision to the owner. Remote pose uses
    # quarter-metre/s velocity components and whole degrees for pitch.
    remote = observer != expected.slot
    for field in State._fields:
        value, reference = getattr(actual, field), getattr(expected, field)
        if remote and field in ("vx", "vy", "vz"):
            reference = min(31.75, max(-32, reference))
            same = abs(value - reference) <= .125001
        elif remote and field == "pitch":
            same = abs(value - reference) <= .500001
        else:
            same = value == reference
        assert same, (observer, actual.tick, actual.slot, field, value, reference)


def forecasts(report, frames, slot):
    pending = {}
    peak = 0
    for line in report.splitlines():
        if not line.startswith("MATCH_FORECAST "):
            continue
        _, tick, count, x, y, z, mag, hp, score = line.split()
        tick, count = int(tick), int(count)
        assert tick not in pending and 0 <= count <= 120, line
        pending[tick] = count
        p = frames[tick][slot]
        assert (float(hp), int(score)) == (p.hp, p.score), (line, p)
        lead = math.dist((float(x), float(y), float(z)), (p.x, p.y, p.z))
        assert math.isfinite(lead), line
        peak = max(lead, peak)
        # Outstanding commands may already have moved the owner or fired.
        if not count:
            assert lead == 0 and int(mag) == p.magazine, (line, p)
    assert pending.keys() == frames.keys() and pending[max(frames)] == 0 and max(pending.values()) > 0
    return max(pending.values()), peak


def validate(reports, rules):
    arena, mode, size, limit, seconds = rules
    header = reports[-1].splitlines()
    assert f"MATCH_ROUND {arena} {mode} {size}" in header
    assert header.count(f"MATCH_ROSTER team0={size} team1={size} ready={2 * size}") == 1
    assert len(reports) == 2 * size + 1 and not any(line.startswith("MATCH_DISCONNECT ") for line in header)
    server = states(reports[-1], size)
    end = max(server)
    assert list(server) == list(range(1, end + 1))
    terminal = server[end][0]
    assert terminal.remaining == 0 or max(terminal.red, terminal.blue) == limit, terminal
    results = [[line for line in report.splitlines() if line.startswith("MATCH_RESULT ")] for report in reports]
    assert len(results[-1]) == 1 and all(result == results[-1] for result in results), results
    travel = [0.] * (2 * size)
    deaths, spawns = [], []
    for tick, actors in server.items():
        scores = tuple(sum(p.score for p in actors.values() if p.slot % 2 == team) for team in (0, 1))
        for i, p in actors.items():
            assert tick + p.remaining == seconds * 60 and (p.red, p.blue) == scores, p
            assert p.phase == (2 if tick == end else 1) and p.dead == (p.hp == 0), p
            assert 0 <= p.hp <= 150 and 0 <= p.ack <= tick and 0 <= p.spawn <= tick, p
            if tick == 1:
                continue
            prev = server[tick - 1][i]
            assert prev.ack <= p.ack and prev.score <= p.score and prev.hits <= p.hits, (prev, p)
            if p.dead and not prev.dead:
                assert p.respawn == 90, p
                deaths.append((i, tick))
            elif prev.dead and not p.dead:
                assert p.spawn == tick and p.hp == 150 and (i, tick - 90) in deaths, p
                spawns.append((i, tick))
            elif not p.dead:
                travel[i] += math.dist((prev.x, prev.y, prev.z), (p.x, p.y, p.z))
    assert min(travel) > 1 and deaths and spawns and sum(p.hits for p in server[end].values()), (travel, deaths, spawns)
    assert all(p.ack > 0 for p in server[end].values())
    if arena == "aurelia":
        assert end == seconds * 60 and all(p.hits > 0 for p in server[end].values()), server[end]
    observed = set()
    for report in reports[:-1]:
        assert f"MATCH_RULES {arena} {mode} {size}" in report.splitlines()
        slot, = [int(line.split()[1]) for line in report.splitlines() if line.startswith("MATCH_SLOT ")]
        assert 0 <= slot < 2 * size and slot not in observed
        observed.add(slot)
        frames = states(report, size)
        assert max(frames) == end and len(frames) >= .35 * end, (slot, end, len(frames))
        for tick, actors in frames.items():
            for i, actor in actors.items():
                compare(actor, server[tick][i], slot)
        for i, spawn in spawns:
            assert any(row[i].dead for t, row in frames.items() if spawn - 90 <= t < spawn)
            assert any(row[i].spawn == spawn for row in frames.values()), (slot, i, spawn)
        window, lead = forecasts(report, frames, slot)
        print(f"MATCH_SYNC {arena} {mode} peer={slot} snapshots={len(frames)} "
              f"max_pending={window} max_predicted_lead_m={lead:.4f} final_pending=0", flush=True)
    assert observed == set(range(2 * size)), observed
    print(f"MATCH_CONSENSUS {arena} {mode} {size} ticks={end} travel_m={[round(v, 3) for v in travel]} "
          f"deaths={deaths} respawns={spawns} result={results[-1][0]}", flush=True)
