"""Repository-level tests for the separate study-based route. No GPU or workspace writes."""
import hashlib
import json
import math
from pathlib import Path
import tempfile
import unittest

import instances
import scene


class Reference(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        def read(path):
            rows = json.loads((scene.ROOT/path).read_bytes())
            by_id = {row["id"]:row for row in rows["objects"]}
            if len(by_id) != len(rows["objects"]):
                raise ValueError(f"Duplicate ID in {path}")
            return rows, by_id
        cls.study, cls.old = read(scene.BASE)
        cls.reference, cls.new = read(scene.REFERENCE)
        cls.route = json.loads(Path(__file__).with_name("route.json").read_bytes())

    def test_exact_cook(self):
        self.assertEqual(scene.cook(scene.ROOT), (scene.ROOT/scene.REFERENCE).read_bytes())
        self.assertEqual(self.reference["schemaVersion"], 4)
        self.assertEqual(self.reference["id"], "aurelia-study")
        self.assertLess(len(self.new), 8192)
        self.assertEqual(list(self.new)[:len(self.old)], list(self.old))

    def test_only_mesh_verges_adjusted(self):
        counts = [0, 0]
        for key, old in self.old.items():
            row = self.new[key]
            if old == row:
                continue
            self.assertEqual(old["kind"], "mesh")
            if key == "aur-erba-sen-52-32":
                self.assertEqual(old["assetId"], "env_aur_erba_4m")
                self.assertEqual(dict(old, scale=[1,.025,1]), row)
                continue
            self.assertTrue(key.startswith("box-"))
            self.assertTrue(-67 < old["position"][0] < -58)
            if old["scale"] != row["scale"]:
                self.assertEqual(dict(row, scale=old["scale"]), old)
                self.assertEqual(old["scale"][::2], row["scale"][::2])
                self.assertLess(row["scale"][1], old["scale"][1])
                counts[0] += 1
            else:
                self.assertEqual(dict(row, position=old["position"]), old)
                self.assertEqual(row["position"][:2], old["position"][:2])
                self.assertLess(abs(row["position"][2]-old["position"][2]), 2.5)
                counts[1] += 1
        self.assertEqual(counts, [105, 7])
        self.assertEqual([o for o in self.new.values() if o["kind"]=="marker"], [self.old["spawn"]])

    def test_stalls(self):
        for stand in ("agrumi","raccolta"):
            parts = {k.split("-")[-1]:v for k,v in self.new.items() if k.startswith(f"ref-{stand}-")}
            counter = parts["banco"]
            top = counter["position"][1]+counter["halfExtents"][1]
            for side in ("ovest","est"):
                pole = parts[side]
                self.assertTrue(pole["blocksMovement"] and counter["blocksMovement"])
                self.assertAlmostEqual(pole["position"][1]-pole["halfExtents"][1],0)
                self.assertAlmostEqual(pole["position"][1]+pole["halfExtents"][1],
                                       parts["telo"]["position"][1], places=5)
            for prop in ("arance","cesto","raccolto"):
                x,y,z = parts[prop]["position"]
                self.assertAlmostEqual(y,top)
                self.assertLess(abs(x-counter["position"][0]),counter["halfExtents"][0])
                self.assertLess(abs(z-counter["position"][2]),counter["halfExtents"][2])

    def test_linked_bodies(self):
        owners = [k for k in self.new if k.startswith("ref-") and k.endswith(".collider.1")]
        self.assertEqual(len(owners),6)
        for k in owners:
            body, visual = self.new[k], self.new[k.removesuffix(".collider.1")]
            self.assertTrue(body["blocksMovement"])
            self.assertFalse(visual["blocksMovement"])
            if k == "ref-riparo-ponte.collider.1":
                self.assertEqual(visual["assetId"], "env_aur_riparo_belvedere")
                self.assertEqual(visual["rotationDegrees"], [0,0,0])
                self.assertEqual(visual["scale"], [.74,.8,.8])
                self.assertEqual(body["position"], [-94.1,.5656,-40])
                # The stone core in riparo.py sits 8 cm behind the mesh origin.
                self.assertEqual(body["position"][0], visual["position"][0])
                self.assertAlmostEqual(body["position"][2], visual["position"][2]-.08*visual["scale"][2])
                for half, scale, unit in zip(body["halfExtents"], visual["scale"], (1.22,.707,.43)):
                    self.assertAlmostEqual(half, scale*unit)
            else:
                self.assertEqual(body["position"][::2],visual["position"][::2])
            self.assertLess(abs(body["position"][1]-body["halfExtents"][1]-visual["position"][1]),.008)
            self.assertNotIn("textureAssetId",body)

    def test_ponte_verge(self):
        mat = self.new["aur-erba-sen-52-32"]
        self.assertGreater(mat["scale"][1], 0)
        self.assertLess(mat["position"][1]+.349*mat["scale"][1], .0312)

    def test_continuous_route(self):
        points = self.route
        self.assertEqual(len({o["name"] for o in points}),47)
        self.assertEqual((points[0]["name"],points[-1]["name"]), ("Mercato","Lago"))
        for current, following in zip(points,points[1:]):
            self.assertEqual(set(current),set("name x y z yaw pitch".split()))
            self.assertLess(abs(current["yaw"]-following["yaw"]),90)
            self.assertLessEqual(abs(current["y"]-following["y"]),.361)
            self.assertTrue(0 < math.hypot(current["x"]-following["x"], current["z"]-following["z"]) < 13)

    def test_external_load_cases(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            spec = instances.generate(scene.ROOT, out)
            self.assertEqual(spec["meshPrefix"],sum(o["kind"]=="mesh" for o in self.new.values()))
            self.assertEqual([c["count"] for c in spec["cases"]],[10000,50000,100000])
            prior = b""
            for c in spec["cases"]:
                data = (out/c["file"]).read_bytes()
                self.assertTrue(data.startswith(prior))
                self.assertEqual(len(data),32*c["count"])
                self.assertEqual(c["sha256"],hashlib.sha256(data).hexdigest())
                prior = data
            assets = {o["assetId"]:i for i,o in enumerate(spec["assets"])}
            prefix = b"".join(instances.RECORD.pack(assets[o["assetId"]],*o["position"],
                              o["rotationDegrees"][1],*o["scale"])
                              for o in self.new.values() if o["kind"]=="mesh")
            self.assertTrue(prior.startswith(prefix))
            cells = set()
            for asset,x,y,z,yaw,sx,sy,sz in instances.RECORD.iter_unpack(prior[len(prefix):]):
                self.assertIn(spec["assets"][asset]["assetId"],instances.PLANTS)
                self.assertTrue(0 < min(sx,sy,sz) and -180 <= yaw <= 180)
                cells.add((round(4*x),round(4*z)))
            self.assertEqual(len(cells),100000-spec["meshPrefix"])


if __name__ == "__main__":
    unittest.main()
