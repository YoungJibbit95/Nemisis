"""Verify the ZIP contract without accessing GitHub or starting a graphical game."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from package_windows import BINARIES, NAME, package_files, write_package


class PackageTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.build = self.root / "build"
        self.data = self.build / "project-fps-candidate"
        self.shaders = self.build / "Novacore-Engine/generated/novacore/shaders"

        def create(name, data=b"x"):
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)

        for name in (*BINARIES, "libwinpthread-1.dll"):
            create(self.build / name)
        for name in ("configs/user/nemisis_user.json", "assets/project_assets/skybox1.metadata.json",
                     "assets/source/private.png", "assets/world.blend", "tools/animation/r55_gait/bake.py",
                     "assets/processed/readiness/asset_readiness_scan.json"):
            create(name)
        for name in ("LICENSE.md", "tools/animation/r55_gait/NOTICE.txt"):
            create(name, (ROOT / name).read_bytes())
        create("configs/assets/nemisis_assets.json", b'{"assets":[]}')
        create(self.data / "ready_assets.json", b'{"assets":[{"cooked":"project-fps-candidate/arms.glb"}]}')
        create(self.data / "preview_assets.json", b'{"assets":[]}')
        scene = b'{"images":[{"uri":"textures/00.jpg"}]}'
        create(self.data / "arms.glb", struct.pack("<4sIII4s", b"glTF", 2, 20 + len(scene), len(scene), b"JSON") + scene)
        create(self.data / "arms.metadata.json")
        create(self.data / "textures/00.jpg")
        rules = ["  DEFINES = -DNEMISIS_PACKAGED_GAME=1 -DNOVACORE_HAS_SDL3=1 -DNOVACORE_HAS_VULKAN=1"]
        for shader in ("sky.vert", "mesh_cull.comp", "mesh_cull_dense.comp", "skin_mesh.comp", "world_history.comp", "extra.frag",
                       "pose_history.vert", "pose_history.frag", "world_history_pose.comp",
                       "world_history_pose_debug.comp", "world_history_pose_mist.comp", "world_history_pose_mist_debug.comp",
                       "world_history_contact.comp", "world_history_contact_mist.comp",
                       "world_history_pose_contact.comp", "world_history_pose_contact_mist.comp",
                       "hdr_resolve.frag", "hdr_reduce.frag", "hdr_exposure.frag", "hdr_composite.frag"):
            create(self.shaders / (shader + ".spv"))
            rules.append(f"build Novacore-Engine/generated/novacore/shaders/{shader}.spv: CUSTOM_COMMAND")
        create(self.build / "build.ninja", "\n".join(rules).encode())

    def test_reject_headless_build(self):
        plan = self.build / "build.ninja"
        original = plan.read_text()
        for flag in ("NOVACORE_HAS_SDL3", "NOVACORE_HAS_VULKAN", "NEMISIS_PACKAGED_GAME"):
            with self.subTest(flag=flag):
                plan.write_text(original.replace(flag + "=1", flag + "=0"))
                with self.assertRaisesRegex(ValueError, "SDL3 and Vulkan"):
                    package_files(self.root, self.build)

    def test_isolated_payload(self):
        files = package_files(self.root, self.build)
        write_package(files, self.root / NAME, {"development": True})
        with ZipFile(self.root / NAME) as release:
            self.assertIsNone(release.testzip())
            self.assertIn("project-fps-candidate/textures/00.jpg", release.namelist())
            self.assertIn("project-fps-candidate/arms.metadata.json", release.namelist())
            for stage in ("resolve", "reduce", "exposure", "composite"):
                self.assertIn(f"shaders/hdr_{stage}.frag.spv", release.namelist())
            self.assertNotIn("configs/user/nemisis_user.json", release.namelist())
            self.assertNotIn("assets/world.blend", release.namelist())
            self.assertNotIn("assets/source/private.png", release.namelist())
            self.assertNotIn("assets/processed/readiness/asset_readiness_scan.json", release.namelist())

    def test_motion_attribution(self):
        notice = "tools/animation/r55_gait/NOTICE.txt"
        files = package_files(self.root, self.build)
        write_package(files, self.root / NAME, {"development": True})
        with ZipFile(self.root / NAME) as release:
            self.assertEqual([name for name in release.namelist() if name.startswith("tools/")], [notice])
            self.assertEqual(release.read(notice), (ROOT / notice).read_bytes())
            self.assertIn(f"({notice})", release.read("LICENSE.md").decode("utf-8"))

    def test_hdr_shaders_must_be_declared_outputs(self):
        plan = self.build / "build.ninja"
        original = plan.read_text().splitlines()
        for stage in ("resolve", "reduce", "exposure", "composite"):
            name = f"hdr_{stage}.frag.spv"
            with self.subTest(stage=stage):
                # A stale file on disk cannot substitute for a missing build rule.
                plan.write_text("\n".join(line for line in original if name not in line))
                with self.assertRaisesRegex(ValueError, "Incomplete Vulkan distribution"):
                    package_files(self.root, self.build)

    def test_required_files(self):
        for file in (self.data / "arms.metadata.json", self.data / "textures/00.jpg",
                     self.shaders / "extra.frag.spv", self.root / "assets/project_assets/skybox1.metadata.json",
                     self.root / "tools/animation/r55_gait/NOTICE.txt", self.build / "libwinpthread-1.dll"):
            with self.subTest(file=file):
                data = file.read_bytes()
                file.unlink()
                with self.assertRaises(ValueError):
                    package_files(self.root, self.build)
                file.write_bytes(data)


def exercise(archive):
    """Stream a local build to the real installer in a temporary game library."""
    with tempfile.TemporaryDirectory(prefix="Nemisis game ") as tmp:
        base = Path(tmp)
        with archive.open("rb") as stream:
            checksum = hashlib.sha256()
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                checksum.update(block)
            digest = "sha256:" + checksum.hexdigest()
        installer = ROOT / "tools/nemisis_launcher/installer.py"

        def operation(action, previous=None, release_id=1):
            release = dict(version=f"local-{release_id}", published=release_id, digest=digest, size=archive.stat().st_size)
            opts = {"release": release, "expected": previous}
            with archive.open("rb") as data:
                output = subprocess.check_output([sys.executable, "-I", "-B", installer, action, base, json.dumps(opts)],
                                                 stdin=data, timeout=300)
            return json.loads(output.splitlines()[-1])["result"]

        first = operation("install")
        runtime = Path(first["directory"])
        env = dict(os.environ, PATH=str(Path(os.environ["SystemRoot"]) / "System32"), LOCALAPPDATA=tmp)
        for scene in ("study", "reference"):
            subprocess.run([runtime / BINARIES[0], "--map", f"configs/maps/aurelia-{scene}.world.json", "--check-map"],
                           cwd=runtime, env=env, check=True, timeout=90)
        settings = runtime / "configs/user/nemisis_user.json"
        settings.parent.mkdir(exist_ok=True)
        settings.write_bytes(b'{"fixture":true}')
        second = operation("install", first["id"], 2)
        assert Path(second["directory"], "configs/user/nemisis_user.json").read_bytes() == settings.read_bytes()
        assert operation("current")["id"] == second["id"]
        assert operation("rollback")["id"] == first["id"]
        assert operation("current")["id"] == first["id"]
        print("Installed, loaded Aurelia, migrated settings, activated update and restored previous version", digest)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--exercise":
        exercise(Path(sys.argv[2]))
    else:
        unittest.main()
