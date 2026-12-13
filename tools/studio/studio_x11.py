"""Verify the isolated Studio display before starting a native test exactly once."""
import os
from pathlib import Path
import re
import subprocess
import sys


def suite_command(command, error_log, seconds):
    # xdotool and the editor can be the last client to disconnect between probes.
    # Keep one server generation for the suite, never across different suites.
    return ["timeout", "--kill-after=5s", str(seconds), "xvfb-run", "-a", "-e", error_log,
            "-s", "-screen 0 1280x800x24 -noreset", sys.executable, Path(__file__).resolve(), *command]


def check_display():
    display = os.environ.get("DISPLAY", "")
    match = re.fullmatch(r":([0-9]+)", display)
    if not match or not Path(os.environ.get("XAUTHORITY", "")).is_file():
        raise RuntimeError("Missing local Xvfb display or authority file")
    pid = int(Path(f"/tmp/.X{match[1]}-lock").read_text().strip())
    print(f"Studio X11 DISPLAY={display} XAUTHORITY=file Xvfb_pid={pid}",
          *(f"{key}={os.environ[key]}" for key in
            ("SDL_VIDEODRIVER", "VK_ICD_FILENAMES", "VK_INSTANCE_LAYERS")), flush=True)

    # Two independent X clients exercise the zero-client interval before SDL starts.
    # A reset destroys the first client's root property. No sleep or editor retries.
    prop = "_NOVACORE_STUDIO_PROBE"
    marker = str(os.getpid())
    subprocess.run(["xprop", "-root", "-f", prop, "8s", "-set", prop, marker],
                   check=True, timeout=5)
    value = subprocess.check_output(["xprop", "-root", "-notype", prop], text=True, timeout=5)
    if value.strip() != f'{prop} = "{marker}"':
        raise RuntimeError(f"Display reset between X11 clients: {value.strip()}")
    geometry = subprocess.check_output(["xdotool", "getdisplaygeometry"], text=True, timeout=5)
    if geometry.split() != ["1280", "800"]:
        raise RuntimeError(f"Wrong Xvfb geometry: {geometry.strip()}")
    print("Studio X11 ready 1280x800, root property retained", flush=True)


if __name__ == "__main__":
    check_display()
    os.execv(sys.argv[1], sys.argv[1:])
