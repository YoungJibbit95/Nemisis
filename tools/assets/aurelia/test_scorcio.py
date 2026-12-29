"""Run with the shipped R56 world and Python standard library."""
import json
from pathlib import Path
import unittest

from verify_scorcio import check_path, verify_scorcio


class ScorcioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root/"configs/assets/nemisis_assets.json").read_bytes())["assets"]
        world = json.loads((cls.root/"configs/maps/aurelia-study.world.json").read_bytes())
        cls.catalog = {r["id"]: r for r in rows}
        cls.scene = {o["id"]: o for o in world["objects"]}

    def test_delivery(self):
        verify_scorcio(self.root, self.scene.values(), self.catalog)

    def test_missing_low_wall_and_shifted_standing_cover(self):
        scene = self.scene.copy()
        del scene["scorcio-muretto-core"]
        with self.assertRaisesRegex(ValueError, "missing"):
            verify_scorcio(self.root, scene.values(), self.catalog)
        key = "scorcio-pilastro-core"
        scene = self.scene.copy()
        scene[key] = dict(scene[key], position=[-131.9, 1.1, -47.55])
        with self.assertRaisesRegex(ValueError, "position"):
            verify_scorcio(self.root, scene.values(), self.catalog)

    def test_track_sinks_into_park(self):
        with self.assertRaisesRegex(ValueError, "trail gap"):
            check_path(lambda x, z: .020 if 3 < x < 3.5 else .036)


if __name__ == "__main__":
    unittest.main()
