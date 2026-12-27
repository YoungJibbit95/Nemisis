"""Play Aurelia 2v2 using a private, session-scoped LocalMatch host."""
import os
import subprocess
import sys

from local_match import ROOT, LocalMatch, Rules


def main(check):
    service = LocalMatch(os.environ["NEMISIS_MATCH_BIN"])
    server, game = service.binaries("nemisis_match_server", "nemisis_game")
    rules = Rules("aurelia", "tdm", 2, 3, 100 if check else 20, 2 if check else 300)
    row = service.start(rules, 0, server)
    try:
        print(f"Aurelia 2v2 / 3 bots / 127.0.0.1:{row.port}", flush=True)
        if not check:
            return service.play(row, game).wait()
        probe = subprocess.run([server, f"--match-probe={row.port}"], cwd=ROOT, stdout=subprocess.PIPE,
                               text=True, timeout=60, check=True)
        print(probe.stdout)
        return int(not all(key in probe.stdout for key in
                           ("MATCH_RULES aurelia tdm 2", "MATCH_RECONCILE", "MATCH_RESULT 120 ")))
    finally:
        service.stop(row)


if __name__ == "__main__":
    if sys.argv[1:] not in ([], ["--check"]):
        sys.exit(2)
    try:
        sys.exit(main(len(sys.argv) > 1))
    except (OSError, KeyError, RuntimeError, subprocess.SubprocessError) as error:
        sys.exit(f"Practice session: {error}")
