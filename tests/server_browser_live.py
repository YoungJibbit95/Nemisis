"""Two private loopback hosts, one silent port and the actual menu/client."""
import contextlib
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from local_match import read_listing


def main(server, browser, port="0"):
    with contextlib.ExitStack() as stack:
        home = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        directory = home / "Nemisis/LocalServers"
        env = dict(os.environ, HOME=str(home), LOCALAPPDATA=str(home))

        def launch(*args):
            process = stack.enter_context(subprocess.Popen(
                args, env=env, cwd=ROOT, stdout=subprocess.PIPE, text=True))
            stack.callback(lambda: process.kill() if process.poll() is None else None)
            return process

        def host(bind_port, rules, bots):
            proc = launch(server, "--bind=127.0.0.1", "--match-server=" + bind_port,
                          "--round=" + rules, "--match-bots=" + str(bots))
            line = proc.stdout.readline().split()
            assert line and line[0] == "MATCH_LISTEN", line
            deadline = time.monotonic() + 6
            while time.monotonic() < deadline:
                for path in directory.glob("*.live"):
                    row = read_listing(path)
                    if row and row.port == int(line[1]):
                        return proc, row
                time.sleep(.025)
            raise AssertionError("Missing local listing")

        def stop(proc, row):
            (directory / (row.id + ".stop")).touch()
            assert proc.wait(timeout=4) == 0

        first, duel = host(port, "outer-facility,duel,1,100,8", 1)
        second, tdm = host("0", "dev-range,tdm,2,100,120", 3)
        silent = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        silent.bind(("127.0.0.1", 0))
        targets = [f"127.0.0.1:{p}" for p in (duel.port, tdm.port, silent.getsockname()[1])]
        print("LOOPBACK", *targets, flush=True)
        runner = launch(browser, *targets)
        for line in runner.stdout:
            print(line.strip(), flush=True)
            if line.strip() == "STOP SECOND":
                stop(second, tdm)
            if line.strip() == "RESTART SECOND":
                restarted, fresh = host(str(tdm.port), "outer-facility,duel,1,100,30", 1)
                assert fresh.id != tdm.id
        code = runner.wait(timeout=2)
        assert code == 0 and second.returncode == 0, (f"browser exit {code:#x}", second.returncode)
        stop(first, duel)
        stop(restarted, fresh)
        print("PASS server browser")


if __name__ == "__main__":
    main(*sys.argv[1:])
