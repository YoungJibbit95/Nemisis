"""Verify Aurelia's local advertisement, layout handshake and full headless rounds."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from match_consensus import play, validate
from aurelia_crossing import check_crossing


ROOT = Path(__file__).resolve().parents[1]


def await_lobby(directory, child):
    deadline = time.monotonic() + 40
    while time.monotonic() < deadline and child.poll() is None:
        for path in directory.glob("*.live"):
            try:
                row = path.read_text().split()
            except OSError:
                continue
            if len(row) == 13 and row[:2] == ["NEM2", path.stem] and row[10] == "waiting":
                assert 0 < int(row[-1]) < 2**64
                return path, row
        time.sleep(0.06)
    raise RuntimeError("The Aurelia host did not publish a waiting lobby.")


def play_round(server, env, directory, mode, team, bots):
    args = [server, "--match-server=0", "--bind=127.0.0.1",
            f"--round=aurelia,{mode},{team},100,2", f"--match-bots={bots}"]
    with subprocess.Popen(args, cwd=ROOT, env=env) as host:
        try:
            path, row = await_lobby(directory, host)
            assert row[3:10] == ["aurelia", mode, str(team), "100", "2", str(bots), "0"], row
            probe = subprocess.run([server, f"--match-probe={row[2]}"], cwd=ROOT, env=env,
                                   capture_output=True, text=True, timeout=60, check=True)
            print(probe.stdout)
            assert f"MATCH_RULES aurelia {mode} {team}" in probe.stdout
            assert "MATCH_RECONCILE" in probe.stdout and "MATCH_RESULT 120 " in probe.stdout
            path.with_suffix(".stop").touch()
            assert host.wait(timeout=10) == 0
            assert not path.exists()
        finally:
            if host.poll() is None:
                host.kill()


def main():
    server = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as home:
        env = dict(os.environ, LOCALAPPDATA=home, HOME=home)
        directory = Path(home) / "Nemisis/LocalServers"
        for mode, team, bots in (("duel", 1, 1), ("tdm", 2, 3), ("tdm", 6, 11)):
            play_round(server, env, directory, mode, team, bots)
        # Exercise every seat over the network as well as local bot fill.
        for mode, team in (("duel", 1), ("tdm", 2)):
            rules = ("aurelia", mode, team, 100, 10)
            validate(play(server, server, rules, cwd=ROOT, timeout=60, env=env, cold_start=team == 1), rules)
        check_crossing(server, env)


if __name__ == "__main__":
    main()
