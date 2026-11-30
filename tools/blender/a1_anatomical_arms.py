"""Author the field gauntlets on equal-length arms with physical wrist pivots.

Finger patterns use metres in the existing grip's right/forward/up frame.
Run this Blender entry point with -- <candidate-root> to retain the source,
packed textures, cooked GLB and contact landmarks in an isolated stage.
"""

import json
import hashlib
import math
from pathlib import Path
import sys
import struct

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import a1_field_gloves as fabric
from a1_glove_last import SOURCE, ProjectHand, dorsal_panel, rig_last, sew_cuff
import make_a1_prototype_pack as pack
from rigging_helpers import author_glove_actions, rig_procedural_character


ID = fabric.ASSET
GRIPS = {"R": (0.122, 0.620, -0.420), "L": (-0.122, 0.676, -0.424)}
HEEL = {"R": (0.042, -0.078, -0.018), "L": (-0.090, -0.045, -0.055)}
DIGITS = ("index", "middle", "ring", "little")
# Rest orientation of the hand relative to the forearm in the fitted field-ready
# pose. The entire hand and its grip datum rotate together about the carpal pivot.
NEUTRAL = {
    k: Matrix(v).to_quaternion().normalized().to_matrix()
    for k, v in {
        "R": (
            (-0.52260736, -0.76192277, 0.38256426),
            (0.61149285, -0.02229476, 0.79093588),
            (-0.59410281, 0.64728412, 0.47756176),
        ),
        "L": (
            (0.81638474, 0.09846423, -0.5690523),
            (-0.42877606, 0.76342796, -0.48304129),
            (0.38686833, 0.63834347, 0.66546992),
        ),
    }.items()
}


def field_contacts():
    path = Path(__file__).with_name("a1_field_finger_contacts.json")
    return json.loads(path.read_text(encoding="utf-8"))["clips"]


def animate_contacts(rig):
    for name, digits in field_contacts().items():
        action = bpy.data.actions.new(name)
        action.use_fake_user = True
        action["nemisis_asset_id"] = ID
        action["nemisis_clip_role"] = name
        rig.animation_data.action = action
        for bone, rotation in digits.items():
            p = rig.pose.bones[bone]
            p.rotation_mode = "XYZ"
            p.rotation_euler = Matrix(rotation).to_euler("XYZ")
            for frame in (0, 1):
                p.keyframe_insert("rotation_euler", frame=frame, group=bone)
        rig.animation_data.action = None
        for bone in digits:
            rig.pose.bones[bone].rotation_euler = (0, 0, 0)


def cook_contact_masks(path):
    """Write sparse static masks, including deliberately unchanged proximal joints.

    glTF rotation samples contain the node's absolute local bind orientation,
    followed by the authored local correction. The client removes the bind
    before applying the correction over the playing action.
    """
    data = path.read_bytes()
    json_size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + json_size])
    binary = bytearray(data[28 + json_size :])
    nodes = {n["name"]: (i, n) for i, n in enumerate(doc["nodes"])}
    names = field_contacts()
    doc["animations"] = [a for a in doc["animations"] if a.get("name") not in names]

    def accessor(values, kind, count):
        while len(binary) % 4:
            binary.append(0)
        offset = len(binary)
        binary.extend(struct.pack("<" + "f" * len(values), *values))
        view = len(doc["bufferViews"])
        doc["bufferViews"].append(
            {"buffer": 0, "byteOffset": offset, "byteLength": len(binary) - offset}
        )
        obj = {"bufferView": view, "componentType": 5126, "count": count, "type": kind}
        if kind == "SCALAR":
            obj.update(min=[min(values)], max=[max(values)])
        doc["accessors"].append(obj)
        return len(doc["accessors"]) - 1

    time = accessor((0.0, 1 / 24.0), "SCALAR", 2)
    for label, digits in names.items():
        samplers = []
        channels = []
        for name, matrix in digits.items():
            index, node = nodes[name]
            x, y, z, w = node.get("rotation", (0, 0, 0, 1))
            result = (
                Quaternion((w, x, y, z)) @ Matrix(matrix).to_quaternion()
            ).normalized()
            values = [result.x, result.y, result.z, result.w] * 2
            output = accessor(values, "VEC4", 2)
            channels.append(
                {
                    "sampler": len(samplers),
                    "target": {"node": index, "path": "rotation"},
                }
            )
            samplers.append(
                {"input": time, "output": output, "interpolation": "LINEAR"}
            )
        doc["animations"].append(
            {"name": label, "channels": channels, "samplers": samplers}
        )
    doc["buffers"][0]["byteLength"] = len(binary)
    header = json.dumps(doc, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    header += b" " * (-len(header) % 4)
    binary += b"\0" * (-len(binary) % 4)
    path.write_bytes(
        struct.pack("<4sII", b"glTF", 2, 28 + len(header) + len(binary))
        + struct.pack("<I4s", len(header), b"JSON")
        + header
        + struct.pack("<I4s", len(binary), b"BIN\0")
        + binary
    )


def point(side, p):
    h = HEEL[side]
    wrist = Vector(GRIPS[side]) + fabric.GRIP_BASIS[side] @ Vector((-h[0], -h[1], h[2]))
    offset = fabric.GRIP_BASIS[side] @ Vector((h[0] - p[0], h[1] - p[1], p[2] - h[2]))
    return wrist + NEUTRAL[side] @ offset


def knuckle_paths(side):
    if side == "R":
        return {
            "index": (
                (0.028, 0.009, 0.034),
                (0.022, 0.043, 0.033),
                (0.018, 0.066, 0.027),
                (0.015, 0.084, 0.022),
            ),
            "middle": (
                (0.032, 0.013, 0.012),
                (0.022, 0.047, 0.008),
                (-0.005, 0.051, 0.006),
                (-0.022, 0.036, 0.007),
            ),
            "ring": (
                (0.031, 0.009, -0.009),
                (0.022, 0.041, -0.014),
                (-0.003, 0.047, -0.016),
                (-0.022, 0.035, -0.014),
            ),
            "little": (
                (0.028, -0.001, -0.027),
                (0.021, 0.027, -0.034),
                (0.001, 0.033, -0.035),
                (-0.012, 0.023, -0.032),
            ),
            "thumb": (
                (0.028, -0.046, 0.007),
                (0.018, -0.038, 0.033),
                (-0.006, -0.018, 0.040),
                (-0.013, 0.008, 0.038),
            ),
        }
    return {
        "index": (
            (-0.029, 0.040, -0.014),
            (0.004, 0.044, -0.017),
            (0.025, 0.046, -0.001),
            (0.029, 0.043, 0.020),
        ),
        "middle": (
            (-0.030, 0.018, -0.019),
            (0.006, 0.019, -0.020),
            (0.030, 0.019, -0.002),
            (0.033, 0.015, 0.023),
        ),
        "ring": (
            (-0.033, -0.004, -0.021),
            (0.000, -0.005, -0.023),
            (0.024, -0.007, -0.008),
            (0.029, -0.010, 0.013),
        ),
        "little": (
            (-0.038, -0.024, -0.019),
            (-0.010, -0.027, -0.022),
            (0.009, -0.032, -0.010),
            (0.014, -0.033, 0.006),
        ),
        "thumb": (
            (-0.061, -0.020, -0.020),
            (-0.050, -0.024, 0.006),
            (-0.043, -0.009, 0.031),
            (-0.040, 0.017, 0.039),
        ),
    }


def arm_layout(side):
    mirror = 1 if side == "R" else -1
    shoulder = Vector((mirror * 0.217, 0.060, -0.205))
    wrist = point(side, HEEL[side])
    ray = wrist - shoulder
    distance = ray.length
    ray.normalize()
    pole = Vector((mirror * 0.85, -0.18, -0.72))
    bend = (pole - ray * ray.dot(pole)).normalized()
    upper, lower = 0.336, 0.285
    along = (upper**2 - lower**2 + distance**2) / (2 * distance)
    elbow = shoulder + ray * along + bend * math.sqrt(upper**2 - along**2)
    return shoulder, elbow, wrist


def build_rig():
    pack.clear_scene()
    pack.configure_scene()
    root = pack.root_empty(ID)
    bones = [("root", (0, 0, 0), (0, 0.1, -0.04), None)]
    for side in fabric.SIDES:
        shoulder, elbow, wrist = arm_layout(side)
        head = point(side, knuckle_paths(side)["middle"][0])
        bones.extend(
            [
                (f"upper_arm.{side}", shoulder, elbow, "root"),
                (f"lower_arm.{side}", elbow, wrist, f"upper_arm.{side}"),
                (f"hand.{side}", wrist, head, f"lower_arm.{side}"),
            ]
        )
    rig = pack.armature("rig_" + ID, bones, root)
    for name, position in (
        ("socket_camera", (0, 0, 0)),
        ("socket_weapon_root", (0, 0.645, -0.390)),
        ("socket_vfx", (0, 0.820, -0.390)),
    ):
        pack.empty_socket(name, position, root)
    for side in fabric.SIDES:
        socket = pack.empty_socket(
            "socket_hand_" + side.lower(), point(side, (0, 0, 0)), root
        )
        socket.rotation_euler = (NEUTRAL[side] @ fabric.GRIP_BASIS[side]).to_euler()
    rig_procedural_character(ID, rig, first_person=True)
    return rig


def materials():
    mats = fabric.grain_materials()
    colors = {
        "twill": (0.098, 0.147, 0.119),
        "leather": (0.155, 0.088, 0.055),
        "rubber": (0.042, 0.056, 0.050),
        "binding": (0.42, 0.276, 0.133),
    }
    for name, value in colors.items():
        mat = mats[name]
        mat.diffuse_color = (*value, 1)
        mat.node_tree.nodes.get("Principled BSDF").inputs[
            "Base Color"
        ].default_value = (*value, 1)
    # Fine, irregular pebbled leather is baked to a tangent-space RGB texture.
    from mathutils import noise

    texture = bpy.data.images.new(
        "Field glove | pebbled leather normal", 128, 128, alpha=False
    )
    texture.colorspace_settings.name = "Non-Color"

    def height(x, y):
        # A periodic domain keeps the pebbled patch seamless across metacarpals.
        a = math.tau * x / 128
        b = math.tau * y / 128
        p = Vector(
            (
                math.cos(a) * 6.3 + math.cos(b) * 1.7,
                math.sin(a) * 6.3 + math.cos(b) * 2.1,
                math.sin(b) * 7.9,
            )
        )
        return noise.noise(p) + 0.27 * noise.noise(p * 2.1)

    heights = [[height(x, y) for x in range(128)] for y in range(128)]
    pixels = []
    for y in range(128):
        for x in range(128):
            n = Vector(
                (
                    0.73 * (heights[y][(x - 1) % 128] - heights[y][(x + 1) % 128]),
                    0.73 * (heights[(y - 1) % 128][x] - heights[(y + 1) % 128][x]),
                    1,
                )
            ).normalized()
            pixels.extend([0.5 + 0.5 * c for c in n] + [1])
    texture.pixels.foreach_set(pixels)
    texture.pack()
    tree = mats["leather"].node_tree
    tex = tree.nodes.new("ShaderNodeTexImage")
    tex.image = texture
    normal = tree.nodes.new("ShaderNodeNormalMap")
    normal.inputs["Strength"].default_value = 0.16
    tree.links.new(tex.outputs["Color"], normal.inputs["Color"])
    tree.links.new(
        normal.outputs["Normal"], tree.nodes.get("Principled BSDF").inputs["Normal"]
    )
    return mats


def sleeve(surfaces, side):
    """One continuous deltoid-to-cuff garment skin with a flexion zone at the elbow."""
    shoulder, elbow, wrist = arm_layout(side)
    upper, lower, hand = (
        name + "." + side for name in ("upper_arm", "lower_arm", "hand")
    )
    lengths = (0.336, 0.285)
    outward = Vector((1 if side == "R" else -1, 0, 0))
    arc = [
        (-0.052, 0.045, 0.048),
        (-0.026, 0.074, 0.076),
        (0.010, 0.090, 0.086),
        (0.047, 0.091, 0.082),
        (0.095, 0.079, 0.076),
        (0.145, 0.073, 0.069),
        (0.192, 0.070, 0.064),
        (0.246, 0.068, 0.062),
        (0.290, 0.056, 0.055),
        (0.317, 0.052, 0.051),
        (0.336, 0.055, 0.050),
        (0.355, 0.056, 0.051),
        (0.382, 0.060, 0.056),
        (0.411, 0.065, 0.060),
        (0.452, 0.064, 0.056),
        (0.491, 0.059, 0.052),
        (0.530, 0.052, 0.046),
        (0.555, 0.044, 0.038),
        (0.573, 0.039, 0.035),
        (0.583, 0.036, 0.033),
        (0.591, 0.035, 0.032),
        (0.596, 0.034, 0.030),
    ]
    centers, widths, depths, weights = [], [], [], []
    for length, width, depth in arc:
        if length <= lengths[0]:
            center = shoulder.lerp(elbow, length / lengths[0])
        else:
            center = elbow.lerp(wrist, (length - lengths[0]) / lengths[1])
        blend = min(1, max(0, (length - 0.281) / 0.109))
        w = fabric.mix_weights(upper, lower, blend * blend * (3 - 2 * blend))
        centers.append(center)
        widths.append(width)
        depths.append(depth)
        weights.append(w)
    fabric.tube(
        surfaces["twill"],
        centers,
        widths,
        depths,
        weights,
        guide=outward,
        sides=28,
        repeats=5,
        grain=0.035,
        shape=0.95,
        rim=False,
    )
    surfaces["twill"].cap(list(range(28)), True)
    opening = [p.copy() for p in surfaces["twill"].points[-28:]]
    # Two parallel, raised fell seams continue down the outside of the sleeve
    # and join the fitted forearm panel. Each stitch follows its source ring's weights.
    guide = outward.copy()
    frames = []
    for i, center in enumerate(centers):
        axis = (
            centers[min(i + 1, len(centers) - 1)] - centers[max(i - 1, 0)]
        ).normalized()
        guide = (guide - axis * guide.dot(axis)).normalized()
        frames.append((guide.copy(), axis.cross(guide)))
    for angle in (-0.74, -0.62):
        p = [
            centers[i]
            + u * ((widths[i] + 0.0007) * math.cos(angle))
            + v * ((depths[i] + 0.0007) * math.sin(angle))
            for i, (u, v) in enumerate(frames)
        ]
        fabric.tube(
            surfaces["rubber"],
            p[1:-3],
            [0.0009] * (len(p) - 4),
            [0.0009] * (len(p) - 4),
            weights[1:-3],
            sides=6,
        )
    panel = surfaces["rubber"]
    previous = None
    for i in range(12, 19):
        u, v = frames[i]
        width = (0.17, 0.46, 0.57, 0.58, 0.50, 0.38, 0.12)[i - 12]
        angles = [0.84 + width * (j / 6 - 1) for j in range(13)]
        p = [
            centers[i]
            + u * (widths[i] + 0.0015) * math.cos(a)
            + v * (depths[i] + 0.0015) * math.sin(a)
            for a in angles
        ]
        ids = panel.loop(p, weights[i])
        if previous:
            for j in range(12):
                panel.faces.append((previous[j], previous[j + 1], ids[j + 1], ids[j]))
                panel.face_uv.append(
                    ((j / 6, 0), ((j + 1) / 6, 0), ((j + 1) / 6, 1), (j / 6, 1))
                )
        previous = ids
    # Lightweight elbow reinforcement follows both weighted sides of the hinge.
    radial = (elbow - (shoulder + wrist) * 0.5).normalized()
    tangent = (wrist - shoulder).cross(radial).normalized()
    ids = range(7, 14)
    patches = [centers[i] + radial * (min(widths[i], depths[i]) * 0.95) for i in ids]
    fabric.tube(
        surfaces["rubber"],
        patches,
        [0.013, 0.031, 0.039, 0.042, 0.040, 0.029, 0.012],
        [0.003, 0.004, 0.006, 0.008, 0.006, 0.004, 0.002],
        [weights[i] for i in ids],
        guide=tangent,
        sides=20,
        shape=0.8,
    )
    # Raised transverse folds break differently on the outside of the elbow and the cuff.
    for i in (8, 9, 11, 15, 17, 18):
        axis = (centers[i + 1] - centers[i - 1]).normalized()
        side_axis = (outward - axis * axis.dot(outward)).normalized()
        side_perp = axis.cross(side_axis)
        coords = []
        for j in range(17):
            t = (j - 8) / 8
            angle = t * 1.42 + (0.45 if i % 2 else -0.6)
            coords.append(
                centers[i]
                + side_axis * widths[i] * math.cos(angle)
                + side_perp * depths[i] * math.sin(angle)
                + axis * (0.003 * math.sin(t * 3 + i))
            )
        radius = [0.0005 + 0.002 * math.sin(j * math.pi / 16) for j in range(17)]
        fabric.tube(
            surfaces["twill"], coords, radius, radius, [weights[i]] * 17, sides=8
        )
    return opening


def build_scene():
    rig = build_rig()
    mats = materials()
    source = ProjectHand()
    paths = {
        s: {
            d: fabric.smooth_path([point(s, v) for v in ps], 6)
            for d, ps in knuckle_paths(s).items()
        }
        for s in fabric.SIDES
    }
    fabric.finger_joints(rig, paths)
    markers = {}
    for side in fabric.SIDES:
        surfaces = {k: fabric.Surface() for k in mats}
        opening = sleeve(surfaces, side)
        fitted, fit = rig_last(rig, side, mats, source, paths[side])
        dorsal_panel(fit, rig, side, mats)
        wrist = arm_layout(side)[2]
        four = [paths[side][d][0] for d in DIGITS]
        middle = (four[0] + four[-1]) * 0.5
        dorsal = (middle - wrist).cross(four[0] - four[-1]).normalized() * (
            1 if side == "R" else -1
        )
        markers[side] = dict(
            wrist=list(wrist),
            palm=list(wrist.lerp(middle, 0.63)),
            dorsal=list(dorsal),
            knuckles={d: list(p[0]) for d, p in paths[side].items()},
            tips={d: list(p[-1]) for d, p in paths[side].items()},
        )
        garment = {
            material: surface.mesh(
                f"{ID}_lod0_{material}_{side.lower()}", rig, mats[material]
            )
            for material, surface in surfaces.items()
            if surface.faces
        }
        sew_cuff(fitted, garment["twill"], opening, rig, side, mats)
        shoulder, elbow, wrist = arm_layout(side)
        markers[side].update(
            shoulder=list(shoulder),
            elbow=list(elbow),
            grip=list(point(side, (0, 0, 0))),
        )
    author_glove_actions(ID, rig)
    animate_contacts(rig)
    return markers


def describe_glove(metadata):
    metadata.update(
        generated_by="tools/blender/a1_anatomical_arms.py",
        geometry_reference={
            "path": SOURCE.relative_to(Path(__file__).resolve().parents[2]).as_posix(),
            "sha256": hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
            "use": "Palm, thumb web and digital surface from the local Body primitive, fitted to the field glove.",
            "license": "original_project_asset",
        },
        visual_reference_note="Project human hand surface tailored as fitted field leather, with original woven sleeves and stitched panels.",
    )
    metadata["animation_clip_roles"].update({name: name for name in field_contacts()})


def build(output):
    markers = build_scene()
    pack.REPO_ROOT = output
    pack.SOURCE_ROOT = output / "assets/source/blender"
    pack.EXPORT_ROOT = output / "assets/export/gltf"
    pack.save_and_export(next(spec for spec in pack.ASSETS if spec.asset_id == ID))
    (output / "landmarks.json").write_text(
        json.dumps(
            {
                "space": "Blender rig-local before export root rotation, metres",
                "hands": markers,
            },
            indent=2,
        )
        + "\n"
    )


if __name__ == "__main__":
    root = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
    root.mkdir(parents=True, exist_ok=True)
    build(root)
