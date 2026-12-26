"""Start the Nemisis desktop launcher using the existing pinned Electron runtime."""
import os
import subprocess
import sys
from pathlib import Path
from launch_local_match import install


def main():
    runtime = install()
    env = os.environ.copy()
    for key in ("ELECTRON_RUN_AS_NODE", "ELECTRON_NO_SANDBOX", "NODE_OPTIONS"):
        env.pop(key, None)
    env["NEMISIS_PYTHON"] = sys.executable
    if "--manager" in sys.argv[1:]:
        env["NEMISIS_MANAGER"] = "1"
    app = Path(__file__).resolve().parent / "nemisis_launcher"
    return subprocess.call([runtime, app], cwd=app.parent.parent, env=env)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, subprocess.SubprocessError) as exc:
        sys.exit(f"Nemisis Launcher konnte nicht gestartet werden: {exc}")
