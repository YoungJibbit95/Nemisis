"""Validate the shipped Portici assets and the walk openings without a cooker."""
from hashlib import sha256
import json
from pathlib import Path
import unittest

from portici import BLOCKS, BAYS, BORDERS, POTS, PREFIX, SCRIPT
from verify import verify_mesh
from verify_giardino import KIT, parse_glb, check_triangles
from verify_riva import stream

ROOT = Path(__file__).resolve().parents[3]
MODELS = BLOCKS + BAYS + BORDERS + POTS


class PorticiTests(unittest.TestCase):
    def test_assets_and_openings(self):
        rows = json.loads((ROOT / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
        catalog = {r["id"]: r for r in rows}
        for part in MODELS:
            with self.subTest(model=part):
                key = PREFIX+part
                row = catalog[key]
                file = ROOT/KIT/(key+".glb")
                data = file.read_bytes()
                meta = json.loads(file.with_suffix(".metadata.json").read_bytes())
                self.assertEqual(row["cooked"], file.relative_to(ROOT).as_posix())
                self.assertEqual(meta["export"], row["cooked"])
                self.assertEqual(meta["id"], key)
                self.assertEqual(row["source"], SCRIPT)
                self.assertEqual(row["estimated_bytes"], len(data))
                self.assertNotIn("collision-box", row["tags"])
                self.assertEqual(meta["sha256"], sha256(data).hexdigest())
                verify_mesh(data, meta, key)
                doc, views = parse_glb(data)
                p, = doc["meshes"][0]["primitives"]
                a = p["attributes"]
                points = stream(doc, views, a["POSITION"], "3f")
                normals = stream(doc, views, a["NORMAL"], "3f")
                levels = [p["indices"], *p["extras"]["novacoreIndexLods"]]
                self.assertEqual(len(levels), 3)
                counts = []
                for level in levels:
                    indices = [i for i, in stream(doc, views, level, "H")]
                    check_triangles(points, normals, indices, key)
                    counts.append(len(indices)//3)
                    if part in ("ottica", "stampa"):
                        for i in range(0, len(indices), 3):
                            x, y, z = zip(*(points[n] for n in indices[i:i+3]))
                            self.assertTrue(min(y) >= 2.64 or min(x) >= 1.85 or max(x) <= -1.85,
                                            f"{key} obstructed arcade {i//3}")
                    if part in POTS:
                        self.assertEqual(min(points[i][1] for i in indices), 0)
                        self.assertLess(max(points[i][1] for i in indices), 1.56)
                self.assertEqual(counts, meta["index_lod_triangles"])
                self.assertTrue(counts[0] > counts[1] > counts[2] > 0)

    def test_scene(self):
        world = json.loads((ROOT/"configs/maps/aurelia-study.world.json").read_bytes())["objects"]
        placed = [o for o in world if o.get("assetId", "").startswith(PREFIX)]
        self.assertEqual({o["assetId"] for o in placed}, {PREFIX+s for s in MODELS})
        self.assertFalse(any(o.get("blocksMovement") for o in placed))
        for part, x, z in (("stampa",-25,-43), ("ottica",18,-43), ("fondaco",2,-39)):
            obj, = [o for o in placed if o["assetId"] == PREFIX+part]
            self.assertEqual(obj["position"], [x,0,z])
            self.assertEqual(obj["scale"], [1,1,1])
            self.assertEqual(obj["rotationDegrees"], [0,0,0])
        pots = [o for o in placed if o["assetId"] in {PREFIX+p for p in POTS}]
        decks = [o for o in world if o["name"] == "Palazzo | Juliet balcony"]
        self.assertEqual(len(pots), 12)
        for pot in pots:
            x,y,z = pot["position"]
            self.assertTrue(any(abs(y-b-.09)<.001 and abs(z-c)<.001 and abs(x-a-1)<.001
                                for a,b,c in (o["position"] for o in decks)), pot["id"])


if __name__ == "__main__":
    unittest.main()
