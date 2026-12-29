"""Launch Local Match in a standalone, locally cached Electron runtime."""
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
DESKTOP = HERE / "local_match_desktop"
VERSION = "45.8.2"
# From the pinned electron npm package checksums.json. Verify before extracting.
SUMS = {
    "win32-x64": "995589212d0daceb6e37e828dcc565765c343aba9bf2b7acbc4f912c8b1be3b3",
    "win32-arm64": "5d12016a128e277d8f765daccd6102ceae349f526b6f77879fb7b75fe8a55e94",
    "darwin-arm64": "4b70082b29acbb746d1a0d4f20290ca7f988f2c07a29a2082b2b3b88bac79b1e",
    "darwin-x64": "5f24b6b10fdc4c40ca1ff4927cc4f7f29a3743f63230a4970d10c282f5b8ab2f",
}


def runtime():
    cpu = platform.machine().lower()
    arch = {"amd64": "x64", "x86_64": "x64", "arm64": "arm64", "aarch64": "arm64"}.get(cpu)
    target = f"{sys.platform}-{arch}"
    if target not in SUMS:
        raise RuntimeError("Local Match needs Windows or macOS on Intel/AMD 64-bit or ARM64.")
    cache = Path(os.environ["LOCALAPPDATA"]) if os.name == "nt" else Path.home() / "Library/Caches"
    directory = cache / "Nemisis/LocalMatch" / f"electron-{VERSION}-{target}"
    binary = "electron.exe" if os.name == "nt" else "Electron.app/Contents/MacOS/Electron"
    return target, directory, binary


def extract(archive, directory, target, binary):
    digest = hashlib.sha256()
    with archive.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != SUMS[target]:
        raise RuntimeError("Electron checksum mismatch. The download has been discarded.")
    staging = archive.parent / "staging"
    if sys.platform == "darwin":
        subprocess.run(["/usr/bin/ditto", "-x", "-k", archive, staging], check=True)
    else:
        with zipfile.ZipFile(archive) as bundle:
            bundle.extractall(staging)
    if not (staging / binary).is_file():
        raise RuntimeError("Electron archive is missing the app.")
    try:
        staging.rename(directory)
    except OSError:
        if not (directory / binary).is_file():
            raise


def install():
    target, directory, binary = runtime()
    if not (directory / binary).is_file():
        directory.parent.mkdir(parents=True, exist_ok=True)
        url = f"https://github.com/electron/electron/releases/download/v{VERSION}/electron-v{VERSION}-{target}.zip"
        curl = Path(os.environ["SystemRoot"]) / "System32/curl.exe" if os.name == "nt" else "/usr/bin/curl"
        with tempfile.TemporaryDirectory(dir=directory.parent) as tmp:
            archive = Path(tmp) / "runtime.zip"
            if sys.stdout:
                print(f"Preparing Local Match - Electron {VERSION} (one-time download)...", flush=True)
            subprocess.run([curl, "--fail", "--location", "--proto", "=https", "--retry", "2",
                            "--max-time", "300", "--output", archive, url], check=True)
            extract(archive, directory, target, binary)
    return directory / binary


def main():
    if sys.version_info < (3, 10):
        raise RuntimeError("Python 3.10 or later is required.")
    if sys.argv[1:] == ["--install"]:
        print(install())
        return 0
    legacy = "--legacy" in sys.argv[1:]
    if legacy:
        sys.argv.remove("--legacy")
    from local_match import Rules, parse_args, run_command
    opts = parse_args()
    if opts.action != "menu":
        return run_command(opts)
    bots = opts.bots if opts.bots is not None else 2 * opts.team - 1
    defaults = Rules(opts.map, opts.mode, opts.team, bots, opts.score, opts.seconds)
    if not legacy:
        # Keep command-line actions on the established backend. The desktop
        # manager retains the original app as an explicit navigation action.
        from launch_nemisis import main as launch_manager
        os.environ["NEMISIS_MANAGER"] = "1"
        os.environ["NEMISIS_MATCH_DEFAULTS"] = json.dumps({**vars(defaults), "port": opts.port or 0})
        os.environ["NEMISIS_BOT_DIFFICULTY"] = opts.bot_difficulty
        if opts.bin:
            os.environ["NEMISIS_MATCH_BIN"] = str(opts.bin.expanduser().resolve())
        return launch_manager()
    executable = install()
    env = os.environ.copy()
    for key in ("ELECTRON_RUN_AS_NODE", "ELECTRON_NO_SANDBOX", "NODE_OPTIONS"):
        env.pop(key, None)
    env["NEMISIS_PYTHON"] = sys.executable
    env["NEMISIS_MATCH_DEFAULTS"] = json.dumps(vars(defaults))
    if opts.bin:
        env["NEMISIS_MATCH_BIN"] = str(opts.bin.expanduser().resolve())
    subprocess.Popen([executable, DESKTOP], cwd=HERE.parent, env=env, stdin=subprocess.DEVNULL,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=os.name != "nt",
                     creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, zipfile.BadZipFile) as exc:
        sys.exit(f"Local Match could not start. {exc}")
