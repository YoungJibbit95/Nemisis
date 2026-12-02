"""Ready additions preserve the actual previous geometry and animation data."""

import json
import copy
import math
import struct
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/assets"))
import cook_project_rifle_ready as ready
from cook_project_fps_candidate import values as accessor_values

OUTPUT = Path(sys.argv.pop(1))


def weapon_geometry(name):
    doc, binary = ready.read(
        ready.ROOT / f"assets/processed/normalized/project_assets/wpn_project_{name}.glb")
    nodes = doc["nodes"]
    parents = {c: i for i, n in enumerate(nodes) for c in n.get("children", [])}

    def world(i):
        local = ready.gltf_node_local_matrix(nodes[i])
        return ready.mat4_multiply(world(parents[i]), local) if i in parents else local

    markers = {}
    parts = {}
    for i, node in enumerate(nodes):
        label = node["name"]
        matrix = world(i)
        if label.startswith("socket_"):
            markers[label] = matrix
        if "mesh" not in node:
            continue
        parts[label] = []
        for primitive in doc["meshes"][node["mesh"]]["primitives"]:
            positions, indices = [doc["accessors"][a] for a in
                                  (primitive["attributes"]["POSITION"], primitive["indices"])]
            view = doc["bufferViews"][positions["bufferView"]]
            offset = view.get("byteOffset", 0) + positions.get("byteOffset", 0)
            points = []
            for j in range(positions["count"]):
                point = struct.unpack_from("<3f", binary, offset + j * view.get("byteStride", 12))
                points.append(tuple(sum(a*b for a, b in zip(row, (*point, 1))) for row in matrix[:3]))
            view = doc["bufferViews"][indices["bufferView"]]
            offset = view.get("byteOffset", 0) + indices.get("byteOffset", 0)
            fmt = {5121: "B", 5123: "H", 5125: "I"}[indices["componentType"]]
            triplets = struct.unpack_from("<" + str(indices["count"]) + fmt, binary, offset)
            parts[label].append((points, triplets))
    return markers, parts


def sight_blockers(sight, parts, offsets):
    x, y, z = ready.mat4_transform_origin(sight)
    dx, dy, dz = (row[2] for row in sight[:3])
    for label, meshes in parts.items():
        for points, indices in meshes:
            # Project along the authored ray so even a pitched iron sight
            # is evaluated against the actual triangles with the same test.
            projected = [(a - dx / dz * (c - z), b - dy / dz * (c - z)) for a, b, c in points]
            for i, j, k in zip(indices[::3], indices[1::3], indices[2::3]):
                a, b, c = projected[i], projected[j], projected[k]
                ux, uy = b[0] - a[0], b[1] - a[1]
                vx, vy = c[0] - a[0], c[1] - a[1]
                det = ux * vy - uy * vx
                if abs(det) < 1e-12:
                    continue
                for sx, sy in offsets:
                    qx, qy = x + sx - a[0], y + sy - a[1]
                    u, v = (qx * vy - qy * vx) / det, (ux * qy - uy * qx) / det
                    if u >= 0 and v >= 0 and u + v <= 1:
                        yield label, (sx, sy)


class ReadyCookTests(unittest.TestCase):
    def check_fitted_arms(self, old, binary, new, output):
        source = copy.deepcopy(old["meshes"])
        attrs = source[0]["primitives"][0]["attributes"]
        fitted = new["meshes"][0]["primitives"][0]["attributes"]
        before = accessor_values(old, binary, attrs["POSITION"])
        after = accessor_values(new, output, fitted["POSITION"])
        self.assertEqual(len(before), len(after))
        shift = [math.dist(a, b) for a, b in zip(before, after)]
        self.assertGreater(sum(d > .004 for d in shift), 300)
        self.assertLess(max(shift), .04)
        normals = accessor_values(new, output, fitted["NORMAL"])
        self.assertTrue(all(abs(math.hypot(*v) - 1.) < .001 for v in normals))
        attrs.update(POSITION=fitted["POSITION"], NORMAL=fitted["NORMAL"])
        self.assertEqual(source, new["meshes"], "retain hand surfaces, topology, UVs and weights exactly")

        materials = copy.deepcopy(old["materials"])
        i = next(i for i, m in enumerate(materials) if m["name"] == "Body")
        glove = new["materials"][i]
        self.assertEqual(glove["name"], "Helion Field Gloves")
        self.assertNotIn("emissiveTexture", glove)
        materials[i] = glove
        cloth_index = next(i for i, material in enumerate(materials) if material["name"] == "Jacket")
        cloth = new["materials"][cloth_index]
        self.assertEqual(cloth["normalTexture"]["scale"], .24)
        self.assertEqual(cloth["pbrMetallicRoughness"]["metallicFactor"], 0.)
        materials[cloth_index] = cloth
        self.assertEqual(materials, new["materials"])
        images = copy.deepcopy(old["images"])
        for texture, filename in ((glove["normalTexture"], "field_gloves_normal.png"),
                                  (glove["pbrMetallicRoughness"]["baseColorTexture"], "field_gloves.jpg"),
                                  (cloth["pbrMetallicRoughness"]["baseColorTexture"], "field_sleeves.jpg")):
            index = new["textures"][texture["index"]]["source"]
            images[index] = new["images"][index]
            view = new["bufferViews"][images[index]["bufferView"]]
            offset = view["byteOffset"]
            self.assertNotIn("uri", images[index])
            self.assertEqual(output[offset:offset+view["byteLength"]],
                             (ready.ROOT / "assets/generated/helion_rifle" / filename).read_bytes())
        self.assertEqual(images, new["images"])

    def test_fr17_clear_reflex_sight(self):
        markers, parts = weapon_geometry("smg_fr17")
        self.assertIn("Plane.030", parts, "the stock optic housing remains")
        self.assertNotIn("Plane.022", parts, "the opaque optic lens is removed")
        sight = markers["socket_ads_sight"]
        self.assertAlmostEqual(sight[0][3], 0.0, delta=.0001)
        self.assertAlmostEqual(sight[1][3], 0.13635, delta=.0001)
        rays = ((0, 0), (.008, 0), (-.008, 0), (0, .008), (0, -.008))
        self.assertEqual(list(sight_blockers(sight, parts, rays)), [])

    def test_field_support_tracks_the_handguard(self):
        fit = json.loads(ready.ARMED_IDLE_POSE.read_text())["field_support_contact"]
        _, parts = weapon_geometry("rifle_m4a1")
        points, indices = parts[fit["mesh_node"]][0]
        start = 3 * fit["surface_triangle"]
        surface = [points[index] for index in indices[start:start+3]]
        doc, _ = ready.read(OUTPUT / "rifle_ready.glb")
        marker = next(n for n in doc["nodes"] if n.get("name") == "socket_palm_contact_l")
        matrix = ready.gltf_node_local_matrix(marker)
        p = ready.mat4_transform_origin(matrix)
        self.assertEqual(matrix, fit["matrix"])
        self.assertGreater(matrix[0][0], .38, "the wrist follows the diagonal support grip")
        self.assertTrue(all(0 < vertex[1] - p[1] < .001 for vertex in surface))
        contact = next(n for n in doc["nodes"] if n.get("name") == "socket_field_support_surface")
        surface_point = ready.mat4_transform_origin(ready.gltf_node_local_matrix(contact))
        self.assertEqual(surface_point, fit["surface_position"])
        self.assertTrue(all(abs(surface_point[1] - vertex[1]) < .000001 for vertex in surface))
        for axis in (0, 2):
            self.assertLess(min(v[axis] for v in surface), p[axis])
            self.assertGreater(max(v[axis] for v in surface), p[axis])

    def test_glock_sights_register_to_actual_notch_and_post(self):
        markers, parts = weapon_geometry("sidearm_glock19")
        sight = markers["socket_ads_sight"]
        self.assertEqual(list(sight_blockers(sight, parts, [(0, 0)])), [])
        mesh = parts["wpn_project_sidearm_glock19_lod0"]
        points = [point for vertices, _ in mesh for point in vertices]
        rear_top = max(y for x, y, z in points if .0015 < abs(x) < .005 and -.014 < z < -.004)
        front_top = max(y for x, y, z in points if abs(x) < .0015 and .140 < z < .147)
        self.assertAlmostEqual(sight[1][3] - rear_top, .000174, delta=.00005)
        front_height = sight[1][3] + (.143686 - sight[2][3]) * sight[1][2] / sight[2][2]
        self.assertAlmostEqual(front_height - front_top, .000173, delta=.00005)

    def test_glock_palms_face_inward(self):
        doc, _ = ready.read(
            ready.ROOT / "assets/processed/normalized/project_assets/wpn_project_sidearm_glock19.glb")
        markers = {node.get("name"): node for node in doc["nodes"]}
        left = ready.gltf_node_local_matrix(markers["socket_palm_contact_l"])
        right = ready.gltf_node_local_matrix(markers["socket_palm_contact_r"])
        self.assertGreater(left[0][3], 0.015)
        self.assertLess(right[0][3], -0.008)
        self.assertLess(left[0][1], -0.99)
        self.assertGreater(-right[0][1], 0.99)

    def test_ncar_anchors_match_the_source_geometry(self):
        markers, parts = weapon_geometry("rifle_ncar")

        def position(name):
            return ready.mat4_transform_origin(markers[name])

        def vertices(name):
            return (vertex for mesh, _ in parts[name] for vertex in mesh)

        for marker, mesh, tolerance in (
            ("socket_muzzle", "Cube.032", 0.003),
            ("socket_grip_r", "Plane.031", 0.004),
            ("socket_grip_l", "Plane.020", 0.005),
            ("socket_reload_l", "Plane.041", 0.010),
        ):
            with self.subTest(marker=marker):
                self.assertLess(min(math.dist(position(marker), v) for v in vertices(mesh)), tolerance)
        muzzle = position("socket_muzzle")
        self.assertAlmostEqual(muzzle[2], max(v[2] for v in vertices("Cube.032")), delta=0.001)
        self.assertGreater(muzzle[2], position("socket_grip_l")[2] + 0.25)
        self.assertEqual(position("socket_vfx"), muzzle)
        self.assertLess(position("socket_reload_l")[1], position("socket_grip_r")[1])

        rays = ((0, 0), (.005, 0), (-.005, 0), (0, .005), (0, -.005))
        self.assertEqual(list(sight_blockers(markers["socket_ads_sight"], parts, rays)), [])

    def test_observer_preserves_actual_mesh_and_has_shared_rig(self):
        doc, binary = ready.read(OUTPUT / "observer_ready.glb")
        original, source_binary = ready.read(
            ready.ROOT / "assets/processed/normalized/project_assets/chr_project_male1.glb"
        )
        self.assertEqual(binary[:len(source_binary)], source_binary)
        self.assertEqual(doc["materials"], original["materials"])
        self.assertEqual(doc["accessors"][:len(original["accessors"])], original["accessors"])
        self.assertEqual(doc["bufferViews"][:len(original["bufferViews"])], original["bufferViews"])
        near_meshes = copy.deepcopy(doc["meshes"])
        lod_accessors = set()
        for mesh, original_mesh in zip(near_meshes, original["meshes"], strict=True):
            for primitive, source in zip(mesh["primitives"], original_mesh["primitives"], strict=True):
                self.assertEqual(primitive["material"], source["material"])
                levels = primitive["extras"].pop("novacoreIndexLods")
                if not primitive["extras"] and "extras" not in source:
                    del primitive["extras"]
                self.assertEqual(len(levels), 2)
                vertex_count = doc["accessors"][source["attributes"]["POSITION"]]["count"]
                preceding = doc["accessors"][source["indices"]]["count"]
                for index in levels:
                    self.assertNotIn(index, lod_accessors)
                    lod_accessors.add(index)
                    self.assertGreaterEqual(index, len(original["accessors"]))
                    accessor = doc["accessors"][index]
                    self.assertEqual((accessor["type"], accessor["componentType"]), ("SCALAR", 5123))
                    count = accessor["count"]
                    self.assertTrue(0 < count < preceding and count % 3 == 0)
                    view = doc["bufferViews"][accessor["bufferView"]]
                    start = view["byteOffset"]
                    self.assertGreaterEqual(accessor["bufferView"], len(original["bufferViews"]))
                    self.assertEqual((view["buffer"], view["target"], start % 4), (0, 34963, 0))
                    self.assertEqual(view["byteLength"], 2 * count)
                    self.assertTrue(len(source_binary) <= start < start + 2 * count <= len(binary))
                    indices = struct.unpack_from(f"<{count}H", binary, start)
                    self.assertLess(max(indices), vertex_count)
                    preceding = count
        self.assertEqual(near_meshes, original["meshes"])
        self.assertEqual(doc["skins"], original["skins"])
        self.assertEqual(doc["animations"][:-6], original["animations"])
        names = {node.get("name"): i for i, node in enumerate(doc["nodes"])}
        parents = {child: i for i, node in enumerate(doc["nodes"]) for child in node.get("children", [])}

        def position(name):
            def world(i):
                local = ready.gltf_node_local_matrix(doc["nodes"][i])
                return ready.mat4_multiply(world(parents[i]), local) if i in parents else local
            return ready.mat4_transform_origin(world(names[name]))

        for side in ("L", "R"):
            self.assertGreater(position(f"DEF-toe.{side}")[2] - position(f"DEF-foot.{side}")[2], 0.05)
            self.assertEqual(parents[names[f"socket_palm_{side.lower()}"]], names[f"DEF-hand.{side}"])
        self.assertIn("socket_rifle_ready", names)
        self.assertIn("socket_fps_eye", names)

    def test_actual_finger_rotations_retain_positive_source_hinges(self):
        pose = json.loads(ready.ARMED_IDLE_POSE.read_text())
        original, _ = ready.read(ready.ROOT / "assets/processed/normalized/project_assets/chr_project_male1.glb")
        nodes = {n.get("name"): n for n in original["nodes"]}

        def multiply(a, b):
            x, y, z, w = a
            i, j, k, r = b
            return [w*i+x*r+y*k-z*j, w*j-x*k+y*r+z*i,
                    w*k+x*j-y*i+z*r, w*r-x*i-y*j-z*k]

        def rotation(axis, degrees):
            self.assertAlmostEqual(sum(v*v for v in axis), 1, delta=1e-5)
            radians = math.radians(degrees) / 2
            return [v * math.sin(radians) for v in axis] + [math.cos(radians)]

        def validate(authored):
            self.assertEqual(len(authored["finger_surface_goals"]), 10)
            for identity, finger in authored["finger_surface_goals"].items():
                side, name = identity.split("/")
                limits = (90, 95, 85) if name == "thumb" else (110, 110, 85)
                for i, (angle, limit) in enumerate(zip(finger["curl_degrees"], limits)):
                    self.assertGreaterEqual(angle, 0)
                    self.assertLessEqual(angle, limit)
                    joint = f"DEF-{name}.{i+1:02}.{side}"
                    delta = rotation(finger["gltf_hinge_axes_local"][i], angle)
                    if i == 0:
                        abduction = finger["mcp_abduction_degrees"]
                        opposition = finger["thumb_opposition_degrees"]
                        self.assertLessEqual(abs(abduction), 60 if name == "thumb" else 20)
                        self.assertLessEqual(abs(opposition), 60 if name == "thumb" else 0)
                        delta = multiply(rotation(finger["gltf_mcp_abduction_axis_local"], abduction), delta)
                        delta = multiply(rotation(finger["gltf_thumb_opposition_axis_local"], opposition), delta)
                    expected = multiply(nodes[joint].get("rotation", [0, 0, 0, 1]), delta)
                    actual = authored["joint_pose"][joint]["rotation_xyzw"]
                    error = min(max(abs(a-b) for a, b in zip(actual, expected)),
                                max(abs(a+b) for a, b in zip(actual, expected)))
                    self.assertLess(error, 2e-5, joint + " must retain the measured hinge instead of a free IK twist")

        validate(pose)
        bad = copy.deepcopy(pose)
        bad["joint_pose"]["DEF-f_index.01.R"]["rotation_xyzw"] = multiply(
            bad["joint_pose"]["DEF-f_index.01.R"]["rotation_xyzw"], [0, math.sqrt(.5), 0, math.sqrt(.5)])
        with self.assertRaises(AssertionError):
            validate(bad)

    def test_physical_ownership_rejects_swaps_and_reflections(self):
        pose = json.loads(ready.POSE.read_text())
        weapon, _ = ready.read(ready.ROOT / "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb")
        ready.validate_physical_contacts(pose, weapon)
        for error in ("contacts", "palm_identity", "reflection"):
            with self.subTest(error=error):
                bad = copy.deepcopy(pose)
                if error == "contacts":
                    bad["weapon_contact_frames"]["R"], bad["weapon_contact_frames"]["L"] = (
                        bad["weapon_contact_frames"]["L"], bad["weapon_contact_frames"]["R"])
                elif error == "palm_identity":
                    bad["palms"]["R"]["source_bone"] = "DEF-hand.L"
                else:
                    for row in bad["palms"]["R"]["matrix"][:3]:
                        row[0] = -row[0]
                with self.assertRaises(ValueError):
                    ready.validate_physical_contacts(bad, weapon)
        armed = json.loads(ready.ARMED_IDLE_POSE.read_text())
        ready.validate_physical_contacts(armed, weapon)
        # Finger longitudinal +Z reaches the trigger; index-to-pinky is +Y.
        # The old fallback frame pointed every primary finger down the handle.
        frame = armed["weapon_contact_frames"]["R"]["matrix"]
        self.assertEqual([r[2] for r in frame[:3]], [0, 0, 1])
        self.assertEqual([r[0] for r in frame[:3]], [0, 1, 0])

    def test_reproducible_additions_and_original_bytes(self):
        for name, generated in ready.cook(OUTPUT).items():
            self.assertEqual((OUTPUT / name).read_bytes(), generated)
        for name in ("arms", "body"):
            old, binary = ready.read(OUTPUT / (name + "_runtime.glb"))
            new, output = ready.read(OUTPUT / (name + "_ready.glb"))
            self.assertEqual(binary, output[: len(binary)])
            self.assertEqual(old["skins"], new["skins"])
            self.assertEqual(old["textures"], new["textures"])
            if name == "arms":
                self.check_fitted_arms(old, binary, new, output)
            else:
                for key in ("meshes", "materials", "images"):
                    self.assertEqual(old[key], new[key])
            self.assertEqual(old["animations"], new["animations"][:-6])
            glock, exchange = new["animations"][-6:-4]
            self.assertEqual(exchange["name"], "Project M4 Exchange Grip")
            self.assertEqual(len(exchange["channels"]), 5)
            self.assertTrue(all(c["target"]["path"] == "rotation" for c in exchange["channels"]))
            self.assertEqual({new["nodes"][c["target"]["node"]]["name"] for c in exchange["channels"]},
                             {f"DEF-{digit}.01.L" for digit in ("f_index", "f_middle", "f_ring", "f_pinky", "thumb")})
            self.assertEqual(glock["name"], "Project Glock Grip")
            self.assertEqual(len(glock["channels"]), 30)
            self.assertTrue(all(c["target"]["path"] == "rotation" for c in glock["channels"]))
            joints = {new["nodes"][c["target"]["node"]]["name"] for c in glock["channels"]}
            self.assertEqual(joints, {f"DEF-{finger}.{i:02}.{side}" for side in ("L", "R")
                                      for finger in ("f_index", "f_middle", "f_ring", "f_pinky", "thumb")
                                      for i in range(1, 4)})
            self.assertEqual(old["accessors"], new["accessors"][: len(old["accessors"])])
            self.assertEqual(old["bufferViews"], new["bufferViews"][: len(old["bufferViews"])])
            for before, after in zip(old["nodes"], new["nodes"]):
                self.assertEqual(
                    {k: v for k, v in before.items() if k != "children"},
                    {k: v for k, v in after.items() if k != "children"},
                )
                self.assertEqual(
                    before.get("children", []), after.get("children", [])[: len(before.get("children", []))]
                )
            self.assertEqual(new["animations"][-4]["name"], "Developer Rifle Ready Idle")
            self.assertTrue(all(c["target"]["path"] == "rotation" for c in new["animations"][-4]["channels"]))
            self.assertEqual(new["animations"][-3]["name"], "Project M4 Armed Idle")
            mount = next(i for i, n in enumerate(new["nodes"]) if n.get("name") == "socket_rifle_ready")
            for clip in new["animations"][-3:]:
                targets = [(c["target"]["node"], c["target"]["path"]) for c in clip["channels"]]
                self.assertEqual(len(targets), len(set(targets)), "one owner per animated node/path")
                mount_paths = {c["target"]["path"] for c in clip["channels"] if c["target"]["node"] == mount}
                self.assertEqual(mount_paths, {"translation", "rotation"})

            def values(accessor):
                item = new["accessors"][accessor]
                self.assertEqual(item["componentType"], 5126)
                width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4}[item["type"]]
                view = new["bufferViews"][item["bufferView"]]
                start = view.get("byteOffset", 0) + item.get("byteOffset", 0)
                stride = view.get("byteStride", width * 4)
                return [struct.unpack_from("<" + "f" * width, output, start + i * stride)
                        for i in range(item["count"])]

            for hint, composed in zip(("walk", "run"), new["animations"][-2:]):
                self.assertEqual(composed["name"], "Developer Rifle Ready " + hint.title() + " Composition")
                original = next(a for a in old["animations"] if hint in a["name"].lower())
                masked = {c["target"]["node"] for c in new["animations"][-4]["channels"]}
                for channel in original["channels"]:
                    if channel["target"]["path"] == "rotation" and channel["target"]["node"] in masked:
                        continue
                    match = next(c for c in composed["channels"] if c["target"] == channel["target"])
                    self.assertEqual(composed["samplers"][match["sampler"]], original["samplers"][channel["sampler"]])
                original_duration = max(t[0] for sampler in original["samplers"] for t in values(sampler["input"]))
                composed_duration = max(t[0] for sampler in composed["samplers"] for t in values(sampler["input"]))
                self.assertEqual(original_duration, composed_duration)
                for channel in new["animations"][-4]["channels"]:
                    match = next(c for c in composed["channels"] if c["target"] == channel["target"])
                    self.assertEqual(values(composed["samplers"][match["sampler"]]["output"]),
                                     values(new["animations"][-4]["samplers"][channel["sampler"]]["output"]))
                for channel in composed["channels"]:
                    if channel["target"]["node"] != mount:
                        continue
                    expected = new["nodes"][mount][channel["target"]["path"]]
                    for actual in values(composed["samplers"][channel["sampler"]]["output"]):
                        self.assertTrue(all(abs(a-b) < 1e-6 for a, b in zip(actual, expected)),
                                        "developer fallback owns its actual default mount TRS throughout the clip")
            self.assertNotIn("matrix", new["nodes"][mount])
            # Primary/support semantic identity must survive every cook. Swapping
            # these could still make the distance-only IK checks look correct.
            for side in ("r", "l"):
                socket = next(i for i, n in enumerate(new["nodes"]) if n.get("name") == "socket_palm_" + side)
                parent = next(n for n in new["nodes"] if socket in n.get("children", []))
                self.assertEqual(parent["name"], "DEF-hand." + side.upper())
        original = ready.ROOT / "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"
        old, binary = ready.read(original)
        new, output = ready.read(OUTPUT / "rifle_ready.glb")
        self.assertEqual(binary, output[: len(binary)])
        self.assertEqual(old["accessors"], new["accessors"])
        self.assertEqual(old["bufferViews"], new["bufferViews"][: len(old["bufferViews"])])
        material = new["materials"][0]
        for texture, filename in ((material["normalTexture"], "rifle_normal.png"),
                                  (material["pbrMetallicRoughness"]["baseColorTexture"], "rifle_graphite.jpg")):
            image = new["images"][new["textures"][texture["index"]]["source"]]
            view = new["bufferViews"][image["bufferView"]]
            start = view["byteOffset"]
            self.assertEqual(output[start : start + view["byteLength"]],
                             (ready.ROOT / "assets/generated/helion_rifle" / filename).read_bytes())
        self.assertEqual(old["meshes"], new["meshes"])
        self.assertEqual(old["nodes"], new["nodes"][: len(old["nodes"])])

    def test_ads_socket_matches_the_original_sight_geometry(self):
        doc, binary = ready.read(OUTPUT / "rifle_ready.glb")
        metadata = json.loads((OUTPUT / "rifle_ready.metadata.json").read_text())
        self.assertIn("socket_ads_sight", metadata["sockets"])
        nodes = doc["nodes"]
        parents = {child: i for i, node in enumerate(nodes) for child in node.get("children", [])}

        def world(index):
            local = ready.gltf_node_local_matrix(nodes[index])
            return ready.mat4_multiply(world(parents[index]), local) if index in parents else local

        def vertices(name):
            index = next(i for i, node in enumerate(nodes) if node.get("name") == name)
            matrix = world(index)
            for primitive in doc["meshes"][nodes[index]["mesh"]]["primitives"]:
                accessor = doc["accessors"][primitive["attributes"]["POSITION"]]
                self.assertEqual(accessor["componentType"], 5126)
                self.assertEqual(accessor["type"], "VEC3")
                view = doc["bufferViews"][accessor["bufferView"]]
                start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
                for i in range(accessor["count"]):
                    vertex = struct.unpack_from("<3f", binary, start + i * view.get("byteStride", 12))
                    yield tuple(sum(matrix[row][col] * vertex[col] for col in range(3)) +
                                matrix[row][3] for row in range(3))

        rear = list(vertices("Sight_2"))
        aperture_z = max(p[2] for p in rear)
        aperture_top = max(p[1] for p in rear)
        ring = [p for p in rear if abs(p[2] - aperture_z) < 1e-6 and p[1] > aperture_top - .0105]
        rear_center = [0.5 * (min(p[axis] for p in ring) + max(p[axis] for p in ring))
                       for axis in range(3)]
        front = [p for p in vertices("wpn_project_rifle_m4a1_lod0") if abs(p[0]) < .004 and p[2] > .3]
        front_height = max(p[1] for p in front)
        tip = [p for p in front if abs(p[1] - front_height) < 1e-6]
        front_center = [0.5 * (min(p[axis] for p in tip) + max(p[axis] for p in tip))
                        for axis in range(3)]
        socket = next(n["matrix"] for n in nodes if n.get("name") == "socket_ads_sight")
        origin, direction = socket[12:15], socket[8:11]
        self.assertGreater(direction[2], .99)
        self.assertLess(math.dist(origin, rear_center), .0001)
        distance = (front_center[2] - origin[2]) / direction[2]
        self.assertLess(math.dist([o + d * distance for o, d in zip(origin, direction)], front_center), .0001)


if __name__ == "__main__":
    unittest.main()
