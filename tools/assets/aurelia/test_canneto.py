"""Validate the shipped shoreline, spur, atlas and its ties to the park."""
from hashlib import sha256
import json
import math
from pathlib import Path
import unittest

from canneto import NAME, ANCHOR_ID, PINS, SCRIPT
from canneto_geometry import ANCHOR, ANGLE, SCALE, D, N, WIDTH, spur_mask
from verify import verify_mesh
from verify_approdo import intersections
from verify_citrus import image_size
from verify_erba import box_masks
from verify_giardino import KIT, parse_glb, check_triangles
from verify_riva import stream
from world_precision import same_vector

ROOT = Path(__file__).resolve().parents[3]


class CannetoTests(unittest.TestCase):
    def test_asset(self):
        world = json.loads((ROOT/"configs/maps/aurelia-study.world.json").read_bytes())["objects"]
        catalog = json.loads((ROOT/"configs/assets/nemisis_assets.json").read_bytes())["assets"]
        row, = [r for r in catalog if r["id"] == NAME]
        o, = [o for o in world if o.get("assetId") == NAME]
        self.assertEqual(o["id"], ANCHOR_ID)
        self.assertTrue(same_vector(o["position"], ANCHOR))
        self.assertEqual(o["rotationDegrees"], [0, ANGLE, 0])
        self.assertTrue(same_vector(o["scale"], SCALE))
        self.assertFalse(o.get("blocksMovement"))
        self.assertNotIn("collision-box",row["tags"])
        self.assertEqual(box_masks([o]), [spur_mask()])
        self.assertEqual(row["source"], SCRIPT)
        data = (ROOT/row["cooked"]).read_bytes()
        meta = json.loads((ROOT/row["cooked"]).with_suffix(".metadata.json").read_bytes())
        self.assertEqual(meta["sha256"], sha256(data).hexdigest())
        self.assertEqual(meta["export"], row["cooked"])
        self.assertEqual(meta["id"], NAME)
        self.assertEqual(len(data), row["estimated_bytes"])
        self.assertEqual(meta["input_sha256"], PINS)
        credits = []
        for k,digest in PINS.items():
            f = ROOT/KIT/(k+".glb")
            self.assertEqual(sha256(f.read_bytes()).hexdigest(), digest)
            if "selva" in k:
                credit = json.loads(f.with_suffix(".metadata.json").read_bytes())["attribution"]
                self.assertEqual(credit["license"], "CC0-1.0")
                credits.append(credit)
        self.assertEqual(meta["attribution"], credits)
        verify_mesh(data, meta, NAME)
        doc, views = parse_glb(data)
        for img, size in zip(doc["images"],meta["texture_sizes"],strict=True):
            self.assertEqual(image_size(bytes(views[img["bufferView"]]),img["mimeType"]),tuple(size))
        p, = doc["meshes"][0]["primitives"]
        attrs = p["attributes"]
        coords = stream(doc, views, attrs["POSITION"], "3f")
        normal = stream(doc, views, attrs["NORMAL"], "3f")
        tangent = stream(doc, views, attrs["TANGENT"], "4f")
        uv = stream(doc, views, attrs["TEXCOORD_0"], "2f")
        for a,b,n,t in zip(coords,uv,normal,tangent,strict=True):
            self.assertTrue(all(map(math.isfinite, a)))
            self.assertTrue(all(0 <= u <= 1 for u in b))
            self.assertLess(abs(math.hypot(*n)-1), 1e-5)
            self.assertLess(abs(math.hypot(*t[:3])-1), 1e-5)
            self.assertLess(abs(sum(x*y for x,y in zip(n,t))),1e-5)
        for index,budget in zip([p["indices"], *p["extras"]["novacoreIndexLods"]],
                                (40000,14000,2500),strict=True):
            ids = [x for x, in stream(doc, views, index, "H")]
            self.assertLess(len(ids)//3,budget)
            check_triangles(coords,normal,ids,NAME)

    def test_spur_and_waterline(self):
        path = ROOT/KIT/(NAME+".glb")
        doc,views = parse_glb(path.read_bytes())
        p, = doc["meshes"][0]["primitives"]
        pts = stream(doc,views,p["attributes"]["POSITION"],"3f")
        points = [(x+ANCHOR[0],y+ANCHOR[1],z+ANCHOR[2]) for x,y,z in pts]
        for i in range(10,N-9):
            section = points[i*len(D):(i+1)*len(D)]
            self.assertAlmostEqual(section[0][0], points[0][0]+i*WIDTH/N, places=4)
            self.assertLess(section[0][1],.019)
            self.assertLess(section[-1][1],.022)
            self.assertGreater(section[5][1],.05)
            self.assertTrue(all(b[2]<a[2] for a,b in zip(section,section[1:])))
        # Require a full shoulder on both sides of the actual footway.
        start = (N+1)*len(D)
        x,z,w,d,_,_ = spur_mask()
        for j in range(49):
            row = points[start+25*j:start+25*(j+1)]
            if abs(row[12][2]-z)<d:
                self.assertLess(row[0][0],x-.85)
                self.assertGreater(row[-1][0],x+.85)
        # The toe of the path returns under the upper bank. Measure the top
        # of both indexed surfaces, including their overlap, on every tier.
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        ends = meta["end_offsets_vertices_and_triangles"][1]
        for i,k in enumerate([p["indices"], *p["extras"]["novacoreIndexLods"]]):
            ids = [v for v, in stream(doc,views,k,"H")][:3*ends[i+1]]
            for dx in (-.26,0,.26):
                for j in range(32):
                    height = max(intersections(points,ids,x+dx,-43.27+j*.105))
                    self.assertTrue(.022 < height < .075)


if __name__=="__main__":
    unittest.main()
