"""Check the Iris cook against the actual ready asset, including its ADS aperture."""

import copy
import hashlib
import json
import math
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/assets"))
import functools
import operator

import project_iris as iris
from asset_readiness_check import gltf_node_local_matrix, mat4_multiply
from cook_project_fps_candidate import values
from cook_project_rifle_ready import ROOT, encode, read

CANDIDATE = Path(sys.argv.pop(1))
SOURCE = (
    Path(sys.argv.pop(1))
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-")
    else (ROOT / "assets/generated/iris/prop_iris_holographic_sight_finish.glb")
)


def nodes_and_world(doc):
    nodes = doc["nodes"]
    parents = {
        child: i for i, node in enumerate(nodes) for child in node.get("children", [])
    }

    def world(index):
        local = gltf_node_local_matrix(nodes[index])
        return (
            mat4_multiply(world(parents[index]), local) if index in parents else local
        )

    return {node["name"]: (node, world(i)) for i, node in enumerate(nodes)}


def triangles(doc, binary, node, world):
    for primitive in doc["meshes"][node["mesh"]]["primitives"]:
        indices = [i for (i,) in values(doc, binary, primitive["indices"])]
        points = [
            iris.transform_point(world, p)
            for p in values(doc, binary, primitive["attributes"]["POSITION"])
        ]
        name = doc["materials"][primitive["material"]]["name"]
        yield name, points, indices


def aperture_hits(doc, binary, samples):
    nodes = nodes_and_world(doc)
    _, aim = nodes[iris.ADS_SOCKET]
    origin = [row[3] for row in aim[:3]]
    basis = list(zip(*aim))[:3]
    hit_names = {sample: set() for sample in samples}
    # Match the first-person ready presentation's 0.14 m eye relief. Project
    # sample rays through the emitter plane, including the complete red ring.
    for node, world in nodes.values():
        if "mesh" not in node:
            continue
        for material, positions, indices in triangles(doc, binary, node, world):
            projected = []
            for point in positions:
                delta = [p - o for p, o in zip(point, origin)]
                x, y, z = [sum(a * b for a, b in zip(axis, delta)) for axis in basis]
                depth = z + 0.14
                projected.append(
                    (x * 0.14 / depth, y * 0.14 / depth) if depth > 0.01 else None
                )
            for i, j, k in zip(indices[::3], indices[1::3], indices[2::3]):
                a, b, c = projected[i], projected[j], projected[k]
                if None in (a, b, c):
                    continue
                ux, uy = b[0] - a[0], b[1] - a[1]
                vx, vy = c[0] - a[0], c[1] - a[1]
                det = ux * vy - uy * vx
                if abs(det) < 1e-12:
                    continue
                for sample in samples:
                    qx, qy = sample[0] - a[0], sample[1] - a[1]
                    s, t = (qx * vy - qy * vx) / det, (ux * qy - uy * qx) / det
                    if s >= 0 and t >= 0 and s + t <= 1:
                        hit_names[sample].add(material)
    return hit_names


class IrisCookTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original, cls.original_bin = read(CANDIDATE / "rifle_ready.glb")
        cls.doc, cls.binary = copy.deepcopy(cls.original), cls.original_bin.copy()
        cls.metadata = iris.add_iris(cls.doc, cls.binary, SOURCE)

    def test_active_manifest_and_attribution(self):
        manifest = json.loads((CANDIDATE / "ready_assets.json").read_bytes())
        metadata = json.loads((CANDIDATE / "iris_ready.metadata.json").read_bytes())
        active = [row for row in manifest["assets"] if row["id"] == metadata["id"]]
        self.assertEqual(len(active), 1)
        self.assertEqual(active[0]["cooked"], "project-fps-candidate/iris_ready.glb")
        self.assertEqual(metadata["export"], active[0]["cooked"])
        self.assertEqual(metadata["visual"], self.metadata)
        self.assertEqual(
            (CANDIDATE / "iris_ready.glb").read_bytes(), encode(self.doc, self.binary)
        )
        self.assertIn(
            "CC BY 4.0", (ROOT / metadata["credits"]).read_text(encoding="utf-8")
        )
        credit = self.doc["asset"]["extras"]["iris"]
        self.assertEqual(credit["author"], "vinish.dev")
        self.assertEqual(credit["licenseUrl"], metadata["license_url"])
        self.assertTrue(credit["changes"])
        self.assertEqual(metadata["modifications"], credit["changes"])

    def test_editor_props_and_sources(self):
        rows = json.loads((ROOT / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
        props = {p["id"]: p for p in rows if p["id"].startswith("prop_iris_")}
        self.assertEqual(
            set(props),
            {
                "prop_iris_holographic_sight",
                "prop_iris_vertical_foregrip",
                "prop_iris_rifle_suppressor",
            },
        )
        for key, row in props.items():
            src = ROOT / row["source"]
            original = json.loads(src.with_suffix(".metadata.json").read_bytes())
            self.assertEqual(
                hashlib.sha256(src.read_bytes()).hexdigest(), original["sha256"]
            )
            cooked = ROOT / row["cooked"]
            data = cooked.read_bytes()
            meta = json.loads(cooked.with_suffix(".metadata.json").read_bytes())
            self.assertEqual(meta["source_sha256"], original["sha256"])
            self.assertEqual(meta["source"], row["source"])
            self.assertTrue(meta["modifications"])
            self.assertEqual(meta["attribution"], original["attribution"])
            self.assertEqual(meta["id"], key)
            self.assertEqual(len(data), row["estimated_bytes"])
            self.assertEqual(hashlib.sha256(data).hexdigest(), meta["sha256"])
            self.assertEqual(meta["export"], row["cooked"])
            self.assertEqual(meta["license"], "CC BY 4.0")
            self.assertIn("category:Equipment/First person", row["tags"])

    def test_art_only_variant_and_deterministic_cook(self):
        self.assertEqual(self.binary[: len(self.original_bin)], self.original_bin)
        old, new = nodes_and_world(self.original), nodes_and_world(self.doc)
        for name, pose in old.items():
            if (
                name.startswith("socket_") and name != iris.ADS_SOCKET
            ) or name == "Magazine":
                self.assertEqual(new[name], pose, name)
        self.assertNotEqual(new[iris.ADS_SOCKET], old[iris.ADS_SOCKET])
        magazine = new["Magazine"][0]["mesh"]
        self.assertEqual(
            self.doc["meshes"][magazine], self.original["meshes"][magazine]
        )
        self.assertEqual(self.doc["materials"][0], self.original["materials"][0])
        for field in ("images", "textures", "samplers"):
            self.assertEqual(
                self.doc[field][: len(self.original[field])], self.original[field]
            )
        self.assertEqual(self.doc.get("skins"), self.original.get("skins"))

        again, again_bin = copy.deepcopy(self.original), self.original_bin.copy()
        self.assertEqual(iris.add_iris(again, again_bin, SOURCE), self.metadata)
        self.assertEqual(
            encode(again, again_bin),
            encode(copy.deepcopy(self.doc), self.binary.copy()),
        )

    def test_optic_uses_the_cooked_pbr_maps_and_vertices(self):
        source, source_bin = iris.load_optic(SOURCE)
        original_optic = {
            source["materials"][p["material"]]["name"]: p
            for p in source["meshes"][0]["primitives"]
        }
        optic = next(m for m in self.doc["meshes"] if m["name"] == iris.OPTIC)
        referenced = set()
        for primitive in optic["primitives"]:
            material = copy.deepcopy(self.doc["materials"][primitive["material"]])
            source_primitive = original_optic[material["name"]]
            pbr = material["pbrMetallicRoughness"]
            reference = pbr["metallicRoughnessTexture"]
            for slot in (
                reference,
                pbr.get("baseColorTexture"),
                material.get("normalTexture"),
            ):
                if slot is not None:
                    slot["index"] -= len(self.original["textures"])
            self.assertEqual(reference.get("texCoord", 0), 0)
            referenced.add(reference["index"])
            if material["name"] == "Reticle_Red":
                self.assertTrue(material.pop("doubleSided"))
            self.assertEqual(
                material, source["materials"][source_primitive["material"]]
            )
            attrs = primitive["attributes"]
            uv = self.doc["accessors"][attrs["TEXCOORD_0"]]
            self.assertEqual((uv["type"], uv["componentType"]), ("VEC2", 5126))
            self.assertEqual(
                uv["count"], self.doc["accessors"][attrs["POSITION"]]["count"]
            )
            xy = values(self.doc, self.binary, attrs["TEXCOORD_0"])
            self.assertTrue(all(math.isfinite(x) and math.isfinite(y) for x, y in xy))
            indices = [
                index
                for (index,) in values(self.doc, self.binary, primitive["indices"])
            ]
            self.assertEqual(
                [(i,) for i in indices],
                values(source, source_bin, source_primitive["indices"]),
            )
            for kind in ("POSITION", "NORMAL", "TEXCOORD_0"):
                self.assertEqual(
                    values(self.doc, self.binary, attrs[kind]),
                    values(source, source_bin, source_primitive["attributes"][kind]),
                )
            # Keep measurable UV area throughout the model, including its
            # axis-aligned covers and the smaller front-facing emitter.
            uv_areas = []
            for i, j, k in zip(indices[::3], indices[1::3], indices[2::3]):
                x, y = xy[i]
                ax, ay = xy[j][0] - x, xy[j][1] - y
                bx, by = xy[k][0] - x, xy[k][1] - y
                uv_areas.append(abs(ax * by - ay * bx))
            self.assertGreater(
                sum(area > 1e-10 for area in uv_areas),
                0.95 * len(uv_areas),
                material["name"],
            )

        self.assertEqual(referenced, {1})
        self.assertEqual(len(self.doc["textures"]), len(self.original["textures"]) + 3)
        for i, original_texture in enumerate(source["textures"]):
            texture = self.doc["textures"][len(self.original["textures"]) + i]
            self.assertEqual(
                self.doc["samplers"][texture["sampler"]],
                source["samplers"][original_texture["sampler"]],
            )

            def image_data(doc, binary, texture):
                image = doc["images"][texture["source"]]
                self.assertEqual(image["mimeType"], "image/png")
                view = doc["bufferViews"][image["bufferView"]]
                start = view["byteOffset"]
                return binary[start : start + view["byteLength"]]

            png = image_data(self.doc, self.binary, texture)
            self.assertEqual(png, image_data(source, source_bin, original_texture))
            self.assertEqual(
                struct.unpack_from(">IIBBBBB", png, 16), (64, 64, 8, 2, 0, 0, 0)
            )

    def test_unfold_recovers_the_original_poses_and_front_topology(self):
        doc = copy.deepcopy(self.doc)
        clips = {clip["name"]: clip for clip in doc["animations"]}
        self.assertEqual(set(clips), {iris.FOLD, iris.UNFOLD})
        previous = {}
        for name in (iris.FOLD, iris.UNFOLD):
            clip = clips[name]
            hinge_names = set()
            for channel in clip["channels"]:
                self.assertEqual(channel["target"]["path"], "rotation")
                node = doc["nodes"][channel["target"]["node"]]
                self.assertNotIn("matrix", node)
                hinge_names.add(node["name"])
                sampler = clip["samplers"][channel["sampler"]]
                self.assertEqual(sampler["interpolation"], "LINEAR")
                times = [t for (t,) in values(doc, self.binary, sampler["input"])]
                self.assertEqual(times, sorted(set(times)))
                self.assertAlmostEqual(times[0], 0.0)
                self.assertAlmostEqual(times[-1], 0.32)
                keys = values(doc, self.binary, sampler["output"])
                self.assertEqual(len(keys), len(times))
                for key in keys:
                    self.assertAlmostEqual(math.hypot(*key), 1.0)
                    self.assertEqual(key[1:3], (0.0, 0.0))
                if name == iris.FOLD:
                    self.assertEqual(keys[0], (0.0, 0.0, 0.0, 1.0))
                    for a, b in zip(keys[-1], node["rotation"]):
                        self.assertAlmostEqual(a, b)
                    self.assertLess(keys[-1][0], -0.6)
                    self.assertEqual(
                        [key[0] for key in keys],
                        sorted((key[0] for key in keys), reverse=True),
                    )
                    previous[node["name"]] = keys
                else:
                    self.assertEqual(keys, previous[node["name"]][::-1])
                    node["rotation"] = list(keys[-1])
            self.assertEqual(hinge_names, {iris.REAR_HINGE, iris.FRONT_HINGE})

        before, unfolded = nodes_and_world(self.original), nodes_and_world(doc)
        for part in ("Sight_2", "wpn_project_rifle_m4a1_lod0"):
            for a, b in zip(
                functools.reduce(operator.iadd, before[part][1], []),
                functools.reduce(operator.iadd, unfolded[part][1], []),
            ):
                self.assertAlmostEqual(a, b)

        def winding(part, source, binary, poses):
            node, _ = poses[part]
            (primitive,) = source["meshes"][node["mesh"]]["primitives"]
            attributes = [
                values(source, binary, i) for i in primitive["attributes"].values()
            ]
            index = values(source, binary, primitive["indices"])
            corners = [tuple(rows[i] for rows in attributes) for (i,) in index]
            return list(zip(corners[::3], corners[1::3], corners[2::3]))

        model = "wpn_project_rifle_m4a1_lod0"
        original_triangles = winding(model, self.original, self.original_bin, before)
        fixed_triangles = winding(model, doc, self.binary, unfolded)
        moving_triangles = winding("Iris_Front_Post", doc, self.binary, unfolded)
        self.assertEqual(len(moving_triangles), 36)
        self.assertCountEqual(original_triangles, fixed_triangles + moving_triangles)

    def test_center_and_ring_have_clear_line_through_frame(self):
        node, world = nodes_and_world(self.doc)["Iris_Optic_Geometry"]
        optic = list(triangles(self.doc, self.binary, node, world))
        self.assertEqual(
            {name for name, _, _ in optic},
            {"Metal_Black", "Steel", "Rubber_Black", "Reticle_Red"},
        )
        materials = {m["name"]: m for m in self.doc["materials"]}
        self.assertTrue(
            all(m.get("alphaMode", "OPAQUE") == "OPAQUE" for m in materials.values())
        )
        self.assertGreaterEqual(materials["Reticle_Red"]["emissiveFactor"][0], 0.9)
        self.assertTrue(materials["Reticle_Red"]["doubleSided"])
        samples = [(0.0, 0.0)]
        for i in range(24):
            angle = i * math.tau / 24
            samples.append((0.00445 * math.cos(angle), 0.00445 * math.sin(angle)))
        doc = copy.deepcopy(self.doc)
        unfold = next(clip for clip in doc["animations"] if clip["name"] == iris.UNFOLD)
        for key in range(5):
            for channel in unfold["channels"]:
                sampler = unfold["samplers"][channel["sampler"]]
                rotations = values(doc, self.binary, sampler["output"])
                doc["nodes"][channel["target"]["node"]]["rotation"] = list(
                    rotations[key]
                )
            hits = aperture_hits(doc, self.binary, samples)
            for sample, labels in hits.items():
                self.assertEqual(labels, {"Reticle_Red"}, (key, sample))

    def test_modified_optic_source_is_rejected(self):
        doc, binary = copy.deepcopy(self.original), self.original_bin.copy()
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "changed.glb"
            path.write_bytes(SOURCE.read_bytes() + b"\0")
            with self.assertRaisesRegex(ValueError, "Iris sight source changed"):
                iris.add_iris(doc, binary, path)
        self.assertEqual(doc, self.original)
        self.assertEqual(binary, self.original_bin)


if __name__ == "__main__":
    unittest.main()
