"""Check the real cypress assets independently of the market roof layout."""

from collections import Counter
import hashlib
from itertools import combinations
import json
import math
from pathlib import Path
import struct
import unittest

from vegetation_lods import PLANTS, vegetation_paths, verify_variant
from verify import verify_mesh


ROOT = Path(__file__).resolve().parents[3]
HABITS = {"env_aur_" + plant: plant for plant in PLANTS if plant.startswith("cypress")}


def unpack_streams(data):
    length, = struct.unpack_from("<I", data, 12)
    doc = json.loads(data[20:20 + length])
    primitive, = doc["meshes"][0]["primitives"]

    def stream(ref, fmt):
        accessor = doc["accessors"][ref]
        view = doc["bufferViews"][accessor["bufferView"]]
        start = 28 + length + view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
        size = struct.calcsize(fmt)
        stride = view.get("byteStride", size)
        return [struct.unpack_from(fmt, data, start + i * stride) for i in range(accessor["count"])]

    vertices = stream(primitive["attributes"]["POSITION"], "<fff")
    levels = [primitive["indices"], *primitive["extras"]["novacoreIndexLods"]]
    return vertices, [[i for i, in stream(ref, "<H")] for ref in levels]


class CipressiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        assets = json.loads((ROOT / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
        cls.catalog = {r["id"]: r for r in assets}
        world = json.loads((ROOT / "configs/maps/aurelia-study.world.json").read_bytes())
        cls.trees = [o for o in world["objects"] if o.get("assetId") in HABITS]

    def test_adjacent_habits(self):
        self.assertEqual(Counter(t["assetId"] for t in self.trees), dict.fromkeys(HABITS, 10))
        for a, b in combinations(self.trees, 2):
            if math.dist(a["position"][::2], b["position"][::2]) <= 10:
                self.assertNotEqual(a["assetId"], b["assetId"], (a["id"], b["id"]))

    def test_cooked_placements(self):
        for key, plant in HABITS.items():
            with self.subTest(asset=key):
                record = self.catalog[key]
                near, cooked = vegetation_paths(plant)
                self.assertEqual(record["cooked"], cooked.as_posix())
                self.assertNotIn("collision-box", record["tags"])
                verify_variant(plant, ROOT / near, ROOT / cooked)
                data = (ROOT / cooked).read_bytes()
                meta = json.loads((ROOT / cooked.with_suffix(".metadata.json")).read_bytes())
                verify_mesh(data, meta, key)
                self.assertEqual(hashlib.sha256(data).hexdigest(), meta["sha256"])
                self.assertEqual(meta["near_sha256"], PLANTS[plant][0])
                self.assertEqual(record["estimated_bytes"], len(data))
                vertices, levels = unpack_streams(data)
                self.assertTrue(all(math.isfinite(x) for v in vertices for x in v))
                for indices, budget in zip(levels, (11016, 7992, 7056), strict=True):
                    self.assertLessEqual(len(indices), budget * 3)
                    used = [vertices[i] for i in set(indices)]
                    bottom, top = min(v[1] for v in used), max(v[1] for v in used)
                    self.assertAlmostEqual(top - bottom, 8.60817, places=5)
                    for tree in self.trees:
                        if tree["assetId"] == key:
                            self.assertLess(tree["position"][1] + tree["scale"][1] * bottom, 0, tree["id"])


if __name__ == "__main__":
    unittest.main()
