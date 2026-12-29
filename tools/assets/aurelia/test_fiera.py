"""Standard library tests on either actual map, with or without the optional stands."""
import json
from pathlib import Path
import unittest

from verify import verify_mesh
from verify_fiera import check_scene, verify_fiera
from fiera import ROOFS


class FieraTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root/"configs/assets/nemisis_assets.json").read_bytes())["assets"]
        world = json.loads((cls.root/"configs/maps/aurelia-study.world.json").read_bytes())
        cls.catalog = {r["id"]: r for r in rows}
        cls.objects = world["objects"]

    def test_delivery(self):
        verify_fiera(self.root, self.objects, self.catalog, verify_mesh)

    def test_no_decoration_without_roof(self):
        roof = next(o for o in self.objects if o.get("assetId") in ROOFS)
        with self.assertRaisesRegex(ValueError, "orphan"):
            check_scene([o for o in self.objects if o != roof])

    def test_shifted_cover(self):
        case = next(o for o in self.objects if o["name"] == "Market movable cover")
        x, y, z = case["position"]
        with self.assertRaisesRegex(ValueError, "placement"):
            check_scene([dict(o, position=[x+.15, y, z]) if o == case else o for o in self.objects])

    def test_double_collision(self):
        with self.assertRaisesRegex(ValueError, "placement"):
            check_scene([dict(o, blocksMovement=True) if o["id"] == "fiera-osteria" else o
                         for o in self.objects])


if __name__ == "__main__":
    unittest.main()
