"""Keep Nysa Studio, Play Map and both duel roles on the same CLion preset and working tree."""
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile
import unittest
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[2]
PRESET = "playtest-vulkan"
MAP = "assets/maps/prototypes/nysa.map"
MANIFEST = "configs/assets/nemisis_assets.json"


class DevelopmentLaunch(unittest.TestCase):
    def test_bridge_and_duel_entrypoints(self):
        for workspace in ("World_Studio", "Content_Browser"):
            file = ROOT / ".idea/runConfigurations" / f"NovaCore_Aurelia_{workspace}.xml"
            config = ElementTree.parse(file).find("configuration")
            self.assertIn("Aurelia Reference", config.get("name", ""))
            self.assertIn("--map configs/maps/aurelia-reference.world.json", config.get("PROGRAM_PARAMS", ""))
        studio = (ROOT / "Launch/Aurelia - Bridge Studio.cmd").read_text()
        self.assertIn("--map configs/maps/aurelia-reference.world.json", studio)
        self.assertIn("--studio-view -97 1.90 -29 -157 -9 74", studio)
        self.assertNotIn("--studio-layout", studio)
        duel = (ROOT / "Launch/Aurelia - Duel.cmd").read_text()
        for option in ("--both", "--cpu", "--play", "aurelia_duel.py"):
            self.assertIn(option, duel)

    def config(self, name, target, binary, *, singleton=None):
        file = ROOT / ".idea/runConfigurations" / (name + ".xml")
        config = ElementTree.parse(file).find("configuration")
        self.assertIsNotNone(config)
        self.assertEqual(config.get("WORKING_DIR"), "file://$PROJECT_DIR$")
        self.assertEqual(config.get("CONFIG_NAME"), PRESET)
        self.assertEqual(config.get("TARGET_NAME"), target)
        self.assertEqual(config.get("RUN_TARGET_NAME"), binary)
        if singleton is not None:
            self.assertEqual(config.get("singleton"), "true" if singleton else "false")
        self.assertIsNotNone(config.find("method/option[@enabled='true']"))
        return shlex.split(config.get("PROGRAM_PARAMS", ""))

    def test_relief_study_uses_authoring_workspace(self):
        scene = "configs/maps/aurelia-relief-study.world.json"
        self.assertTrue((ROOT / scene).is_file())
        studio = self.config("NovaCore_Aurelia_Relief_Studio", "nemisis_studio_dev", "novacore_world_editor")
        self.assertEqual(studio, ["--studio-ui", "--workspace", "world", "--project-root", ".",
                                  "--map", scene, "--asset-manifest", MANIFEST,
                                  "--studio-layout", f"build/{PRESET}/NovaCore_Aurelia_Relief_Studio.ini"])

    def test_aurelia_reference_uses_authored_world(self):
        scene = "configs/maps/aurelia-reference.world.json"
        self.assertTrue((ROOT / scene).is_file())
        play = self.config("Nemisis_Aurelia_Playtest", "nemisis_latest_dev", "nemisis_game")
        self.assertEqual(play, ["--map", scene])
        studio = self.config("NovaCore_Aurelia_World_Studio", "nemisis_studio_dev", "novacore_world_editor")
        self.assertEqual(studio, ["--studio-ui", "--workspace", "world", "--project-root", ".",
                                  "--map", scene, "--asset-manifest", MANIFEST,
                                  "--game", f"build/{PRESET}/nemisis_game.exe",
                                  "--studio-layout", f"build/{PRESET}/NovaCore_Aurelia_World_Studio.ini"])

    def test_release_shortcuts_match_clion(self):
        for label, name, editor, extra in [
                ("NovaCore - Studio", "NovaCore_World_Editor", True, "--studio-probe --studio-smoke"),
                ("Aurelia - Playtest", "Nemisis_Aurelia_Playtest", False, "--vulkan-smoke"),
                ("Aurelia - Main Menu", "Nemisis_Main_Menu_Release", False, "--menu-flow-smoke-test"),
                ("Aurelia - World Studio", "NovaCore_Aurelia_World_Studio", True, "--studio-probe --studio-smoke"),
                ("Aurelia - Content Browser", "NovaCore_Aurelia_Content_Browser", True, "--studio-probe --studio-smoke")]:
            with self.subTest(label=label):
                binary = "novacore_world_editor" if editor else "nemisis_game"
                target = "nemisis_studio_dev" if editor else "nemisis_latest_dev"
                args = self.config(name, target, binary)
                app = f"build/{PRESET}/" + ("Novacore-Engine/" if editor else "") + binary + ".exe"
                script = (ROOT / "Launch" / f"{label}.cmd").read_text(encoding="utf-8").splitlines()
                self.assertIn('pushd "%~dp0.." || exit /b 2', script)
                self.assertIn(f'set "app={app}"', script)
                self.assertIn('"%app%" ' + " ".join(args) + " %probe%", script)
                self.assertIn(f'if /i "%~1"=="-Probe" set "probe={extra}"', script)
                if label == "NovaCore - Studio":
                    self.assertTrue((ROOT / "configs/maps/nysa-sample-bay.world.json").is_file())
                    self.assertEqual(args[args.index("--studio-layout") + 1], f"build/{PRESET}/{name}.ini")
                    self.assertIn('if not exist "build/playtest-vulkan/nemisis_game.exe" goto missing', script)
                if label == "Aurelia - Main Menu":
                    self.assertEqual(args, ["--game"])
                if label == "Aurelia - Content Browser":
                    self.assertEqual(args[args.index("--workspace") + 1], "content")
                    self.assertEqual(args[args.index("--map") + 1], "configs/maps/aurelia-reference.world.json")
                    self.assertEqual(args[args.index("--asset-manifest") + 1], MANIFEST)
                    self.assertEqual(args[args.index("--game") + 1], f"build/{PRESET}/nemisis_game.exe")
                    self.assertTrue(args[args.index("--studio-layout") + 1].endswith(name + ".ini"))

    def test_first_person_workspace_uses_the_cooked_checkout_rig(self):
        args = self.config("NovaCore_First_Person_Studio", "nemisis_first_person_dev", "novacore_world_editor")
        self.assertEqual(args[args.index("--workspace") + 1], "animation")
        self.assertEqual(args[args.index("--asset-manifest") + 1], "build/studio-fpv46/assets.json")
        self.assertEqual(args[args.index("--game") + 1], f"build/{PRESET}/nemisis_game.exe")
        script = (ROOT / "Launch/NovaCore - First Person.cmd").read_text(encoding="utf-8").splitlines()
        self.assertIn(f'set "app=build/{PRESET}/Novacore-Engine/novacore_world_editor.exe"', script)
        self.assertIn('if /i "%~1"=="-Probe" set "probe=--studio-probe --studio-smoke"', script)
        launch = '"%app%" ' + " ".join(args) + " %probe%"
        prepare = r'"%studioPy%" -3 -I -B tools\studio_first_person.py'
        self.assertLess(script.index(prepare), script.index(launch))
        for label in ("Aurelia - Content Browser", "Aurelia - World Studio", "NovaCore - Studio",
                      "NovaCore - First Person"):
            text = (ROOT / "Launch" / (label + ".cmd")).read_text(encoding="utf-8")
            self.assertIn(r'set "studioPy=%SystemRoot%\py.exe"', text)
            self.assertIn(prepare, text)

    @unittest.skipUnless(os.name == "nt" and (Path(os.getenv("SystemRoot", "")) / "py.exe").is_file(),
                         "Requires the Windows system Python launcher")
    def test_long_path_reaches_first_person_preparation_without_opening_a_window(self):
        # cmd.exe may drop an inherited PATH longer than 8191 characters.
        with tempfile.TemporaryDirectory(prefix="Studio First Person ") as folder:
            root = Path(folder)
            script = Path("Launch/NovaCore - First Person.cmd")
            (root / "Launch").mkdir()
            shutil.copyfile(ROOT / script, root / script)
            for name in ("nemisis_game.exe", "Novacore-Engine/novacore_world_editor.exe"):
                stub = root / "build" / PRESET / name
                stub.parent.mkdir(exist_ok=True, parents=True)
                stub.touch()
            (root / "tools").mkdir()
            (root / "tools/studio_first_person.py").write_text(
                'print("catalog regression fixture")\nraise SystemExit(1)\n', encoding="utf-8")
            result = subprocess.run([os.environ["ComSpec"], "/d", "/c", "call", script.name, "-Probe"],
                                    cwd=root / "Launch", env=dict(os.environ, PATH="C:\\unused;" * 920),
                                    capture_output=True, timeout=30, creationflags=subprocess.CREATE_NO_WINDOW)
            self.assertEqual(result.returncode, 3, result.stderr)
            self.assertIn(b"catalog regression fixture", result.stdout)

    def test_native_profile(self):
        presets = json.loads((ROOT / "CMakePresets.json").read_bytes())
        release = next(p for p in presets["configurePresets"] if p["name"] == PRESET)
        self.assertEqual(release["binaryDir"].replace("${presetName}", PRESET), "${sourceDir}/build/" + PRESET)
        self.assertEqual(release["generator"], "Ninja")
        options = release["cacheVariables"]
        self.assertEqual(options["CMAKE_BUILD_TYPE"], "Release")
        for key in ("NEMISIS_LATEST_DEV_PROFILE", "NOVACORE_BUILD_WORLD_EDITOR",
                    "NOVACORE_EDITOR_IMGUI", "NOVACORE_REQUIRE_EDITOR_NATIVE",
                    "NEMISIS_BUILD_PROJECT_FPS_CANDIDATE", "NOVACORE_ENABLE_SDL3", "NOVACORE_ENABLE_VULKAN"):
            self.assertEqual(options.get(key), "ON", key)

    def test_aurelia_benchmark(self):
        args = self.config("Nemisis_Aurelia_Benchmark", "nemisis_desktop", "nemisis_desktop")
        self.assertEqual(args, ["--benchmark"])
        script = (ROOT / "Launch/Aurelia - Benchmark.cmd").read_text(encoding="utf-8")
        self.assertIn('set "mode=--benchmark"', script)
        self.assertIn('set "mode=--benchmark-check"', script)
        self.assertIn(r'"build\playtest-vulkan\nemisis_desktop.exe" %mode%', script)

    def test_aurelia_practice(self):
        args = self.config("Nemisis_Aurelia_Practice", "nemisis_desktop", "nemisis_desktop")
        self.assertEqual(args, ["--practice"])
        script = (ROOT / "Launch/Aurelia - 2v2.cmd").read_text(encoding="utf-8")
        self.assertIn('set "mode=--practice"', script)
        self.assertIn('set "mode=--practice-check"', script)
        self.assertIn(r'"build\playtest-vulkan\nemisis_desktop.exe" %mode%', script)

    def test_aurelia_squads(self):
        args = self.config("Nemisis_Aurelia_Squads", "nemisis_desktop", "nemisis_desktop")
        self.assertEqual(args, ["--practice-6v6"])
        script = (ROOT / "Launch/Aurelia - 6v6.cmd").read_text(encoding="utf-8")
        self.assertIn('set "mode=--practice-6v6"', script)
        self.assertIn('set "mode=--practice-6v6-check"', script)

    def test_aurelia_quality_preview(self):
        args = self.config("Nemisis_Aurelia_Quality_Preview", "nemisis_latest_dev", "nemisis_game")
        self.assertEqual(args, ["--map", "configs/maps/aurelia-reference.world.json", "--quality-preview"])
        script = (ROOT / "Launch/Aurelia - Quality Preview.cmd").read_text(encoding="utf-8")
        self.assertIn('"%app%" ' + " ".join(args) + " %probe%", script)
        self.assertIn('if /i "%~1"=="-Probe" set "probe=--vulkan-smoke"', script)

    def test_nysa_local_duel(self):
        server = self.config("Nemisis_Nysa_3_Duel_Server", "nemisis_server_dev",
                             "nemisis_match_server", singleton=True)
        client = self.config("Nemisis_Nysa_3_Duel_Client", "nemisis_latest_dev",
                             "nemisis_game", singleton=False)
        self.assertEqual(server, ["--bind=127.0.0.1", "--match-server=27015", "--round=nysa,duel,1,10,180"])
        self.assertEqual(client, ["--join-local=27015"])
        layout = (ROOT / "assets/maps/multiplayer/nysa.match").read_text(encoding="utf-8")
        self.assertIn("mode duel 1", layout.splitlines())

    def test_nysa_playtest_and_studio(self):
        self.assertTrue((ROOT / MAP).is_file())
        self.assertTrue((ROOT / MANIFEST).is_file())
        run = self.config("Nemisis_Nysa_3_Playtest", "nemisis_latest_dev", "nemisis_game")
        self.assertEqual(run, ["--map", MAP])
        for file, workspace, scene in (
            ("NovaCore_Nysa_3_World_Studio", "world", MAP),
            ("NovaCore_Content_Browser", "content", MAP),
            ("NovaCore_World_Editor", "world", "configs/maps/nysa-sample-bay.world.json"),
        ):
            with self.subTest(file=file):
                args = self.config(file, "nemisis_studio_dev", "novacore_world_editor")
                self.assertIn("--studio-ui", args)
                for flag, value in (("--workspace", workspace), ("--project-root", "."),
                                    ("--asset-manifest", MANIFEST), ("--map", scene),
                                    ("--game", f"build/{PRESET}/nemisis_game.exe")):
                    self.assertEqual(args.count(flag), 1)
                    self.assertEqual(args[args.index(flag) + 1], value)


if __name__ == "__main__":
    unittest.main()
