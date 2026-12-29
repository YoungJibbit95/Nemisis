"""Fornace integration on the shipped map and catalog, without art tools."""
import json
from pathlib import Path
import unittest

from verify import verify_mesh
from verify_fornace import verify_court, verify_fornace


class FornaceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
        cls.catalog = {r["id"]: r for r in rows}
        cls.scene = json.loads((cls.root / "configs/maps/aurelia-study.world.json").read_bytes())["objects"]

    def test_delivery(self):
        verify_fornace(self.root, self.scene, self.catalog, verify_mesh)

    def test_each_stair_bears_weight(self):
        for side in ("e", "w"):
            for i in range(1, 19):
                step = f"fornace-scala-{side}-{i:02}"
                with self.subTest(step=step), self.assertRaises(ValueError):
                    verify_court([o for o in self.scene if o["id"] != step])

    def test_reject_detached_parts(self):
        for key in ("vic-fornace", "vic-fornace-core", "fornace-loggia", "fornace-parapetto",
                    "ceramica-bottega", "ceramica-banco-core", "ceramica-loggia-core"):
            moved = []
            for item in self.scene:
                if item["id"] == key:
                    x, y, z = item["position"]
                    item = dict(item, position=[x, y+.01, z])
                moved.append(item)
            with self.subTest(key=key), self.assertRaises(ValueError):
                verify_court(moved)

    def test_reject_invisible_path(self):
        for change in (dict(blocksMovement=False), dict(textureAssetId=""), dict(rotationDegrees=[0, 90, 0])):
            with self.assertRaises(ValueError):
                verify_court([dict(o, **change) if o["id"] == "fornace-scala-e-10" else o for o in self.scene])
