"""Vulkan regression for the authoring-only relief document."""

import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    root = Path(__file__).resolve().parents[2]
    game = Path(sys.argv[1]).resolve(strict=True)
    source = root / "configs/maps/aurelia-relief-study.world.json"
    with tempfile.TemporaryDirectory() as directory:
        # A renamed copy opened by another profile must keep the same policy.
        copy = Path(directory) / "renamed.world.json"
        copy.write_bytes(source.read_bytes())
        for options, code, message in (
            ([], 1, "Aurelia Relief is a Studio study without terrain collision"),
            (
                ["--vulkan-smoke"],
                0,
                "Authored Vulkan smoke passed: world=aurelia-relief-study",
            ),
        ):
            result = subprocess.run(
                [str(game), "--map", str(copy), *options],
                check=False,
                cwd=root,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                timeout=65,
            )
            log = result.stdout.decode("utf-8", errors="replace")
            if result.returncode != code or message not in log:
                print(log[-3000:])
                raise RuntimeError(
                    f"Expected exit {code} and {message}, got {result.returncode}"
                )
            print(message)


if __name__ == "__main__":
    main()
