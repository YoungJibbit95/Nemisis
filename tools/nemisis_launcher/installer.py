"""Offline file operations for installer.cjs. No network access or game launch."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import sys
import tempfile
import uuid
import zipfile
from contextlib import contextmanager


CHUNK = 1024 * 1024
OWNER = b"Nemisis Windows launcher v1\n"
BINARIES = ("nemisis_game.exe", "nemisis_match_server.exe")
USER_CONFIG = Path("configs/user/nemisis_user.json")
DEVICE = re.compile(r"(?:CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|(?:COM|LPT)[0-9¹²³])", re.I)


def progress(phase, received, total):
    print(json.dumps(dict(phase=phase, received=received, total=total)), flush=True)


def check_name(name):
    # Validate the original spelling, before zipfile or Windows can normalize it.
    if (not name or name.endswith((" ", ".")) or len(name) > 255
            or re.search(r'[\x00-\x1f<>:"/\\|?*]', name)
            or DEVICE.fullmatch(name.split(".")[0].rstrip(" "))):
        raise ValueError("Unsafe Windows file name.")


def exists(path, directory=False):
    try:
        info = path.lstat()
    except FileNotFoundError:
        return False
    valid = stat.S_ISDIR(info.st_mode) if directory else stat.S_ISREG(info.st_mode)
    if not valid or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        raise ValueError(f"Unexpected link or file type at {path}.")
    return True


def library(root, create):
    base = Path(root)
    if not base.is_absolute() or base.drive.startswith("\\\\"):
        raise ValueError("Select an absolute folder on a local drive.")
    for name in base.parts[1:]:
        check_name(name)
    folder = Path(base.anchor)
    for name in base.parts[1:] + ("Nemisis",):
        folder /= name
        if not exists(folder, directory=True):
            if not create:
                return None
            folder.mkdir()
            if folder == base / "Nemisis":
                with (folder / ".nemisis-owner").open("xb") as marker:
                    marker.write(OWNER)
    marker = folder / ".nemisis-owner"
    owned = False
    if exists(marker) and marker.stat().st_size == len(OWNER):
        # A buffered read can overlap the writer's locked byte at EOF on Windows.
        with marker.open("rb", buffering=0) as source:
            owned = source.read(len(OWNER)) == OWNER
    if not owned:
        raise ValueError("The Nemisis subfolder belongs to another installation. Choose another location.")
    return folder


@contextmanager
def writer(folder):
    # OS locks disappear on crash. Lock one byte beyond the marker so offline
    # reads can continue to use the previous activation during a long install.
    with (folder / ".nemisis-owner").open("r+b") as lock:
        try:
            if os.name == "nt":
                import msvcrt
                lock.seek(len(OWNER))
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise ValueError("Another Nemisis installation is in progress.") from error
        yield


def checksum(path, report=False):
    digest = hashlib.sha256()
    total = path.stat().st_size
    received = 0
    with path.open("rb") as source:
        while chunk := source.read(CHUNK):
            digest.update(chunk)
            received += len(chunk)
            if report and (received == total or received % (8 * CHUNK) == 0):
                progress("verify", received, total)
    return "sha256:" + digest.hexdigest()


def download(archive, release):
    total = release["size"]
    if not 0 < total <= 2**31 or shutil.disk_usage(archive.parent).free < total:
        raise ValueError("Invalid package size or not enough free space.")
    received = 0
    progress("download", 0, total)
    with archive.open("xb") as output:
        while chunk := sys.stdin.buffer.read(CHUNK):
            received += len(chunk)
            if received > total:
                raise ValueError("Download exceeds the GitHub package size.")
            output.write(chunk)
            if received == total or received % (4 * CHUNK) == 0:
                progress("download", received, total)
    if received != total:
        raise ValueError("Incomplete download. The GitHub package size does not match.")
    if checksum(archive, report=True) != release["digest"]:
        raise ValueError("SHA-256 mismatch. The download has been discarded.")


def entries(bundle):
    if len(bundle.filelist) > 100_000:
        raise ValueError("Too many files in the release.")
    names = set()
    for item in bundle.infolist():
        name = item.orig_filename
        if item.is_dir():
            name = name.removesuffix("/")
        components = name.split("/")
        for component in components:
            check_name(component)
        mode = stat.S_IFMT(item.external_attr >> 16)
        expected = stat.S_IFDIR if item.is_dir() else stat.S_IFREG
        if (mode not in (0, expected) or item.external_attr & stat.FILE_ATTRIBUTE_REPARSE_POINT
                or item.flag_bits & 1 or item.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED)):
            raise ValueError("Unexpected ZIP entry type or compression.")
        key = name.casefold()
        if (key in names or key.startswith("configs/user/")
                or (key == "configs/user" and not item.is_dir())):
            raise ValueError("Duplicate or reserved ZIP path.")
        names.add(key)
        yield item, Path(*components)


def extract(archive, staging):
    with zipfile.ZipFile(archive) as bundle:
        files = list(entries(bundle))
        total = sum(item.file_size for item, _ in files)
        if not 0 < total <= min(12 * 1024**3, shutil.disk_usage(staging).free):
            raise ValueError("Invalid unpacked size or not enough free space.")
        received = last = 0
        for item, relative in files:
            target = staging / relative
            if item.is_dir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with bundle.open(item) as source, target.open("xb") as output:
                while chunk := source.read(CHUNK):
                    output.write(chunk)
                    received += len(chunk)
                    if received == total or received - last >= 8 * CHUNK:
                        progress("extract", received, total)
                        last = received
                if output.tell() != item.file_size:
                    raise ValueError("Incomplete ZIP entry.")
    for directory in ("assets", "configs"):
        if not any(path.is_file() and path.stat().st_size for path in (staging / directory).rglob("*")):
            raise ValueError(f"Missing {directory} in the release.")


def runtime_hashes(folder):
    dlls = [entry.name for entry in folder.iterdir() if entry.suffix.lower() == ".dll"]
    if not dlls:
        raise ValueError("Missing runtime DLLs.")
    hashes = {}
    for name in (*BINARIES, *dlls):
        path = folder / name
        if not exists(path) or not path.stat().st_size:
            raise ValueError(f"Missing runtime file {name}.")
        hashes[name] = checksum(path)
    return hashes


def preserve_preferences(previous, staging):
    if not previous or not exists(previous / USER_CONFIG.parent, directory=True):
        return
    source = previous / USER_CONFIG
    if exists(source):
        if source.stat().st_size > 4 * CHUNK:
            raise ValueError("Unexpected size of the user settings file.")
        target = staging / USER_CONFIG
        target.parent.mkdir(exist_ok=True)
        with source.open("rb") as old, target.open("xb") as new:
            shutil.copyfileobj(old, new)


def runtime(folder, record):
    return folder / ("build-" + record["id"])


def valid(folder, record):
    if not isinstance(record, dict):
        return False
    if (not all(isinstance(record.get(key), str) for key in ("id", "version", "digest"))
            or not re.fullmatch(r"[a-f0-9]{32}", record["id"])
            or not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9.+_-]{0,127}", record["version"])
            or not re.fullmatch(r"sha256:[a-f0-9]{64}", record["digest"])
            or not isinstance(record.get("published"), int)):
        return False
    directory = runtime(folder, record)
    try:
        return (all(exists(path, directory=True) for path in (directory, directory / "assets", directory / "configs"))
                and runtime_hashes(directory) == record.get("hashes"))
    except (ValueError, OSError):
        return False


def read_state(folder):
    state = folder / "active.json"
    if not exists(state):
        return None, None
    if state.stat().st_size > CHUNK:
        raise ValueError("Invalid installation metadata.")
    data = json.loads(state.read_bytes())
    return data["active"], data["previous"]


def activate(folder, active, previous):
    # A single atomic swap changes both pointers. Never edit or remove any
    # activated build, including the version a running game may still use.
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        pending = Path(temp) / "activation"
        with pending.open("x", encoding="utf-8") as output:
            json.dump(dict(active=active, previous=previous), output)
            output.flush()
            os.fsync(output.fileno())
        os.replace(pending, folder / "active.json")


def describe(folder, active, previous, recovered=False):
    if not active:
        return None
    return dict(id=active["id"], version=active["version"], digest=active["digest"],
                published=active["published"], directory=str(runtime(folder, active)),
                recovered=recovered, canRollback=bool(previous))


def run(action, root, options):
    folder = library(root, action == "install")
    if not folder:
        if action == "current":
            return None
        raise ValueError("No previous installation.")
    if action == "current":
        active, previous = read_state(folder)
        if valid(folder, active):
            return describe(folder, active, previous)
        return describe(folder, previous, None, recovered=True) if valid(folder, previous) else None
    with writer(folder):
        active, previous = read_state(folder)
        if not valid(folder, active):
            active = None
        if action == "rollback":
            if not valid(folder, previous):
                raise ValueError("No intact previous version is available.")
            activate(folder, previous, active)
            return describe(folder, previous, active)
        if action != "install":
            raise ValueError("Unknown installer operation.")
        if not active and valid(folder, previous):
            active = previous
        if (active and active["id"]) != options["expected"]:
            raise ValueError("The active version changed. Check for updates again.")
        release = options["release"]
        with tempfile.TemporaryDirectory(dir=folder) as temp:
            archive = Path(temp) / "download.zip"
            download(archive, release)
            staging = Path(temp) / "runtime"
            staging.mkdir()
            extract(archive, staging)
            record = dict(release, id=uuid.uuid4().hex, hashes=runtime_hashes(staging))
            preserve_preferences(runtime(folder, active) if active else None, staging)
            staging.rename(runtime(folder, record))
            activate(folder, record, active)
            progress("activate", release["size"], release["size"])
            return describe(folder, record, active)


if __name__ == "__main__":
    try:
        print(json.dumps(dict(result=run(sys.argv[1], sys.argv[2], json.loads(sys.argv[3])))))
    except (OSError, ValueError, zipfile.BadZipFile, RuntimeError, TypeError, KeyError) as error:
        sys.stderr.buffer.write(str(error).encode("utf-8", "replace"))
        sys.exit(1)
