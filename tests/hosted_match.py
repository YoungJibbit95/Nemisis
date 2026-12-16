"""Run the dedicated host and headless probes through a mixed-map rotation."""

import contextlib
import queue
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from match_test_network import lagged_endpoint


DUEL_SECONDS = 20
ROUNDS = (
    ("dev-range", "tdm", 6, 10000, 2, False),
    ("outer-facility", "duel", 1, 2, DUEL_SECONDS, True),
    ("helion", "duel", 1, 10000, 2, False),
    ("helion", "tdm", 2, 10000, 2, False),
    ("nysa", "duel", 1, 10000, 2, False),
    ("nysa", "tdm", 2, 10000, 2, False),
)


def stop_process(process):
    if process.poll() is None:
        process.kill()
    process.wait(timeout=5)


def server_lines(stream, output):
    for line in stream:
        print(line, end="", flush=True)
        output.put(line.strip())
    output.put(None)


def wait_for_line(output, transcript, prefix, deadline):
    while True:
        for line in transcript:
            if line.startswith(prefix):
                return line
        try:
            line = output.get(timeout=max(0, deadline - time.monotonic()))
        except queue.Empty as error:
            raise AssertionError(f"Timed out waiting for {prefix!r}: {transcript}") from error
        assert line is not None, f"Server exited while waiting for {prefix!r}: {transcript}"
        transcript.append(line)


def play_round(executable, workspace, server, player_count, rules, deadline, impair=False):
    with contextlib.ExitStack() as cleanup:
        processes = []
        dropped_counts = []
        ready_release = threading.Event()
        held_snapshots = queue.Queue()
        for index in range(player_count):
            port = server[1]
            if impair:
                hold = index == 1
                port, dropped, admitted = cleanup.enter_context(lagged_endpoint(
                    server, ready_release=ready_release if hold else None, held_snapshots=held_snapshots
                ))
                dropped_counts.append(dropped)
            report = cleanup.enter_context(tempfile.TemporaryFile(mode="w+", encoding="utf-8", errors="replace"))
            probe = subprocess.Popen(
                [executable, f"--match-probe={server[0]}:{port}"],
                cwd=workspace,
                stdout=report,
                stderr=subprocess.STDOUT,
            )
            cleanup.callback(stop_process, probe)
            processes.append((probe, report))
            if impair and index == 0:
                assert admitted.wait(5), "First duel client did not receive a lobby snapshot"
                # Hold one admitted player in the lobby beyond the eight-second peer timeout.
                time.sleep(8.5)
            if impair and index == 1:
                # These snapshots are observed only after the admitted peer's Ready was withheld.
                ready_deadline = time.monotonic() + 6
                for _ in range(3):
                    try:
                        state = held_snapshots.get(timeout=max(0, ready_deadline - time.monotonic()))
                    except queue.Empty as error:
                        raise AssertionError("No Waiting snapshots after withholding Ready") from error
                    assert state == (0, 0, 0, DUEL_SECONDS * 60), state
                ready_release.set()
                print("MATCH_READY_GATE waiting_snapshots=3 tick=0", flush=True)

        slots = []
        results = []
        for probe, report in processes:
            try:
                code = probe.wait(timeout=max(0, deadline - time.monotonic()))
            except subprocess.TimeoutExpired:
                report.seek(0)
                print(report.read(), end="", flush=True)
                raise
            report.seek(0)
            lines = report.read().splitlines()
            assert code == 0, (probe.pid, code, lines)
            assert f"MATCH_RULES {rules}" in lines, lines
            slot_lines = [line for line in lines if line.startswith("MATCH_SLOT ")]
            round_results = [line for line in lines if line.startswith("MATCH_RESULT ")]
            assert len(slot_lines) == len(round_results) == 1, lines
            slots.append(int(slot_lines[0].split()[1]))
            if impair:
                # The first client waits alone and both then remain in Waiting behind the ready gate.
                slot = slots[-1]
                if slot == 0:
                    assert "MATCH_LOBBY slot=0 members=1" in lines, lines
                assert f"MATCH_LOBBY slot={slot} members=3" in lines, lines
            results.append(round_results[0])

        assert sorted(slots) == list(range(player_count)), slots
        if impair:
            assert slots[0] == 0, "First duel client lost its slot while waiting"
        assert len(set(results)) == 1, results
        for dropped in dropped_counts:
            assert all(dropped), f"Expected losses in both directions, observed {dropped}"
        if dropped_counts:
            print(f"MATCH_RELAY_DROPS {dropped_counts}", flush=True)
        print(f"MATCH_PROBE_CONSENSUS players={player_count}", flush=True)
        return results[0]


def match_result(line, players):
    fields = line.split()[1:]
    assert len(fields) == 2 + 10 * players, line
    tick, remaining = map(int, fields[:2])
    acknowledgements = [int(fields[2 + 8 * slot + 4]) for slot in range(players)]
    assert tick > 0 and all(ack > 0 for ack in acknowledgements), line
    return tick, remaining


def match_stats(line, ticks, players):
    stats = dict(field.split("=", 1) for field in line.split()[1:])
    assert int(stats["ticks"]) == ticks, stats
    assert 0 < int(stats["max_datagram"]) <= 1200, stats
    assert int(stats["snapshot_bytes"]) > int(stats["datagrams"]) > 0, stats
    assert 0 <= float(stats["avg_us"]) <= float(stats["max_us"]), stats
    assert 0 < float(stats["p95_us"]) <= float(stats["max_us"]) + 100, stats
    assert 0 <= int(stats["over_budget"]) <= ticks, stats
    payload_per_client = int(stats["snapshot_bytes"]) * 60 / (ticks * players)
    print(f"MATCH_PROFILE players={players} payload_bytes_per_client_second={payload_per_client:.0f}", flush=True)


def check_invalid_cli(executable):
    cases = [
        ["--match-server=0", "--round=dev-range,duel,2,10,2"],
        ["--match-server=0", "--round=outer-facility,tdm,7,10,2"],
        ["--match-server=0", "--round=helion,tdm,3,10,2"],
        ["--match-server=0", "--round=nysa,duel,2,10,2"],
        ["--match-server=0", "--round=nysa,tdm,3,10,2"],
        ["--match-server=0", "--bind=300.0.0.1"],
        ["--match-probe=127.0.0.1:0"],
    ]
    for flags in cases:
        result = subprocess.run(
            [executable, *flags], capture_output=True, text=True, timeout=5, check=False
        )
        assert result.returncode == 2 and "MATCH_LISTEN " not in result.stdout, (flags, result)
    with tempfile.TemporaryDirectory(prefix="nemisis-empty-map-root-") as directory:
        result = subprocess.run(
            [executable, "--match-server=0", "--round=outer-facility,duel,1,10,2", "--round=nysa,duel,1,10,2"],
            cwd=directory, capture_output=True, text=True, timeout=5, check=False
        )
        assert result.returncode != 0 and "nysa.map" in result.stderr and "MATCH_LISTEN " not in result.stdout, result


def start_host(executable, workspace, cleanup, rounds, deadline):
    server = subprocess.Popen(
        [executable, "--match-server=0", "--bind=127.0.0.1", *rounds],
        cwd=workspace,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    cleanup.callback(server.stdout.close)
    cleanup.callback(stop_process, server)
    output = queue.Queue()
    reader = threading.Thread(target=server_lines, args=(server.stdout, output), daemon=True)
    reader.start()
    transcript = []
    listening = wait_for_line(output, transcript, "MATCH_LISTEN ", min(deadline, time.monotonic() + 10))
    return server, output, transcript, ("127.0.0.1", int(listening.split()[1]))


def check_layout_mismatch(executable, workspace):
    relative_map = Path("assets/maps/prototypes/helion.map")
    relative_spawns = Path("assets/maps/multiplayer/helion.match")
    original_map = (workspace / relative_map).read_text(encoding="utf-8")
    original_spawns = (workspace / relative_spawns).read_text(encoding="utf-8")
    modified = original_map.splitlines()
    for index, line in enumerate(modified):
        fields = line.split()
        if fields[:3] == ["box", "rim_x-1", "wall"]:
            fields[3] = str(float(fields[3]) + 0.125)
            modified[index] = " ".join(fields)
            break
    assert modified != original_map.splitlines(), "Missing Helion rim in the production collision map"
    modified_spawns = original_spawns.splitlines()
    for index, line in enumerate(modified_spawns):
        fields = line.split()
        if fields[:3] == ["spawn", "0", "0"]:
            fields[-1] = str(float(fields[-1]) + 0.125)
            modified_spawns[index] = " ".join(fields)
            break
    assert modified_spawns != original_spawns.splitlines(), "Missing Helion team 0 leader spawn"
    revisions = (
        ("geometry", "\n".join(modified) + "\n", original_spawns),
        ("spawn", original_map, "\n".join(modified_spawns) + "\n"),
    )
    with contextlib.ExitStack() as cleanup:
        _, output, transcript, endpoint = start_host(
            executable, workspace, cleanup, ["--round=helion,duel,1,2,4"], time.monotonic() + 10
        )
        assert wait_for_line(output, transcript, "MATCH_ROUND ", time.monotonic() + 10) == "MATCH_ROUND helion duel 1"
        for kind, geometry, spawns in revisions:
            with tempfile.TemporaryDirectory(prefix="nemisis-layout-") as directory:
                client_workspace = Path(directory)
                for path, content in [(relative_map, geometry), (relative_spawns, spawns)]:
                    destination = client_workspace / path
                    destination.parent.mkdir(parents=True)
                    destination.write_text(content, encoding="utf-8")
                result = subprocess.run(
                    [executable, f"--match-probe={endpoint[0]}:{endpoint[1]}"],
                    cwd=client_workspace,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                    text=True,
                    timeout=8,
                    check=False,
                )
                assert result.returncode != 0 and "Match layout mismatch: helion" in result.stdout, (kind, result)
                assert "MATCH_RULES " not in result.stdout, (kind, result.stdout)
                print(f"MATCH_LAYOUT_REJECT map=helion revision={kind}", flush=True)


def main():
    executable = Path(sys.argv[1]).resolve()
    workspace = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else Path(__file__).resolve().parents[1]
    check_invalid_cli(executable)
    check_layout_mismatch(executable, workspace)
    with contextlib.ExitStack() as cleanup:
        deadline = time.monotonic() + 50
        rounds = [
            f"--round={map_name},{mode},{team_size},{score_limit},{seconds}"
            for map_name, mode, team_size, score_limit, seconds, _ in ROUNDS
        ]
        server, output, transcript, endpoint = start_host(
            executable, workspace, cleanup, rounds, deadline
        )

        for map_name, mode, team_size, _, seconds, impair in ROUNDS:
            rules = f"{map_name} {mode} {team_size}"
            players = 2 * team_size
            line = wait_for_line(output, transcript, "MATCH_ROUND ", deadline)
            assert line == f"MATCH_ROUND {rules}", transcript
            result = play_round(executable, workspace, endpoint, players, rules, deadline, impair=impair)
            assert result == wait_for_line(output, transcript, "MATCH_RESULT ", deadline), transcript
            tick, remaining = match_result(result, players)
            match_stats(wait_for_line(output, transcript, "MATCH_STATS ", deadline), tick, players)
            if impair:
                fields = result.split()
                assert remaining > 0 and int(fields[3]) == 2 and int(fields[6]) > 0, result
            else:
                assert tick == seconds * 60 and remaining == 0, result
            transcript.clear()

        assert server.poll() is None, "Hosted server exited after its configured rounds"


if __name__ == "__main__":
    main()
