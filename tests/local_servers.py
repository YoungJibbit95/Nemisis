"""Headless loopback host, real UDP client, authoritative bot seats and cooperative stop."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def wait_state(directory, phase):
    end = time.monotonic() + 6
    while time.monotonic() < end:
        for path in directory.glob("*.live"):
            try:
                fields = path.read_text().split()
            except OSError:
                continue
            if len(fields) == 12 and fields[10] == phase:
                assert fields[0] == "NEM1" and path.stem == fields[1]
                return fields
        time.sleep(.04)
    raise RuntimeError(f"No {phase} advertisement in {directory}")


def main():
    server = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as home:
        env = dict(os.environ, LOCALAPPDATA=home, HOME=home)
        directory = Path(home) / "Nemisis/LocalServers"
        for invalid in (["--match-bots=2"], ["--match-bots=1", "--bind=0.0.0.0"],
                        ["--match-bots=-1"], ["--match-bots=0", "--match-bots=1"],
                        ["--bot-difficulty="], ["--bot-difficulty=unknown"],
                        ["--bot-difficulty=easy", "--bot-difficulty=hard"],
                        ["--bind=127.0.0.1", "--bind=0.0.0.0"]):
            result = subprocess.run([server, "--match-server=0", *invalid], env=env, timeout=3)
            assert result.returncode == 2, invalid

        with subprocess.Popen([server, "--match-server=0", "--bind=127.0.0.1",
                               "--round=dev-range,tdm,2,100,7", "--match-bots=3",
                               "--bot-difficulty=normal"], env=env) as host:
            try:
                row = wait_state(directory, "waiting")
                assert row[3:10] == ["dev-range", "tdm", "2", "100", "7", "3", "0"]
                with subprocess.Popen([server, "--match-probe=" + row[2]], env=env,
                                      stdout=subprocess.PIPE, text=True) as client:
                    try:
                        playing = wait_state(directory, "playing")
                        assert playing[1:3] == row[1:3] and playing[9] == "1"
                        text, _ = client.communicate(timeout=18)
                        print(text)
                        assert client.returncode == 0 and "MATCH_RECONCILE" in text
                    finally:
                        if client.poll() is None:
                            client.kill()
                result = text.split("MATCH_RESULT ")[-1].split()
                assert int(result[0]) == 420
                # Every bot submitted a normal command for each authoritative
                # tick. Require evidence of combat as well as an occupied seat.
                bots = [result[2 + 8*i:10 + 8*i] for i in range(1, 4)]
                assert all(int(actor[4]) == 420 for actor in bots)
                assert any(int(actor[3]) > 0 for actor in bots)
                assert wait_state(directory, "waiting")[1] == row[1]
                (directory / (row[1] + ".stop")).touch()
                assert host.wait(timeout=4) == 0 and not list(directory.glob("*.live"))
            finally:
                if host.poll() is None:
                    host.kill()


if __name__ == "__main__":
    main()
