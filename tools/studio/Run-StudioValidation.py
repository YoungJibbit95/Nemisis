"""Shared NovaCore Studio validation tiers. Never silently substitute a backend."""
import argparse
import datetime
import hashlib
import json
import re
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--tier", choices=("smoke", "full", "native"), required=True)
    for name in ("editor", "game", "project-root", "map", "output"):
        p.add_argument("--" + name, type=Path, required=True)
    p.add_argument("--authored-test", type=Path)
    p.add_argument("--game-sha", required=True)
    p.add_argument("--engine-sha", required=True)
    p.add_argument("--configuration", required=True)
    a = p.parse_args()
    root, editor, game, map_path = (x.resolve(strict=True) for x in
                                   (a.project_root, a.editor, a.game, a.map))
    actual = subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    if actual != a.game_sha:
        raise RuntimeError("Game source identity changed")
    for name in ("novacore-revision.txt", "novacore-ui-revision.txt"):
        if (root / "cmake" / name).read_text().strip() != a.engine_sha:
            raise RuntimeError("Engine source identity/pin mismatch")
    a.output.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="run-", dir=a.output.resolve()))
    report = {"game_sha": a.game_sha, "engine_sha": a.engine_sha,
              "configuration": a.configuration, "tier": a.tier,
              "started_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
              "editor": str(editor), "game": str(game), "map": str(map_path),
              "results": [], "skipped": [], "status": "running"}
    def write():
        (out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    def run(name, command, seconds=120, env=None, expected_line=None):
        log = out / (name + ".log")
        entry = {"name": name, "command": list(map(str, command)), "log": str(log)}
        report["results"].append(entry)
        write()
        print("Studio validation:", name, flush=True)
        try:
            with log.open("wb") as stream:
                result = subprocess.run(entry["command"], cwd=root, env=env,
                    stdout=stream, stderr=subprocess.STDOUT, timeout=seconds)
            entry["exit_code"] = result.returncode
            if result.returncode:
                raise RuntimeError(f"{name} exited {result.returncode}")
            if expected_line is not None:
                lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
                matched = (any(expected_line.fullmatch(line) for line in lines)
                           if isinstance(expected_line, re.Pattern) else expected_line in lines)
                if not matched:
                    raise RuntimeError(f"{name} did not report the loaded project: {expected_line}")
            entry["status"] = "passed"
        except Exception as exc:
            entry["status"] = "failed"
            entry["error"] = str(exc)
            if log.exists():
                print(log.read_text(errors="replace")[-12000:], flush=True)
            raise
        finally:
            write()
    def digest(path):
        with path.open("rb") as stream:
            return hashlib.file_digest(stream, "sha256").hexdigest() if hasattr(hashlib, "file_digest") else hashlib.sha256(stream.read()).hexdigest()
    catalog = root / "configs/assets/nemisis_assets.json"
    before = (digest(editor), digest(game))
    report["editor_sha256"], report["game_sha256"] = before
    try:
        source_hashes = (digest(map_path), digest(catalog))
        records = json.loads(catalog.read_text(encoding="utf-8-sig"))["assets"]
        if map_path.suffix == ".map":
            project = dict(format="prototype", catalog_records=len(records))
            expected = re.compile(r"NOVACORE_STUDIO_PROJECT world=\S+ objects=[1-9]\d* catalog_records="
                                  + str(len(records)) + r" mesh_instances=[1-9]\d* mesh_resources=[1-9]\d*")
        else:
            document = json.loads(map_path.read_text(encoding="utf-8-sig"))
            meshes = [(obj.get("assetId", ""), obj.get("textureAssetId", ""), obj.get("textureTiling", 1))
                      for obj in document["objects"] if obj["kind"] == "mesh" or obj.get("textureAssetId")]
            project = dict(world=document["id"], objects=len(document["objects"]), catalog_records=len(records),
                           mesh_instances=len(meshes), mesh_resources=len(set(meshes)))
            expected = "NOVACORE_STUDIO_PROJECT " + " ".join(f"{key}={value}" for key, value in project.items())
        report["project"] = dict(project, map_sha256=source_hashes[0], catalog_sha256=source_hashes[1])
        smoke = [editor, "--studio-smoke", "--map", map_path, "--project-root", root,
                 "--asset-manifest", catalog, "--game", game]
        if a.tier == "native":
            if not sys.platform.startswith("linux"):
                raise RuntimeError("native tier requires Linux X11/Xvfb")
            for tool in ("xvfb-run", "xdotool", "import", "timeout"):
                if not shutil.which(tool):
                    raise RuntimeError("Missing native dependency: " + tool)
            icds = sorted(Path("/usr/share/vulkan/icd.d").glob("lvp_icd*.json"))
            if not icds:
                raise RuntimeError("Software Vulkan ICD unavailable")
            env = dict(os.environ, VK_ICD_FILENAMES=str(icds[0]),
                       VK_INSTANCE_LAYERS="VK_LAYER_KHRONOS_validation", SDL_VIDEODRIVER="x11")
            run("studio-project-smoke", ["xvfb-run", "-a", "-s", "-screen 0 1280x800x24", *smoke],
                env=env, expected_line=expected)
            suites = [
                ("editor-roundtrip", "tests/editor_native_roundtrip.py", True, 420),
                ("studio-roundtrip", "tests/world/studio_native_roundtrip.py", True, 420),
                ("studio-asset-preview", "tests/world/studio_asset_preview.py", False, 180),
                ("studio-placement", "tests/world/studio_asset_placement.py", True, 420),
                ("studio-construction", "tests/world/studio_wall_construction.py", True, 240),
                ("studio-workspaces", "tests/world/studio_workspace_roundtrip.py", True, 240),
            ]
            report["backend"] = "Linux X11/Xvfb software Vulkan (lavapipe)"
            run("studio-project-roundtrip", ["timeout", "--kill-after=5s", "240", "xvfb-run", "-a", "-s",
                "-screen 0 1280x800x24", sys.executable, root / "tests/world/studio_project_roundtrip.py",
                "--editor", editor, "--game", game, "--map", map_path, "--output", out / "studio-project-roundtrip"],
                255, env)
            for name, script, needs_game, seconds in suites:
                cmd = ["timeout", "--kill-after=5s", str(seconds), "xvfb-run", "-a", "-s",
                       "-screen 0 1280x800x24", sys.executable, str(root / script),
                       "--editor", str(editor), "--output", str(out / name)]
                if needs_game:
                    cmd += ["--game", str(game)]
                run(name, cmd, seconds + 15, env)
            report["skipped"].append("Windows desktop, physical GPU and human visual/walking acceptance")
        else:
            report["backend"] = "local native Vulkan (device identity in logs)"
            run("studio-project-smoke", smoke, expected_line=expected)
            run("map-check", [game, "--map", map_path, "--check-map"])
            if a.tier == "full":
                for option in ("--self-test", "--input-test", "--asset-test", "--studio-ui-test"):
                    run(option[2:], [editor, option])
                if not a.authored_test:
                    raise RuntimeError("Full local tier requires --authored-test")
                run("authored-world-kcc", [a.authored_test.resolve(strict=True),
                    root / "configs/maps/editor-room.world.json", root / "configs/assets/nemisis_assets.json"])
                run("game-map-vulkan", [game, "--map", map_path, "--vulkan-smoke"])
            report["skipped"].append("Linux X11 native interaction suite; use --tier native on Linux/CI")
            if a.tier == "smoke":
                report["skipped"].append("Full CPU and game Vulkan validation")
            report["skipped"].append("Human visual/walking acceptance")
        if (digest(editor), digest(game)) != before:
            raise RuntimeError("Test executables changed during validation")
        if (digest(map_path), digest(catalog)) != source_hashes:
            raise RuntimeError("Project validation changed the source map or asset catalog")
        report["status"] = "passed"
    except Exception as exc:
        report["status"] = "failed"
        report["error"] = str(exc)
        raise
    finally:
        write()
        print("Studio validation report:", out / "report.json", flush=True)


if __name__ == "__main__":
    main()
