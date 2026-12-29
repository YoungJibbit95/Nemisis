"""Exercise the path and its collision contract without art dependencies."""
import json
from pathlib import Path
import unittest

from verify import verify_mesh
from verify_belvedere import verify_belvedere, verify_passage


class BelvedereTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
        cls.catalog = {r["id"]: r for r in rows}
        cls.scene = json.loads((cls.root / "configs/maps/aurelia-study.world.json").read_bytes())["objects"]

    def test_delivery(self):
        verify_belvedere(self.root, self.scene, self.catalog, verify_mesh)
        self.assertEqual(len(verify_passage(self.scene)), 7)

    def test_fitted_box(self):
        key = "riparo-belvedere-core"
        bare = [o for o in self.scene if o["id"] != key]
        body = next(o for o in self.scene if o["id"] == key)
        with self.assertRaises(ValueError):
            verify_passage(bare)
        for override in (dict(position=[-83, .707, 15]), dict(blocksMovement=False),
                         dict(halfExtents=[1.22, .71, .43]), dict(rotationDegrees=[0, 7, 0])):
            with self.assertRaises(ValueError):
                verify_passage(bare + [dict(body, **override)])

    def test_surface_anchor(self):
        for key in ("riparo-belvedere", "strada-belvedere", "obj-0070"):
            with self.assertRaises(ValueError):
                verify_passage([dict(o, position=[0, 0, 0]) if o["id"] == key else o for o in self.scene])
