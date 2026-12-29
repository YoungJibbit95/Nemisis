"""Play Aurelia 2v2 or 6v6 using a private, session-scoped LocalMatch host."""
import os
import subprocess
import sys

from local_match import ROOT, LocalMatch, Rules


def main(check, team):
    service = LocalMatch(os.environ["NEMISIS_MATCH_BIN"])
    server, game = service.binaries("nemisis_match_server", "nemisis_game")
    bots = team * 2 - 1
    rules = Rules("aurelia", "tdm", team, bots, 100 if check else 10 * team, 2 if check else 300)
    row = service.start(rules, 0, server)
    try:
        print(f"Aurelia {team}v{team} / {bots} bots / 127.0.0.1:{row.port}", flush=True)
        if not check:
            return service.play(row, game).wait()
        probe = subprocess.run([server, f"--match-probe={row.port}"], cwd=ROOT, stdout=subprocess.PIPE,
                               text=True, timeout=60, check=True)
        print(probe.stdout)
        return int(not all(key in probe.stdout for key in
                           (f"MATCH_RULES aurelia tdm {team}", "MATCH_RECONCILE", "MATCH_RESULT 120 ")))
    finally:
        service.stop(row)


if __name__ == "__main__":
    if sys.argv[1:] not in ([], ["--check"], ["--squads"], ["--squads", "--check"]):
        sys.exit(2)
    try:
        sys.exit(main("--check" in sys.argv, 6 if "--squads" in sys.argv else 2))
    except (OSError, KeyError, RuntimeError, subprocess.SubprocessError) as error:
        sys.exit(f"Practice session: {error}")
