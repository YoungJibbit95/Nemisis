"""Verify the standalone Iris finish cook against the three untouched originals."""

import hashlib
import json
import math
import struct
import sys
import tempfile
import unittest
import zlib
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/assets"))
from cook_project_fps_candidate import elements, values
from iris_finish import SOURCE_HASHES, finish, read_glb, sidecar
from iris_finish_geometry import bounds, cross, difference, dot
from iris_finish_hood import refine_hood

SOURCE = ROOT / "assets/project_assets/iris"


def image_bytes(doc, binary, image):
    view = doc["bufferViews"][image["bufferView"]]
    offset = view["byteOffset"]
    return binary[offset : offset + view["byteLength"]]


def rgb_png(data):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    assert struct.unpack_from(">IIBBBBB", data, 16) == (64, 64, 8, 2, 0, 0, 0)
    length = struct.unpack_from(">I", data, 33)[0]
    assert data[37:41] == b"IDAT"
    raw = zlib.decompress(data[41 : 41 + length])
    stride = 64 * 3 + 1
    assert len(raw) == stride * 64
    return [
        pixel
        for y in range(64)
        for pixel in struct.iter_unpack("3B", raw[y * stride + 1 : (y + 1) * stride])
    ]


class IrisFinishTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.models = []
        for stem in SOURCE_HASHES:
            path = SOURCE / (stem + ".glb")
            cooked, stats = finish(path)
            cls.models.append((path, cooked, stats))

    def test_hash_pinned_recook_and_embedded_credit(self):
        for path, data, stats in self.models:
            with self.subTest(asset=path.name):
                self.assertEqual((data, stats), finish(path))
                shipped = ROOT / "assets/generated/iris" / stats["derivative"]
                model, _ = read_glb(shipped.read_bytes())
                metadata = json.loads(
                    shipped.with_suffix(".metadata.json").read_bytes()
                )
                self.assertEqual(
                    hashlib.sha256(shipped.read_bytes()).hexdigest(), metadata["sha256"]
                )
                expected = sidecar(path, stats)
                expected["sha256"] = metadata["sha256"]
                self.assertEqual(metadata, expected)
                # Compression and final float bits can differ across platforms.
                # Compare the source identity and resulting topology independently.
                self.assertEqual(
                    model["asset"]["extras"]["nemisis_finish"]["source_sha256"],
                    stats["source_sha256"],
                )
                self.assertEqual(
                    [a["count"] for a in model["accessors"]],
                    [a["count"] for a in read_glb(data)[0]["accessors"]],
                )
                source, _ = read_glb(path.read_bytes())
                cooked, _ = read_glb(data)
                self.assertEqual(
                    hashlib.sha256(path.read_bytes()).hexdigest(),
                    SOURCE_HASHES[path.stem],
                )
                self.assertEqual(hashlib.sha256(data).hexdigest(), stats["sha256"])
                self.assertEqual(
                    source["asset"]["copyright"], cooked["asset"]["copyright"]
                )
                extras = cooked["asset"]["extras"]
                self.assertEqual(extras["credit"], stats["credit"])
                self.assertEqual(
                    extras["nemisis_finish"]["source_sha256"], stats["source_sha256"]
                )
                self.assertEqual(extras["nemisis_finish"]["changes"], stats["changes"])

    def test_changed_source_rejected(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            source = self.models[0][0]
            changed = Path(directory) / source.name
            changed.write_bytes(source.read_bytes() + b"\0")
            with self.assertRaisesRegex(ValueError, "Unexpected Iris source"):
                finish(changed)

    def test_refined_positions_normals_and_scene_contract(self):
        for path, data, stats in self.models:
            with self.subTest(asset=path.name):
                old, old_bin = read_glb(path.read_bytes())
                new, new_bin = read_glb(data)
                for key in ("scenes", "nodes", "animations", "skins"):
                    self.assertEqual(old.get(key), new.get(key))
                self.assertEqual(
                    [m["name"] for m in old["materials"]],
                    [m["name"] for m in new["materials"]],
                )
                (a,) = old["meshes"]
                (b,) = new["meshes"]
                self.assertEqual(a["name"], b["name"])
                self.assertEqual(len(a["primitives"]), len(b["primitives"]))
                for part, result, note in zip(
                    a["primitives"], b["primitives"], stats["primitives"], strict=True
                ):
                    self.assertEqual(part["material"], result["material"])
                    old_positions = values(old, old_bin, part["attributes"]["POSITION"])
                    new_positions = values(
                        new, new_bin, result["attributes"]["POSITION"]
                    )
                    self.assertEqual(new_positions[: len(old_positions)], old_positions)
                    self.assertEqual(bounds(new_positions), bounds(old_positions))
                    self.assertEqual(len(new_positions), note["vertices"])
                    normals = values(new, new_bin, result["attributes"]["NORMAL"])
                    self.assertEqual(len(normals), len(new_positions))
                    self.assertTrue(
                        all(abs(math.hypot(*p) - 1.0) < 1e-5 for p in normals)
                    )
                    new_indices = values(new, new_bin, result["indices"])
                    self.assertEqual(len(new_indices), 3 * note["triangles"])
                    self.assertTrue(
                        all(0 <= i < len(new_positions) for (i,) in new_indices)
                    )
                    if note["material"] in ("Glass", "Reticle_Red"):
                        for attr in ("POSITION", "NORMAL"):
                            self.assertEqual(
                                elements(new, new_bin, result["attributes"][attr]),
                                elements(old, old_bin, part["attributes"][attr]),
                            )
                        self.assertEqual(
                            new_indices, values(old, old_bin, part["indices"])
                        )
                    else:
                        self.assertGreater(note["curved_edges"], 0)
                        self.assertGreater(note["softened_vertices"], 0)
                        self.assertGreater(note["triangles"], note["source_triangles"])
                        self.assertLessEqual(note["max_curve_mm"], 0.28)

    def test_mapped_materials_and_optic_contract(self):
        reference_images = None
        for path, data, _ in self.models:
            with self.subTest(asset=path.name):
                old, _ = read_glb(path.read_bytes())
                doc, binary = read_glb(data)
                self.assertEqual(len(doc["textures"]), 3)
                self.assertEqual(len(doc["samplers"]), 1)
                self.assertEqual([t["source"] for t in doc["textures"]], [0, 1, 2])
                images = [image_bytes(doc, binary, m) for m in doc["images"]]
                if reference_images is None:
                    reference_images = images
                self.assertEqual(images, reference_images)
                color, roughness, normal = map(rgb_png, images)
                for pixels in (color, roughness, normal):
                    self.assertGreater(len(set(pixels)), 5)
                self.assertTrue(all(r == g == b for r, g, b in color))
                self.assertTrue(
                    all(r == b == 255 and 170 < g < 250 for r, g, b in roughness)
                )
                self.assertTrue(
                    all(
                        b >= 254 and abs(r - 127) <= 8 and abs(g - 127) <= 8
                        for r, g, b in normal
                    )
                )
                for primitive in doc["meshes"][0]["primitives"]:
                    index = primitive["material"]
                    material = doc["materials"][index]
                    if material["name"] == "Glass":
                        self.assertEqual(material, old["materials"][index])
                        continue
                    attrs = primitive["attributes"]
                    uv = values(doc, binary, attrs["TEXCOORD_0"])
                    self.assertEqual(
                        len(uv), doc["accessors"][attrs["POSITION"]]["count"]
                    )
                    self.assertTrue(
                        all(math.isfinite(x) and math.isfinite(y) for x, y in uv)
                    )
                    pbr = material["pbrMetallicRoughness"]
                    self.assertEqual(pbr["metallicRoughnessTexture"]["index"], 1)
                    if material["name"] == "Reticle_Red":
                        self.assertEqual(
                            material["emissiveFactor"],
                            old["materials"][index]["emissiveFactor"],
                        )
                        self.assertEqual(
                            pbr["baseColorFactor"],
                            old["materials"][index]["pbrMetallicRoughness"][
                                "baseColorFactor"
                            ],
                        )
                    else:
                        self.assertEqual(pbr["baseColorTexture"]["index"], 0)
                        self.assertEqual(material["normalTexture"]["index"], 2)

    def test_hood_preserves_aperture_and_has_a_closed_rounded_outline(self):
        path, _, _ = self.models[0]
        source, binary = read_glb(path.read_bytes())
        shell = source["meshes"][0]["primitives"][0]
        positions, normals = [
            values(source, binary, shell["attributes"][attr])
            for attr in ("POSITION", "NORMAL")
        ]
        indices = [i for (i,) in values(source, binary, shell["indices"])]
        original = list(zip(indices[::3], indices[1::3], indices[2::3]))
        new_positions, new_normals, refined, metrics = refine_hood(
            positions, normals, original
        )
        opening = {i for i in range(152, 248) if abs(positions[i][2]) < 0.014}
        added = 6 * 4 * (metrics["hood_arc_segments"] + 1) + 8
        first = len(new_positions) - added
        interior = [face for face in original if set(face) <= opening]
        self.assertEqual([face for face in refined if set(face) <= opening], interior)
        self.assertEqual(
            [new_normals[i] for i in opening], [normals[i] for i in opening]
        )
        outer = [face for face in refined if min(face) >= first]
        self.assertGreater(len(outer), 200)
        source_hood_positions = {positions[i] for i in range(152, 248)}
        hood_positions = {new_positions[i] for face in outer + interior for i in face}
        self.assertEqual(bounds(hood_positions), bounds(source_hood_positions))
        self.assertTrue(source_hood_positions - hood_positions)

        edges = Counter()
        for face in outer + interior:
            a, b, c = [new_positions[i] for i in face]
            direction = cross(difference(b, a), difference(c, a))
            for i, j in zip(face, face[1:] + face[:1]):
                keys = [tuple(round(x, 8) for x in new_positions[k]) for k in (i, j)]
                edges[tuple(sorted(keys))] += 1
            self.assertTrue(any(dot(direction, new_normals[i]) > 0.0 for i in face))
        self.assertEqual(set(edges.values()), {2})
        self.assertEqual(self.models[0][2]["primitives"][0]["rounded_hood_corners"], 4)


if __name__ == "__main__":
    unittest.main()
