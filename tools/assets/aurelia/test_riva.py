"""Offline geometry regressions for the Riva shoreline and bridge lookout."""
import copy
import json
from pathlib import Path
import struct
import unittest

from riva import NAME, POND, cook
from verify_citrus import table_support
from verify_giardino import parse_glb
from verify_riva import verify_bank, verify_edges, verify_riva


class RivaTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[3]
        rows = json.loads((cls.root/"configs/assets/nemisis_assets.json").read_bytes())["assets"]
        world = json.loads((cls.root/"configs/maps/aurelia-study.world.json").read_bytes())
        cls.catalog = {r["id"]: r for r in rows}
        cls.scene = {o["id"]: o for o in world["objects"]}
        cls.pond = (cls.root/cls.catalog[POND]["cooked"]).read_bytes()
        cls.data, cls.meta = cook(cls.root)

    def test_delivery_and_recook(self):
        verify_riva(self.root, self.scene.values(), self.catalog)
        verify_bank(self.data, self.meta, self.pond)

    def test_cover_does_not_replace_the_water(self):
        for obj, change in (
            ("aur-lago", {"assetId": NAME}),
            ("riva54-ghiaia", {"position": [-114, .019, -29.5]}),
            ("riva54-ghiaia", {"rotationDegrees": [0, 5, 0]}),
            ("riva54-affaccio", {"position": [-100, .25, -39.5]}),
        ):
            with self.subTest(obj=obj, change=change), self.assertRaises(ValueError):
                verify_edges({**self.scene, obj: dict(self.scene[obj], **change)}, self.root, self.catalog)

    def test_planters_in_the_street_or_air(self):
        for side in (-1, 1):
            key = f"aur-giardino-terra{side}"
            for x, y in ((-80+side*2, .021), (-80+side*2.85, .12)):
                obj = dict(self.scene[key], position=[x, y, -44.31])
                with self.subTest(key=key, x=x, y=y), self.assertRaisesRegex(ValueError, key):
                    verify_edges({**self.scene, key: obj}, self.root, self.catalog)

    def test_all_three_lods_have_upward_faces(self):
        doc, _ = parse_glb(self.data)
        primitive = doc["meshes"][0]["primitives"][0]
        for level, stream in enumerate([primitive["indices"], *primitive["extras"]["novacoreIndexLods"]]):
            data = bytearray(self.data)
            view = doc["bufferViews"][doc["accessors"][stream]["bufferView"]]
            start = 28+struct.unpack_from("<I", data, 12)[0]+view["byteOffset"]
            fmt = "<2H" if level else "<2I"
            a, b = struct.unpack_from(fmt, data, start)
            struct.pack_into(fmt, data, start, b, a)
            with self.subTest(level=level), self.assertRaisesRegex(ValueError, "reversed face"):
                verify_bank(data, self.meta, self.pond)

    def test_visual_only(self):
        catalog = copy.deepcopy(self.catalog)
        catalog[NAME]["tags"].append("collision-box")
        with self.assertRaisesRegex(ValueError, "catalog"):
            verify_riva(self.root, self.scene.values(), catalog)

    def test_citrus_table(self):
        basket = self.scene["via54-limoni"]
        table = self.scene["via54-tavolo"]
        self.assertTrue(table_support(self.root, basket, table))
        x, y, z = basket["position"]
        for dx, dy in ((.22, 0), (0, .03), (0, -.03)):
            moved = dict(basket, position=[x+dx, y+dy, z])
            self.assertFalse(table_support(self.root, moved, table))


if __name__ == "__main__":
    unittest.main()
