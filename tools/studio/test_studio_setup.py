"""Windows CPU test. All destinations are private temporary directories."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import studio_setup as setup


class SetupTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="Studio & test ")
        self.addCleanup(temp.cleanup)
        base = Path(temp.name)
        self.app = setup.Installation(base / "Project", base / "Local", base / "Programs")
        self.app.menu.parent.mkdir()
        for name in (setup.AURELIA, setup.NYSA, setup.CATALOG):
            path = self.app.project / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"private")
        for name in setup.FILES:
            path = self.app.build / name
            path.parent.mkdir(parents=True, exist_ok=True)
            content = b"license"
            if name.endswith((".dll", ".exe")):
                content = b"MZ" + bytes(58) + b"\x40\0\0\0PE\0\0\x64\x86"
            if name.endswith(".ttf"):
                content = b"\0\1" + bytes(164698 if "Manrope" in name else 111398)
            if name.endswith(".spv"):
                content = b"\x03\x02\x23\x07" + bytes(16)
            path.write_bytes(content)
        (self.app.build / "CMakeCache.txt").write_text(
            "CMAKE_BUILD_TYPE:STRING=Release\nCMAKE_GENERATOR:INTERNAL=Ninja\n"
            f"CMAKE_HOME_DIRECTORY:INTERNAL={self.app.project.as_posix()}\n"
            "NOVACORE_BUILD_WORLD_EDITOR:BOOL=ON\nNOVACORE_EDITOR_IMGUI:BOOL=ON\n"
            "NOVACORE_REQUIRE_EDITOR_NATIVE:BOOL=ON\nNOVACORE_ENABLE_VULKAN:BOOL=ON\n", encoding="utf-8")

    def test_selected_drive(self):
        target = self.app.project.parent / "Other drive"
        app = setup.Installation(self.app.project, target / "Settings", target / "Shortcuts", location=target)
        app.run("install")
        self.assertEqual(app.root, target / setup.APP)
        self.assertFalse(self.app.root.exists())
        self.assertTrue((app.current / setup.GAME).is_file())
        self.assertTrue((app.menu / "Aurelia.lnk").is_file())
        before = set(target.rglob("*"))
        for nested in (app.root, app.current, app.current / setup.ENGINE, app.menu):
            with self.subTest(nested=nested), self.assertRaisesRegex(ValueError, "outside an existing"):
                setup.Installation(app.project, nested / "Settings", nested / "Shortcuts", location=nested).run("install")
            self.assertEqual(set(target.rglob("*")), before)
        layout = app.data / "NovaCore Studio.ini"
        layout.write_bytes(b"personal")
        app.run("validate")
        app.run("uninstall")
        self.assertEqual(layout.read_bytes(), b"personal")
        self.assertFalse(app.menu.exists())

    def test_drive_install_and_history_upgrade(self):
        target = self.app.project.parent / "Games"
        app = setup.Installation(self.app.project, target / "Settings", target / "Shortcuts", location=target)
        app.menu.parent.mkdir(parents=True)
        with patch.object(setup, "FILES", setup.LEGACY_FILES):
            app.run("install")
        self.assertEqual(app.root, target / setup.APP)
        layout = app.data / "NovaCore Studio.ini"
        layout.write_bytes(b"personal")
        with patch.object(setup, "FILES", setup.HISTORY_FILES):
            app.run("update")
            app.run("validate")
        with patch.object(setup, "FILES", setup.HDR_FILES):
            app.run("update")
            app.run("validate")
        app.run("update")
        app.run("validate")
        self.assertTrue((app.current / setup.SHADERS / "mesh_cull_dense.comp.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "world_history_mist.comp.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "hdr_reduce.frag.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "hdr_exposure.frag.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "hdr_composite.frag.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "planar_capture.frag.spv").is_file())
        app.run("rollback")
        app.run("validate")
        self.assertFalse((app.current / setup.SHADERS / "mesh_cull_dense.comp.spv").exists())
        self.assertTrue((app.current / setup.SHADERS / "hdr_exposure.frag.spv").is_file())
        self.assertTrue((app.current / setup.SHADERS / "hdr_composite.frag.spv").is_file())
        app.run("uninstall")
        self.assertFalse(app.root.exists())
        self.assertFalse(app.menu.exists())
        self.assertEqual(layout.read_bytes(), b"personal")

    def test_incomplete_hdr_build(self):
        for stage in ("reduce", "exposure", "composite"):
            path = self.app.build / setup.SHADERS / f"hdr_{stage}.frag.spv"
            with self.subTest(stage=stage):
                data = path.read_bytes()
                path.unlink()
                with self.assertRaises(FileNotFoundError):
                    self.app.run("inspect")
                path.write_bytes(data)

    def test_lifecycle(self):
        app = self.app
        first = app.run("install")
        layout = app.data / "Animation.ini"
        layout.write_bytes(b"personal")
        app.run("validate")
        with self.assertRaises(ValueError):
            app.run("install")
        exe = app.build / setup.EDITOR
        exe.write_bytes(exe.read_bytes() + b"second")
        second = app.run("update")
        self.assertNotEqual(first, second)
        app.run("update")
        self.assertEqual(app.run("rollback")[setup.EDITOR], first[setup.EDITOR])
        exe.write_bytes(exe.read_bytes() + b"third")
        app.run("update")
        extra = app.current / "my map"
        extra.write_bytes(b"user")
        with self.assertRaises(ValueError):
            app.run("uninstall")
        self.assertEqual(extra.read_bytes(), b"user")
        extra.unlink()
        app.run("uninstall")
        self.assertFalse(app.root.exists())
        self.assertFalse(app.menu.exists())
        self.assertEqual(layout.read_bytes(), b"personal")
        self.assertEqual((app.project / setup.AURELIA).read_bytes(), b"private")

    def test_refusals(self):
        app = self.app
        app.root.mkdir(parents=True)
        with self.assertRaises(ValueError):
            app.run("install")
        app.root.rmdir()
        source = app.build / setup.GAME
        source.write_bytes(b"")
        with self.assertRaises(ValueError):
            app.run("install")
        self.assertFalse(app.menu.exists())

    def test_failed_activation_and_tampering(self):
        app = self.app
        first = app.run("install")
        exe = app.build / setup.GAME
        exe.write_bytes(exe.read_bytes() + b"new")
        with patch.object(app, "verify_shaders", side_effect=ValueError("injected")):
            with self.assertRaisesRegex(ValueError, "injected"):
                app.run("update")
        self.assertEqual(app.run("validate")[setup.GAME], first[setup.GAME])
        receipt = app.current / setup.RECEIPT
        doc = json.loads(receipt.read_bytes())
        doc["files"]["../../outside"] = "bad"
        receipt.write_text(json.dumps(doc))
        with self.assertRaises(ValueError):
            app.run("uninstall")
        self.assertTrue(app.root.exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)
