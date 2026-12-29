"""Use the game client twice against a non-default numeric address without exposing a LAN port."""
import contextlib
from pathlib import Path
import queue
import subprocess
import sys
import threading
import time

from hosted_match import play_round, server_lines, stop_process, wait_for_line


def main(server, game):
    root = Path(__file__).resolve().parents[1]
    invalid = subprocess.run([game, "--match-test-server=0", "--aurelia-match-run"], cwd=root,
                             capture_output=True, timeout=5)
    assert invalid.returncode == 2 and b"MATCH_LISTEN" not in invalid.stdout, invalid
    invalid = subprocess.run([game, "--join=127.0.0.1:27015", "--join-round=1", "--aurelia-match-run"],
                             cwd=root, capture_output=True, timeout=5)
    assert invalid.returncode == 2 and b"--join-round" in invalid.stderr, invalid
    deadline = time.monotonic() + 70
    with contextlib.ExitStack() as cleanup:
        host = subprocess.Popen(
            [server, "--bind=127.0.0.2", "--match-test-server=0", "--round=aurelia,duel,1,100,2"],
            cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        cleanup.callback(host.stdout.close)
        cleanup.callback(stop_process, host)
        output = queue.Queue()
        threading.Thread(target=server_lines, args=(host.stdout, output), daemon=True).start()
        trace = []
        listening = wait_for_line(output, trace, "MATCH_LISTEN ", deadline)
        destination = ("127.0.0.2", int(listening.split()[1]))
        client_result = play_round(game, root, destination, 2, "aurelia duel 1", deadline)
        result = wait_for_line(output, trace, "MATCH_RESULT ", deadline)
        assert result == client_result, (result, client_result)
        assert result.split()[1:3] == ["120", "0"], result
        assert host.wait(timeout=10) == 0


if __name__ == "__main__":
    main(*sys.argv[1:])
