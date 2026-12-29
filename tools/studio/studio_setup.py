"""Manage one checkout-bound NovaCore Studio installation for the current Windows user."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import stat
import subprocess
import sys
import uuid
from contextlib import contextmanager

APP = "NovaCore Studio"
ENGINE = "Novacore-Engine/"
EDITOR = ENGINE + "novacore_world_editor.exe"
GAME = "nemisis_game.exe"
CATALOG = "configs/assets/nemisis_assets.json"
AURELIA = "configs/maps/aurelia-reference.world.json"
STUDY = "configs/maps/aurelia-study.world.json"
NYSA = "configs/maps/nysa-sample-bay.world.json"
SHADERS = ENGINE + "generated/novacore/shaders/"
FONTS = ENGINE + "studio-fonts/"
DLLS = ("libatomic-1.dll", "libgcc_s_seh-1.dll", "libgomp-1.dll", "libssp-0.dll",
        "libstdc++-6.dll", "libwinpthread-1.dll")
FONT_FILES = ("Manrope.ttf", "Sora.ttf", "Manrope-OFL.txt", "Sora-OFL.txt", "manifest.jsonl")
# Explicit allowlist for the CLion preset. Do not copy other tools, plugins or user data.
SHADER_NAMES = """
atmospheric_particle.frag atmospheric_particle.vert bloom.frag contact_shadow.frag contact_shadow.vert
debug_triangle.frag debug_triangle.vert fxaa.frag gtao.frag hdr_resolve.frag mesh_cull.comp
shadow_box.vert shadow_mesh.vert shadow_mesh_instanced.vert skin_mesh.comp sky.frag sky.vert
ui_flat.frag ui_geometry.frag ui_geometry.vert ui_line.vert ui_rect.vert world_box.frag world_box.vert
world_box_cull.comp world_box_instanced.vert world_box_shadowed.frag world_box_shadowed.vert
world_box_shadowed_instanced.vert world_history.comp world_line.frag world_line.vert
world_mesh.frag world_mesh.vert world_mesh_instanced.vert world_mesh_shadowed.frag world_mesh_shadowed.vert
world_mesh_shadowed_instanced.vert world_mesh_textured.frag world_mesh_textured.vert
world_mesh_textured_environment.frag world_mesh_textured_instanced.vert world_mesh_textured_shadowed.frag
world_mesh_textured_shadowed.vert world_mesh_textured_shadowed_environment.frag
world_mesh_textured_shadowed_instanced.vert
""".split()
LEGACY_FILES = (EDITOR, GAME, "ozz-animation-MIT.txt", *DLLS, *(ENGINE + name for name in DLLS),
         *(FONTS + name for name in FONT_FILES), *(SHADERS + name + ".spv" for name in SHADER_NAMES))
HISTORY_FILES = (*LEGACY_FILES, *(SHADERS + name + ".comp.spv" for name in
          ("world_history_debug", "world_history_mist", "world_history_mist_debug")))
HDR_FILES = (*HISTORY_FILES, SHADERS + "hdr_reduce.frag.spv", SHADERS + "hdr_exposure.frag.spv",
         SHADERS + "hdr_composite.frag.spv", SHADERS + "planar_capture.frag.spv")
DENSE_FILES = (*HDR_FILES, SHADERS + "mesh_cull_dense.comp.spv")
POSE_FILES = (*DENSE_FILES, *(SHADERS + name + ".spv" for name in
         ("pose_history.vert", "pose_history.frag", "world_history_pose.comp",
          "world_history_pose_debug.comp", "world_history_pose_mist.comp", "world_history_pose_mist_debug.comp")))
FILES = (*POSE_FILES, *(SHADERS + name + ".spv" for name in
         ("world_history_contact.comp", "world_history_contact_mist.comp",
          "world_history_pose_contact.comp", "world_history_pose_contact_mist.comp")))
WORKSPACES = {APP: ("world", NYSA), "Aurelia": ("world", AURELIA),
              "Assets": ("content", AURELIA), "Animation": ("animation", AURELIA)}
LINKS = tuple(name + ".lnk" for name in (*WORKSPACES, "Play Aurelia"))
RECEIPT = "studio-install.json"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check(path):
    """Check all existing components, including dangling links, before following any."""
    require(path.is_absolute() and len(path.drive) == 2 and path.drive[1] == ":",
            f"Expected an absolute local path: {path}")
    for part in (*reversed(path.parents), path):
        require(part.name not in (".", "..") and not part.name.endswith((".", " "))
                and ":" not in part.name and "%" not in part.name, f"Unsafe path: {part}")
        try:
            info = part.lstat()
        except FileNotFoundError:
            continue
        require(not info.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT, f"Redirected: {part}")
        require(stat.S_ISDIR(info.st_mode) or (stat.S_ISREG(info.st_mode) and info.st_nlink == 1),
                f"Shared or special file: {part}")
    return path


def digest(path):
    check(path)
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    require(path.stat().st_size, f"Empty file: {path}")
    return h.hexdigest()


def inventory(folder, names):
    return {name: digest(folder / name) for name in names}


def require_idle(slot):
    # No process enumeration or termination. An in-use image denies write access.
    for name in (EDITOR, GAME):
        path = check(slot / name)
        try:
            with path.open("r+b"):
                pass
        except PermissionError as error:
            raise ValueError(f"Close Studio and Play Aurelia, then retry: {path}") from error


def exact_tree(folder, files):
    expected = {Path(name) for name in files}
    expected.update(p for name in files for p in Path(name).parents if p != Path("."))
    pending = [check(folder)]
    while pending:
        for item in pending.pop().iterdir():
            check(item)
            relative = item.relative_to(folder)
            require(relative in expected, f"Unmanaged entry: {item}")
            expected.remove(relative)
            if item.is_dir():
                pending.append(item)
    require(not expected, f"Incomplete installation at {folder}: {expected}")


def known_folder(csidl):
    buf = ctypes.create_unicode_buffer(260)
    result = ctypes.windll.shell32.SHGetFolderPathW(None, csidl, None, 0, buf)
    require(result == 0 and buf.value, "Windows user folder unavailable")
    return check(Path(buf.value))


def shortcuts(menu, project, current, data, create=False):
    """Pass all dynamic values as data. Links directly target the native apps."""
    jobs = []
    for name in LINKS:
        label = Path(name).stem
        args = ["--map", AURELIA]
        target = current / GAME
        if label in WORKSPACES:
            workspace, scene = WORKSPACES[label]
            target = current / EDITOR
            layout = check(data / (label + ".ini"))
            args = ["--studio-ui", "--workspace", workspace, "--project-root", ".", "--map", scene,
                    "--asset-manifest", CATALOG, "--game", str(current / GAME), "--studio-layout", str(layout)]
        path = check(menu / name)
        require(not create or not path.exists(), f"Shortcut exists: {path}")
        legacy = [STUDY if value == AURELIA else value for value in args]
        # WScript expands an 8.3 parent only if the target already exists.
        jobs.append(dict(path=str(path), target=str(target), expanded=str(check(target).resolve()),
                         args=subprocess.list2cmdline(args),
                         legacy=subprocess.list2cmdline(legacy),
                         cwd=str(project), create=create))
    script = r"""
$ErrorActionPreference = 'Stop'
$shell = New-Object -ComObject WScript.Shell
$current = $true
$legacy = $true
foreach ($job in (ConvertFrom-Json -InputObject $env:NOVACORE_LINKS)) {
    if ($job.create) {
        $link = $shell.CreateShortcut($job.path)
        $link.TargetPath = $job.target
        $link.WorkingDirectory = $job.cwd
        $link.Arguments = $job.args
        $link.Save()
    }
    $link = $shell.CreateShortcut($job.path)
    if (($link.TargetPath -ne $job.target -and $link.TargetPath -ne $job.expanded) -or
        $link.WorkingDirectory -ne $job.cwd) {
        throw "Shortcut mismatch $($job.path)"
    }
    $current = $current -and ($link.Arguments -ceq $job.args)
    $legacy = $legacy -and ($link.Arguments -ceq $job.legacy)
}
if ($current) { 'current' } elseif ($legacy) { 'legacy' }
"""
    powershell = known_folder(0x25) / "WindowsPowerShell/v1.0/powershell.exe"
    menu_format = subprocess.check_output([powershell, "-NoProfile", "-NonInteractive", "-Command", script],
                                          env=dict(os.environ, NOVACORE_LINKS=json.dumps(jobs)),
                                          creationflags=subprocess.CREATE_NO_WINDOW).strip()
    require(menu_format == b"current" or (not create and menu_format == b"legacy"),
            f"Mixed or modified Studio shortcuts: {menu}")
    return menu_format == b"legacy"


def inspect_build(project):
    build = check(project / "build/playtest-vulkan")
    cache = check(build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines()
    for setting in ("CMAKE_BUILD_TYPE:STRING=Release", "CMAKE_GENERATOR:INTERNAL=Ninja",
                    "CMAKE_HOME_DIRECTORY:INTERNAL=" + project.as_posix(),
                    "NOVACORE_BUILD_WORLD_EDITOR:BOOL=ON", "NOVACORE_EDITOR_IMGUI:BOOL=ON",
                    "NOVACORE_REQUIRE_EDITOR_NATIVE:BOOL=ON", "NOVACORE_ENABLE_VULKAN:BOOL=ON"):
        require(setting in cache, f"Wrong CLion build, expected {setting}")
    hashes = inventory(build, FILES)
    for name in FILES:
        path = build / name
        with path.open("rb") as stream:
            if name.endswith((".dll", ".exe")):
                head = stream.read(64)
                require(len(head) == 64 and head[:2] == b"MZ", f"Bad binary: {path}")
                stream.seek(int.from_bytes(head[60:], "little"))
                require(stream.read(6) == b"PE\0\0\x64\x86", f"Expected x64 PE: {path}")
            elif name.endswith(".spv"):
                require(stream.read(4) == b"\x03\x02\x23\x07" and path.stat().st_size >= 20,
                        f"Invalid shader: {path}")
            elif name.endswith(".ttf"):
                require(stream.read(4) == b"\0\1\0\0" and path.stat().st_size ==
                        (164700 if name.endswith("Manrope.ttf") else 111400), f"Invalid APP46 font: {path}")
    for dll in DLLS:
        require(hashes[dll] == hashes[ENGINE + dll], f"Mixed runtimes: {dll}")
    return hashes


@contextmanager
def transaction():
    """Windows rename never overwrites the destination. Reverse completed moves on failure."""
    moves = []

    def move(source, target):
        check(source).rename(check(target))
        moves.append((target, source))

    try:
        yield move
    except BaseException:
        for target, source in reversed(moves):
            check(target).rename(check(source))
        raise


def remove_files(folder, hashes):
    # Never use paths supplied by a receipt. Only remove known unchanged files.
    exact_tree(folder, hashes)
    require(inventory(folder, hashes) == hashes, f"Changed during cleanup: {folder}")
    dirs = set()
    for name in hashes:
        path = check(folder / name)
        path.unlink()
        dirs.update(Path(name).parents)
    for relative in sorted(dirs, key=lambda x: -len(x.parts)):
        check(folder / relative).rmdir()


class Installation:
    def __init__(self, project, local, programs, *, location=None):
        if location is not None:
            check(location)
            for parent in (location, *location.parents):
                # Never add folders to a managed installation or its exact shortcut inventory.
                require(not any((parent / slot / RECEIPT).is_file() for slot in ("current", "previous"))
                        and not (parent / RECEIPT).is_file()
                        and not (parent.name.casefold() == APP.casefold() and (parent / LINKS[0]).exists()),
                        f"Choose a parent folder outside an existing Studio installation: {parent}")
        self.project = check(project)
        self.build = project / "build/playtest-vulkan"
        self.root = check((location if location is not None else local / "Programs") / APP)
        self.menu = check(programs / APP)
        self.data = check(local / APP / "Layouts")
        self.current = self.root / "current"
        self.previous = self.root / "previous"
        self.owner = {"product": APP, "format": 1, "project": str(project),
                      "root": str(self.root), "menu": str(self.menu)}

    def project_files(self):
        for name in (NYSA, AURELIA, CATALOG):
            path = check(self.project / name)
            require(path.is_file() and path.stat().st_size, f"Project file missing: {path}")

    def verify_shaders(self, hashes):
        # The current renderer embeds this absolute CLion output directory.
        for name in hashes:
            if name.startswith(SHADERS):
                require(digest(self.build / name) == hashes[name],
                        f"Restore matching CLion shaders before launch: {name}")

    def verify_slot(self, slot, links):
        receipt = check(slot / RECEIPT)
        require(receipt.stat().st_size < 65536, f"Invalid receipt: {receipt}")
        record = json.loads(receipt.read_bytes())
        # Older installations can be updated or rolled back only as a complete set.
        require(isinstance(record, dict) and isinstance(record.get("files"), dict), f"Invalid receipt: {receipt}")
        names = next((items for items in (FILES, POSE_FILES, DENSE_FILES, HDR_FILES, HISTORY_FILES, LEGACY_FILES)
                      if record["files"].keys() == set(items)), None)
        require(names is not None, f"Unknown file inventory: {receipt}")
        exact_tree(slot, (*names, RECEIPT))
        files = inventory(slot, names)
        expected = dict(self.owner, files=files, shortcuts=links)
        require(record == expected, f"Foreign or modified installation: {slot}")
        return dict(files, **{RECEIPT: digest(receipt)})

    def verify(self):
        require({p.name for p in check(self.root).iterdir()} in ({"current"}, {"current", "previous"}),
                f"Unexpected installation contents: {self.root}")
        exact_tree(self.menu, LINKS)
        links = inventory(self.menu, LINKS)
        active = self.verify_slot(self.current, links)
        previous = self.verify_slot(self.previous, links) if check(self.previous).exists() else None
        legacy = shortcuts(self.menu, self.project, self.current, self.data)
        return active, previous, links, legacy

    def replace_menu(self, move, menu_stage, receipts, slots, links):
        # Both slots refer to the same menu. Rebind only the retained receipts,
        # inside the same reversible move sequence as the binary update.
        old_menu = self.menu.parent / (menu_stage.name + "-old")
        move(self.menu, old_menu)
        move(menu_stage, self.menu)
        receipts.mkdir()
        backups = {}
        for slot, validated in slots:
            if not validated:
                continue
            files = validated.copy()
            backups[slot.name] = files.pop(RECEIPT)
            # Each rename needs its own destination for a two-slot rollback.
            pending = receipts / (slot.name + ".pending")
            with pending.open("x", encoding="utf-8") as out:
                json.dump(dict(self.owner, files=files, shortcuts=links), out, indent=2)
            move(slot / RECEIPT, receipts / slot.name)
            require(digest(receipts / slot.name) == backups[slot.name], f"Receipt changed during update: {slot}")
            move(pending, slot / RECEIPT)
        return old_menu, backups

    def stage(self, stage, files, links):
        stage.mkdir()
        for name in FILES:
            target = check(stage / name)
            target.parent.mkdir(parents=True, exist_ok=True)
            with check(self.build / name).open("rb") as src, target.open("xb") as dst:
                for chunk in iter(lambda: src.read(1024 * 1024), b""):
                    dst.write(chunk)
        with (stage / RECEIPT).open("x", encoding="utf-8") as out:
            json.dump(dict(self.owner, files=files, shortcuts=links), out, indent=2)
        self.verify_slot(stage, links)
        require(inventory(self.build, FILES) == files, "Build changed during setup")

    def run(self, action):
        token = ".studio-" + uuid.uuid4().hex
        stage = check(self.root.parent / token)
        menu_stage = check(self.menu.parent / token)
        retired = check(self.root.parent / (token + "-old"))
        if action != "uninstall":
            self.project_files()
        if action in ("install", "update", "inspect"):
            files = inspect_build(self.project)
            if action == "inspect":
                return files
        if action == "install":
            require(not self.root.exists() and not self.menu.exists(), "Installation or menu already exists")
            self.root.parent.mkdir(parents=True, exist_ok=True)
            self.data.mkdir(parents=True, exist_ok=True)
            self.menu.parent.mkdir(parents=True, exist_ok=True)
            menu_stage.mkdir()
            shortcuts(menu_stage, self.project, self.current, self.data, create=True)
            links = inventory(menu_stage, LINKS)
            stage.mkdir()
            self.stage(stage / "current", files, links)
            with transaction() as move:
                move(stage, self.root)
                move(menu_stage, self.menu)
                active, _, _, _ = self.verify()
                self.verify_shaders(active)
            return files

        active, previous, links, legacy = self.verify()
        if action == "validate":
            self.verify_shaders(active)
            return active
        require_idle(self.current)
        if previous:
            require_idle(self.previous)
        if action == "uninstall":
            with transaction() as move:
                move(self.menu, menu_stage)
                move(self.root, stage)
            remove_files(menu_stage, links)
            remove_files(stage / "current", active)
            if previous:
                remove_files(stage / "previous", previous)
            stage.rmdir()
            return {}
        if action == "rollback":
            require(previous, "No previous version")
            self.verify_shaders(previous)
            with transaction() as move:
                move(self.current, stage)
                move(self.previous, self.current)
                move(stage, self.previous)
                self.verify()
            return previous
        require(action == "update", "Unknown operation")
        changed = any(active.get(name) != files[name] for name in FILES)
        if not changed and not legacy:
            return files
        new_links = links
        if legacy:
            menu_stage.mkdir()
            shortcuts(menu_stage, self.project, self.current, self.data, create=True)
            new_links = inventory(menu_stage, LINKS)
        if changed:
            self.stage(stage, files, new_links)
        with transaction() as move:
            if changed:
                if previous:
                    move(self.previous, retired)
                move(self.current, self.previous)
                move(stage, self.current)
            if legacy:
                receipts = check(self.root.parent / (token + "-receipts"))
                slots = [(self.previous, active)] if changed else [(self.current, active), (self.previous, previous)]
                old_menu, backups = self.replace_menu(move, menu_stage, receipts, slots, new_links)
                require(inventory(old_menu, LINKS) == links, f"Shortcuts changed during update: {old_menu}")
            self.verify()
            self.verify_shaders(files)
        if legacy:
            remove_files(old_menu, links)
            remove_files(receipts, backups)
        if changed and previous:
            remove_files(retired, previous)
        return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("inspect", "install", "validate", "update", "rollback", "uninstall"))
    parser.add_argument("--location", type=Path, default=os.environ.get("NOVACORE_STUDIO_LOCATION") or None,
                        help="Local parent for Studio, its shortcuts and layouts")
    args = parser.parse_args()
    try:
        require(sys.platform == "win32", "Windows only")
        project = Path(__file__).absolute().parents[2]
        if args.location is None:
            app = Installation(project, known_folder(0x1c), known_folder(0x02))
        else:
            local = check(args.location)
            app = Installation(project, local / "Settings", local / "Shortcuts", location=local)
        # Serialize setup commands even if started from separate checkouts.
        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.CreateMutexW.restype = ctypes.c_void_p
        mutex = kernel.CreateMutexW(None, False, r"Local\NovaCoreStudioUserSetup")
        status = ctypes.get_last_error()
        require(mutex and status != 183, "Another Studio setup is running or the setup lock is unavailable")
        try:
            hashes = app.run(args.action)
        finally:
            kernel.CloseHandle(ctypes.c_void_p(mutex))
        print(f"{APP} {args.action} OK")
        if hashes:
            print("Editor SHA256", hashes[EDITOR])
            print("Game SHA256  ", hashes[GAME])
        if args.action == "inspect":
            print(json.dumps(hashes, indent=2))
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"Studio setup failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
