"""Verify the Helion 6v6 profile using a dedicated server and twelve real loopback clients."""
import argparse
import contextlib
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from profile_match import bot_name, inspect_roster, launch, launch_bots, wait_for_exit, wait_for_line, write_json


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("server", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--runtime-root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    executable = args.server.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    host_log = output / "server.log"
    commands = {"server": [str(executable), "--match-test-server=0", "--bind=127.0.0.1", "--round=helion,tdm,6,100,10"]}
    deadline = time.monotonic() + 120
    with contextlib.ExitStack() as cleanup:
        host = launch(commands["server"], host_log, args.runtime_root, cleanup)
        port = int(wait_for_line(host_log, "MATCH_LISTEN ", host, deadline).split()[1])
        bots = launch_bots(executable, f"127.0.0.1:{port}", 12, args.runtime_root, output, commands, cleanup, deadline)
        wait_for_exit({"server": host, **bots}, deadline)
    slots = [(output / f"{bot_name(i)}.log").read_text().splitlines() for i in range(12)]
    host_lines = host_log.read_text().splitlines()
    report = inspect_roster(host_lines, slots, 6)
    stats = report["server_stats"]
    write_json(output / "summary.json", {**report, "commands": commands})
    print(f"12 connected players, 600 server ticks, max datagram {stats['max_datagram']} bytes; {output}")


if __name__ == "__main__":
    main()
