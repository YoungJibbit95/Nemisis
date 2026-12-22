"""Two independent client processes play a scored local match on an ephemeral port."""
import contextlib
import math
import re
import subprocess
import sys


DUEL_SECONDS = 20


def check_lives(server, clients, result):
    """Allow snapshot latency but require the same authoritative life on both clients."""
    events = [line for line in server.splitlines() if line.startswith("MATCH_LIFE ")]
    changes = [re.fullmatch(r"MATCH_LIFE actor=1 tick=(\d+) dead=([01])", line) for line in events]
    assert all(changes) and [m[2] for m in changes] == ["1", "0", "1"], events
    death, spawn, finish = (int(m[1]) for m in changes)
    tick, remaining = map(int, result.split()[1:3])
    assert 0 < death < spawn < finish == tick and spawn - death == 90, events
    assert remaining > 0 and tick + remaining == DUEL_SECONDS * 60, result
    for report in clients:
        samples = [line for line in report.splitlines() if line.startswith("MATCH_OBSERVED_LIFE ")]
        assert len(samples) == 3, report
        for line, (start, end, life, score, dead) in zip(samples, (
            (death, spawn, 0, 1, 1),
            (spawn, finish, spawn, 1, 0),
            (finish, finish + 1, spawn, 2, 1),
        )):
            sample = dict(item.split("=") for item in line.split()[1:])
            seen = int(sample["tick"])
            assert start <= seen < end and int(sample["spawn_tick"]) == life, (events, line)
            assert int(sample["actor"]) == 1 and int(sample["dead"]) == dead, line
            assert int(sample["score"]) == score and seen + int(sample["remaining"]) == DUEL_SECONDS * 60, line
            hp = float(sample["hp"])
            assert hp == 0 if dead else hp > 0, line


def main():
    executable = sys.argv[1]
    with contextlib.ExitStack() as cleanup:
        def start(program, *flags):
            # POSIX communicate(timeout=...) drains the descriptor directly.
            # A text/buffered readline can already hold MATCH_ROUND when the
            # host writes it immediately after MATCH_LISTEN.
            proc = subprocess.Popen([program, *flags], bufsize=0, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT)
            def finish():
                if proc.poll() is None:
                    proc.kill()
                proc.wait(timeout=5)
                proc.stdout.close()
            cleanup.callback(finish)
            return proc

        host = sys.argv[2] if len(sys.argv) > 2 else executable
        server = start(host, "--match-test-server=0", f"--round=outer-facility,duel,1,2,{DUEL_SECONDS}")
        port_line = server.stdout.readline().decode("utf-8").strip()
        assert port_line.startswith("MATCH_LISTEN "), port_line
        port = int(port_line.split()[1])
        clients = [start(executable, f"--match-probe={port}") for _ in range(2)]
        reports = [process.communicate(timeout=30)[0].decode("utf-8") for process in [*clients, server]]
        for report in reports:
            print(report, end="")
        assert all(process.returncode == 0 for process in [*clients, server])
        result_lines = [[line for line in report.splitlines() if line.startswith("MATCH_RESULT ")]
                        for report in reports]
        assert all(len(lines) == 1 for lines in result_lines), result_lines
        results = [lines[0] for lines in result_lines]
        assert results[0] == results[1] == results[2], results
        assert "MATCH_ROUND outer-facility duel 1" in reports[2].splitlines(), reports[2]
        check_lives(reports[2], reports[:2], results[0])
        # Winner, victim, ammo spent, processed command and arena position are
        # replicated separately. A pair of silent clients must fail this fixture.
        fields = list(map(float, results[0].split()[1:19]))
        weapon, rifle_ammo, other_weapon, other_sidearm = results[0].split()[19:]
        assert weapon == "sidearm_01" and 0 < int(rifle_ammo) < 30
        assert other_weapon == "ar_01" and int(other_sidearm) == 15
        assert fields[2] == 2 and fields[10] == 0 and fields[11] == 0, fields
        assert 0 < fields[4] < 15 and fields[5] >= 8 and fields[13] == 0, fields

        observed_slots = set()
        for report in reports[:2]:
            assert "MATCH_RULES outer-facility duel 1" in report.splitlines(), report
            predicted = re.search(r"MATCH_PREDICT slot=(\d) input=1 z=([-\d.]+)", report)
            assert predicted, report
            slot, z = predicted.groups()
            observed_slots.add(slot)
            first_server = re.search(rf"MATCH_AUTH slot={slot} ack=1 z=([-\d.]+) server=\d+", reports[2])
            reconciled = re.search(rf"MATCH_RECONCILE slot={slot} ack=(\d+) z=([-\d.]+) server=(\d+)", report)
            assert first_server and reconciled and int(reconciled[1]) >= 1, report
            assert math.isclose(float(z), float(first_server[1]), abs_tol=0.0002)
            # Reordering or a late poll can supersede the initial ACK snapshot.
            if reconciled[1] == "1":
                same_tick = re.search(
                    rf"MATCH_AUTH slot={slot} ack=1 z=([-\d.]+) server={reconciled[3]}\b", reports[2]
                )
                if same_tick:
                    assert same_tick[1] == reconciled[2]
            assert "MATCH_RESPAWN slot=1" in report.splitlines(), report
        assert observed_slots == {"0", "1"}


if __name__ == "__main__":
    main()
