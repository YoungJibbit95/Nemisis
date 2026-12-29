"""Assemble the launcher ZIP from an isolated Windows Release build. Never publish from here."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
NAME = "Nemisis-Windows-x64.zip"
BINARIES = ("nemisis_game.exe", "nemisis_match_server.exe")
RUNTIME = ("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll",
           "libgomp-1.dll", "libatomic-1.dll", "libssp-0.dll", "ozz-animation-MIT.txt")


def version(repo, development):
    def git(*args):
        return subprocess.check_output(["git", *args], cwd=repo, text=True).strip()
    if not development and git("status", "--porcelain"):
        raise ValueError(f"Release requires a clean checkout: {repo}")
    return git("rev-parse", "HEAD")


def package_files(root, build, tracked=None):
    files = {}

    def add(source, arc):
        if not source.is_file() or source.is_symlink() or source.stat().st_size == 0:
            raise ValueError(f"Missing or invalid package file: {arc}")
        if arc in files:
            raise ValueError(f"Duplicate file: {arc}")
        files[arc] = source

    for name in BINARIES:
        add(build / name, name)
    for name in RUNTIME:
        if (build / name).exists():
            add(build / name, name)
    if not any(name.endswith(".dll") for name in files):
        raise ValueError("Missing MinGW runtime DLLs")
    add(root / "LICENSE.md", "LICENSE.md")
    # Keep the relative link in LICENSE.md valid in both the checkout and the ZIP.
    gait_notice = "tools/animation/r55_gait/NOTICE.txt"
    add(root / gait_notice, gait_notice)
    for folder in ("configs", "assets"):
        for path in sorted((root / folder).rglob("*")):
            rel = path.relative_to(root)
            if tracked is not None and rel.as_posix() not in tracked:
                continue
            if not path.is_file() or "user" in rel.parts or "briefs" in rel.parts:
                continue
            if any(part.startswith(".") for part in rel.parts):
                continue
            # The development scan records the local checkout path.
            if rel.as_posix() == "assets/processed/readiness/asset_readiness_scan.json":
                continue
            if "source" in rel.parts and not (
                rel.parts[:3] == ("assets", "source", "textures") and
                rel.parts[3] in ("lore_industrial", "lore_surfaces") and path.suffix == ".jpg"
            ):
                continue
            if (rel.parts[:2] == ("assets", "project_assets")
                    and path.name not in ("skybox1.glb", "skybox1.metadata.json") and path.suffix != ".md"):
                continue
            if path.suffix.lower() not in {
                ".map", ".match", ".json", ".glb", ".jpg", ".jpeg", ".png", ".tga", ".svg",
                ".rml", ".rcss", ".ttf", ".otf", ".txt", ".md", ".ogg", ".wav", ".bin", ".ktx2"
            }:
                continue
            if path.stat().st_size:
                add(path, rel.as_posix())
    shaders = build / "Novacore-Engine/generated/novacore/shaders"
    plan = (build / "build.ninja").read_text(encoding="utf-8").replace("\\", "/")
    # CMake may fall back to a headless target even when SDL3 was requested.
    definitions = [line.split() for line in plan.splitlines()
                   if line.lstrip().startswith("DEFINES = ") and "-DNEMISIS_PACKAGED_GAME=1" in line.split()]
    required = {"-DNOVACORE_HAS_SDL3=1", "-DNOVACORE_HAS_VULKAN=1"}
    if not definitions or not all(required.issubset(flags) for flags in definitions):
        raise ValueError("The packaged game must be compiled with SDL3 and Vulkan")
    outputs = set(re.findall(r"^build Novacore-Engine/generated/novacore/shaders/([^ /:]+\.spv)[ :]", plan, re.M))
    for path in sorted(shaders / name for name in outputs):
        add(path, "shaders/" + path.name)
    for name in ("sky.vert.spv", "mesh_cull.comp.spv", "mesh_cull_dense.comp.spv", "skin_mesh.comp.spv", "world_history.comp.spv",
                 "pose_history.vert.spv", "pose_history.frag.spv", "world_history_pose.comp.spv",
                 "world_history_pose_debug.comp.spv", "world_history_pose_mist.comp.spv", "world_history_pose_mist_debug.comp.spv",
                 "world_history_contact.comp.spv", "world_history_contact_mist.comp.spv",
                 "world_history_pose_contact.comp.spv", "world_history_pose_contact_mist.comp.spv",
                 "hdr_resolve.frag.spv", "hdr_reduce.frag.spv", "hdr_exposure.frag.spv", "hdr_composite.frag.spv"):
        if "shaders/" + name not in files:
            raise ValueError(f"Incomplete Vulkan distribution: {name}")
    if "assets/project_assets/skybox1.metadata.json" not in files:
        raise ValueError("Missing skybox metadata")
    catalogs = ["configs/assets/nemisis_assets.json"]
    for manifest in ("ready_assets.json", "preview_assets.json"):
        arc = "project-fps-candidate/" + manifest
        add(build / arc, arc)
        catalogs.append(arc)
    for arc in catalogs:
        for record in json.loads(files[arc].read_text(encoding="utf-8"))["assets"]:
            cooked = record.get("cooked")
            if not cooked or cooked in files:
                continue
            if (cooked.startswith("project-fps-candidate/") and cooked.endswith(".glb")
                    and Path(cooked).name == cooked.split("/", 1)[1]):
                add(build / cooked, cooked)
                sidecar = Path(cooked).with_suffix(".metadata.json")
                add(build / sidecar, sidecar.as_posix())
                # The FPS cooker stores the material images outside the GLB.
                with (build / cooked).open("rb") as stream:
                    magic, version_id, _, size, kind = struct.unpack("<4sIII4s", stream.read(20))
                    if magic != b"glTF" or version_id != 2 or kind != b"JSON":
                        raise ValueError(f"Bad cooked GLB: {cooked}")
                    scene = json.loads(stream.read(size))
                for image in scene.get("images", []):
                    uri = image.get("uri", "")
                    if not uri or uri.startswith("data:"):
                        continue
                    if (not uri.startswith("textures/") or uri[9:] != Path(uri).name
                            or Path(uri).suffix.lower() not in (".png", ".jpg", ".jpeg")):
                        raise ValueError(f"Unexpected FPS image URI: {uri}")
                    texture = "project-fps-candidate/" + uri
                    if texture not in files:
                        add(build / texture, texture)
            else:
                raise ValueError(f"Cooked asset not staged: {cooked}")
    if len({n.casefold() for n in files}) != len(files):
        raise ValueError("File names collide on Windows")
    return files


def check_binaries(files, objdump):
    bundled = {name.casefold() for name in files if name.endswith(".dll")}
    system = Path(os.environ["SystemRoot"]) / "System32"
    imports = set()
    for name, file in files.items():
        if not name.endswith((".dll", ".exe")):
            continue
        headers = subprocess.check_output([objdump, "-p", file], text=True, errors="replace")
        if "file format pei-x86-64" not in headers:
            raise ValueError(f"Expected Windows x64 binary: {name}")
        imports.update(dll.casefold() for dll in re.findall(r"DLL Name:\s*(\S+)", headers))
    for dll in sorted(imports - bundled):
        if dll.startswith(("api-ms-win-", "ext-ms-win-")):
            continue
        if dll.startswith(("lib", "sdl")) or not (system / dll).is_file():
            raise ValueError(f"Missing imported DLL: {dll}")
    if "vulkan-1.dll" not in imports:
        raise ValueError("Vulkan backend not linked")


def write_package(files, target, info):
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as temp:
        path = Path(temp) / NAME
        with ZipFile(path, "x", ZIP_DEFLATED, compresslevel=2) as archive:
            for name, source in sorted(files.items()):
                archive.write(source, name)
            archive.writestr("build-info.json", json.dumps(info, indent=2))
        if path.stat().st_size >= 2**31:
            raise ValueError("Package exceeds the release asset limit")
        digest = hashlib.sha256()
        with path.open("rb") as source:
            for chunk in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(chunk)
        os.replace(path, target)
    print(target, target.stat().st_size, "sha256:" + digest.hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/windows-portable")
    parser.add_argument("--output", type=Path, default=ROOT / "build/packages")
    parser.add_argument("--development", action="store_true", help="Local integration only. Never distribute.")
    args = parser.parse_args()
    build = args.build.resolve()
    cache = dict(line.split("=", 1) for line in (build / "CMakeCache.txt").read_text(
        encoding="utf-8").splitlines() if "=" in line and not line.startswith(("#", "//")))
    engine = Path(cache["NovaCore_SOURCE_DIR:STATIC"])
    flags = ("NOVACORE_PORTABLE_SHADERS", "NEMISIS_BUILD_PROJECT_FPS_CANDIDATE",
             "NOVACORE_ENABLE_SDL3", "NOVACORE_ENABLE_VULKAN")
    if (any(cache.get(key + ":BOOL") != "ON" for key in flags)
            or cache.get("CMAKE_BUILD_TYPE:STRING") != "Release"
            or Path(cache["CMAKE_HOME_DIRECTORY:INTERNAL"]).resolve() != ROOT):
        raise ValueError("Use the windows-portable Release preset")
    info = {"game": version(ROOT, args.development), "engine": version(engine, args.development),
            "development": args.development}
    if not args.development and info["engine"] != (ROOT / "cmake/novacore-revision.txt").read_text().strip():
        raise ValueError("Engine checkout differs from the game pin")
    tracked = None
    if not args.development:
        tracked = set(subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0"))
    files = package_files(ROOT, build, tracked)
    check_binaries(files, cache["CMAKE_OBJDUMP:FILEPATH"])
    write_package(files, args.output / ("Nemisis-LOCAL-ONLY.zip" if args.development else NAME), info)


if __name__ == "__main__":
    main()
