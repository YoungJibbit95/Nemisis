"""Use the authoritative loopback host, two profile clients and the real maps."""
import argparse
import contextlib
import os
from pathlib import Path
import re
import subprocess
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]


def verify(server, client, rules, reject_only=False, old_client=None, debug=False):
    # The Debug host and each peer import and validate the map independently.
    # This is a process watchdog, not the in-game connection timeout.
    admission_seconds = 40 if debug else 6
    with contextlib.ExitStack() as stack:
        home = stack.enter_context(tempfile.TemporaryDirectory())
        env = dict(os.environ, HOME=home, LOCALAPPDATA=home, NEMISIS_MATCH_FEEDBACK="1")

        def launch(exe, *args):
            p = stack.enter_context(subprocess.Popen([exe, *args], cwd=ROOT, env=env, text=True,
                                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT))
            stack.callback(lambda: p.kill() if p.poll() is None else None)
            print("PID", p.pid, *args, flush=True)
            return p

        host = launch(server, "--bind=127.0.0.1", "--match-test-server=0", "--round=" + rules)
        listen = host.stdout.readline().strip()
        assert listen.startswith("MATCH_LISTEN "), listen
        endpoint = "127.0.0.1:" + listen.split()[1]
        profile = "--match-profile-bot=" + endpoint

        def reject(exe, argument, expected):
            start = time.monotonic()
            invalid = launch(exe, argument)
            text = invalid.communicate(timeout=admission_seconds)[0]
            print(text, flush=True)
            assert invalid.returncode and expected in text and "MATCH_SLOT " not in text
            assert " left" in text and " playing" not in text
            assert host.poll() is None and time.monotonic() - start < admission_seconds

        if reject_only and rules.startswith("aurelia,duel,"):
            # A ready lobby can disappear between two polls. Rebind the same
            # endpoint with the same map but a different mode and team size.
            pending = launch(client, profile)
            assert next((line.strip() for line in pending.stdout if line.startswith("MATCH_SLOT ")), "") == "MATCH_SLOT 0"
            host.kill()
            host.wait(timeout=4)
            replacement = launch(server, "--bind=127.0.0.1", "--match-test-server=" + listen.split()[1],
                                 "--round=aurelia,tdm,2,7,10")
            assert replacement.stdout.readline().startswith("MATCH_LISTEN ")
            log = pending.communicate(timeout=14)[0]
            print(log, flush=True)
            # A single-round client keeps its lobby token. A restarted
            # server on the same port cannot claim the old seat.
            assert pending.returncode and " lost" in log and "Match server timed out" in log
            assert " playing" not in log and "MATCH_SLOT " not in log and replacement.poll() is None
            return
        if reject_only:
            name, mode, size, *_ = rules.split(",")
            reject(client, profile, f"Unsupported match profile: {name} {mode} {size}v{size}")
            return
        if old_client:
            reject(old_client, profile, "Unsupported Helion profile round")
        if rules.startswith("aurelia,"):
            reject(client, "--match-combat-bot=" + endpoint, "Unsupported combat profile: aurelia duel 1v1")
        clients = [launch(client, profile) for _ in range(2)]
        results = []
        slots = set()
        for p in clients:
            log = p.communicate(timeout=60 if debug else 25)[0]
            print(log, flush=True)
            assert p.returncode == 0
            slot = int(re.search(r"MATCH_SLOT (\d+)", log)[1])
            slots.add(slot)
            line = next(s for s in log.splitlines() if s.startswith("MATCH_PROFILE_ROUTE "))
            info = dict(field.split("=") for field in line.split()[1:])
            assert int(info["slot"]) == slot and float(info["distance_m"]) > 15
            assert int(info["moving_visible"]) * 3 >= 2 * int(info["samples"]) > 240
            assert int(info["before_window_tick"]) < 120 <= int(info["first_tick"])
            assert int(info["last_tick"]) < 480 <= int(info["after_window_tick"])
            assert int(re.search(r"MATCH_PROFILE_FINISH tick=600 interrupted=0 ack=(\d+)", log)[1]) > 500
            if rules.startswith("aurelia,"):
                results.append(next(s for s in log.splitlines() if s.startswith("MATCH_RESULT ")))
        output = host.communicate(timeout=4)[0]
        print(output, flush=True)
        assert slots == {0, 1} and host.returncode == 0
        final = next(s for s in output.splitlines() if s.startswith("MATCH_RESULT "))
        assert final.startswith("MATCH_RESULT 600 0 ") and all(result == final for result in results)
        print("PASS", rules, "both spawn slots, visibility, motion and finish", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", default="")
    parser.add_argument("client", type=Path, help="nemisis_match_server with the new profile route")
    parser.add_argument("--host", type=Path, help="optional separate authoritative server binary")
    parser.add_argument("--previous", type=Path, help="optional client for reproducing the old failure")
    args = parser.parse_args()
    binaries = (args.host or args.client).resolve(), args.client.resolve()
    verify(*binaries, "aurelia,duel,1,7,10", old_client=args.previous and args.previous.resolve(), debug=args.config.lower() == "debug")
    verify(*binaries, "aurelia,duel,1,7,10", reject_only=True, debug=args.config.lower() == "debug")
    verify(*binaries, "aurelia,tdm,2,7,10", reject_only=True, debug=args.config.lower() == "debug")
    verify(*binaries, "nysa,duel,1,7,10", reject_only=True, debug=args.config.lower() == "debug")
    verify(*binaries, "helion,duel,1,7,10", debug=args.config.lower() == "debug")
