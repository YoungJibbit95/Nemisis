"""Offline regressions for Approdo, using the shipped world, catalog and pond."""
import json
from pathlib import Path
import unittest

import approdo
from verify_approdo import intersections, verify_approdo, verify_mesh, verify_support
from verify_giardino import parse_glb
from verify_riva import stream


class ApprodoTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root/"configs/assets/nemisis_assets.json").read_bytes())["assets"]
        world = json.loads((cls.root/"configs/maps/aurelia-study.world.json").read_bytes())
        cls.catalog = {r["id"]: r for r in rows}
        cls.scene = {o["id"]: o for o in world["objects"]}
        cls.gravel = verify_mesh(cls.root, approdo.BANK, cls.catalog)

    def test_delivery(self):
        verify_approdo(self.root, self.scene.values(), self.catalog)

    def test_requires_matching_rock_core(self):
        scene = self.scene.copy()
        del scene["approdo-levante-core"]
        with self.assertRaisesRegex(ValueError, "missing"):
            verify_approdo(self.root, scene.values(), self.catalog)
        key = "approdo-levante"
        rock = verify_mesh(self.root, approdo.CAP, self.catalog)
        moved = dict(self.scene[key], position=[-125.63, .3, -39.4])
        with self.assertRaisesRegex(ValueError, "exposed rock footing"):
            verify_support(moved, self.scene[key+"-core"], rock)

    def test_raised_trail_at_far_lod(self):
        pos, lods = self.gravel
        raised = [(x, y+.01, z) for x, y, z in pos]
        key = "approdo-greto"
        with self.assertRaisesRegex(ValueError, "tread offset"):
            verify_support(self.scene[key], self.scene[key+"-core"], (raised, [lods[-1]]))

    def test_shore_sinks_into_pond(self):
        pond = self.scene["aur-lago"]
        spec, views = parse_glb((self.root/self.catalog[pond["assetId"]]["cooked"]).read_bytes())
        entry = spec["meshes"][0]["primitives"][0]
        pool = stream(spec, views, entry["attributes"]["POSITION"], "3f")
        indices = [i for i, in stream(spec, views, entry["indices"], "H")]
        x, y, z = pond["position"]
        gx, gy, gz = self.scene["approdo-greto"]["position"]
        water = [(x+u-gx, y+v-gy, z+w-gz) for u, v, w in pool]
        pos, lods = self.gravel
        # Probe the continuous sheet under the shingle, excluding loose stones.
        for level, ids in enumerate(lods):
            sheet = [i for i in ids if i < 17*33]
            for u, edge in ((0, 4.25), (.78, 3.72), (1.54, 3.24)):
                with self.subTest(level=level, x=u):
                    self.assertGreater(max(intersections(pos, sheet, u, edge-.12)), .04)
                    v = edge+.44
                    pool_y = max(intersections(water, indices, u, v))
                    self.assertLess(max(intersections(pos, sheet, u, v)), pool_y)


if __name__ == "__main__":
    unittest.main()
