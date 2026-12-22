"""Append authored M4 Idle and explicit developer locomotion compositions.

The first-person arms receive a tailored sleeve and field gloves. Skin weights,
palettes, inverse binds and source animation accessors retain their original
bytes. Blender is needed for authoring, not for reproducible CI/runtime cook.
"""

import argparse
import copy
import hashlib
import json
import math
from pathlib import Path
import struct

from asset_readiness_check import gltf_node_local_matrix, mat4_multiply, mat4_transform_origin
from cook_operator_lods import append_observer_lods
from cook_project_fps_candidate import runtime_player_frame
from project_field_sleeves import fit_sleeves
from project_iris import add_iris

ROOT = Path(__file__).resolve().parents[2]
POSE = ROOT / "assets/metadata/project_rifle_ready_pose.json"
ARMED_IDLE_POSE = ROOT / "assets/metadata/project_m4_armed_idle_pose.json"
GLOCK_GRIP_POSE = ROOT / "assets/metadata/project_glock_grip_pose.json"
WEAPON = "wpn_project_rifle_m4a1_ready_preview"
OBSERVER = "chr_project_male1_observer"


def require(value, message):
    if not value:
        raise ValueError(message)


def read(path):
    data = path.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20 : 20 + size]), bytearray(data[28 + size :])


def encode(doc, binary):
    doc["buffers"][0]["byteLength"] = len(binary)
    header = json.dumps(doc, separators=(",", ":")).encode()
    header += b" " * (-len(header) % 4)
    binary += b"\0" * (-len(binary) % 4)
    return (
        struct.pack("<III", 0x46546C67, 2, 28 + len(header) + len(binary))
        + struct.pack("<II", len(header), 0x4E4F534A)
        + header
        + struct.pack("<II", len(binary), 0x004E4942)
        + binary
    )


def matrix_rows(rows):
    require(len(rows) == 4 and all(len(r) == 4 for r in rows), "Expected affine 4x4 matrix")
    require(all(math.isfinite(x) for r in rows for x in r), "Nonfinite authoring matrix")
    require(rows[3] == [0, 0, 0, 1], "Expected affine last row")
    return [rows[r][c] for c in range(4) for r in range(4)]


def marker(doc, name, rows, parent=None):
    require(not any(n.get("name") == name for n in doc["nodes"]), "Duplicate authored socket")
    index = len(doc["nodes"])
    doc["nodes"].append({"name": name, "matrix": matrix_rows(rows)})
    if parent is None:
        doc["scenes"][doc.get("scene", 0)]["nodes"].append(index)
    else:
        doc["nodes"][parent].setdefault("children", []).append(index)


def append_ads_sight(doc, sight):
    # Aperture center on Sight_2 and crown of the front post in the LOD0 mesh.
    # The points belong to the hash-checked normalized weapon in metres.
    rear, front = sight["rear_aperture_m"], sight["front_post_tip_m"]
    require(len(rear) == len(front) == 3 and front[2] > rear[2],
            "Expected a forward physical ADS sight line")
    line = [b - a for a, b in zip(rear, front)]
    length = math.hypot(*line)
    z = [component / length for component in line]
    horizontal = math.hypot(z[0], z[2])
    x = [z[2] / horizontal, 0.0, -z[0] / horizontal]
    y = [z[1] * x[2], z[2] * x[0] - z[0] * x[2], -z[1] * x[0]]
    marker(doc, "socket_ads_sight", [[a, b, c, d] for a, b, c, d in zip(x, y, z, rear)] + [[0, 0, 0, 1]])


def validate_physical_contacts(pose, weapon_doc):
    """Reject exchanged anatomical/physical ownership before writing a GLB.

    The original M4 anchors are measured against its pistol handle/handguard;
    the import tests independently retain those actual geometry contracts.
    A name or camera-right X coordinate alone is not the ownership oracle.
    """
    nodes = weapon_doc["nodes"]
    parents = {child: i for i, node in enumerate(nodes) for child in node.get("children", [])}

    def world(i):
        local = gltf_node_local_matrix(nodes[i])
        return mat4_multiply(world(parents[i]), local) if i in parents else local

    anchors = {}
    for side, tolerance in (("R", .02), ("L", .01)):
        require(pose["palms"][side]["source_bone"] == "DEF-hand." + side,
                "Physical palm source must retain its actual anatomical deform hand")
        for rows in (pose["palms"][side]["matrix"], pose["weapon_contact_frames"][side]["matrix"]):
            matrix_rows(rows)
            a, b, c = ([rows[r][column] for r in range(3)] for column in range(3))
            determinant = (a[0] * (b[1] * c[2] - b[2] * c[1]) -
                           b[0] * (a[1] * c[2] - a[2] * c[1]) +
                           c[0] * (a[1] * b[2] - a[2] * b[1]))
            require(abs(determinant - 1) < 1e-5 and
                    all(abs(sum(x * y for x, y in zip(u, v)) - float(i == j)) < 1e-5
                        for i, u in enumerate((a, b, c)) for j, v in enumerate((a, b, c))),
                    "Physical palm/contact frame must be a proper rotation, never reflection/negative scale")
        matches = [i for i, node in enumerate(nodes) if node.get("name") == "socket_grip_" + side.lower()]
        require(len(matches) == 1, "Expected one actual measured weapon grip")
        anchor = mat4_transform_origin(world(matches[0]))
        contact = [row[3] for row in pose["weapon_contact_frames"][side]["matrix"][:3]]
        require(sum((x - y) ** 2 for x, y in zip(contact, anchor)) < tolerance * tolerance,
                "Anatomical " + side + " contact is not on its physical pistol/support grip")
        anchors[side] = contact
    require(anchors["L"][2] > anchors["R"][2] + .15,
            "Left support must remain forward of right firing contact along physical weapon +Z")


def rotation_xyzw(rows):
    """Quaternion for an authored proper orthonormal matrix, without rescaling."""
    a, b, c = rows[0][0], rows[1][1], rows[2][2]
    if a + b + c > 0:
        s = math.sqrt(1 + a + b + c) * 2
        q = [(rows[2][1] - rows[1][2]) / s, (rows[0][2] - rows[2][0]) / s,
             (rows[1][0] - rows[0][1]) / s, s / 4]
    else:
        i = max(range(3), key=lambda k: rows[k][k])
        j, k = (i + 1) % 3, (i + 2) % 3
        s = math.sqrt(1 + rows[i][i] - rows[j][j] - rows[k][k]) * 2
        q = [0., 0., 0., (rows[k][j] - rows[j][k]) / s]
        q[i], q[j], q[k] = s / 4, (rows[j][i] + rows[i][j]) / s, (rows[k][i] + rows[i][k]) / s
    length = math.sqrt(sum(x * x for x in q))
    return [x / length for x in q]


def append_clip(doc, binary, pose, name, animated_mount=False, duration=1.):
    names = {n.get("name"): i for i, n in enumerate(doc["nodes"])}

    def accessor(kind, rows):
        while len(binary) % 4:
            binary.append(0)
        offset = len(binary)
        for row in rows:
            binary.extend(struct.pack("<" + "f" * len(row), *row))
        view = len(doc["bufferViews"])
        doc["bufferViews"].append({"buffer": 0, "byteOffset": offset, "byteLength": len(binary) - offset})
        index = len(doc["accessors"])
        item = {"bufferView": view, "componentType": 5126, "count": len(rows), "type": kind}
        if kind == "SCALAR":
            item.update(min=[min(r[0] for r in rows)], max=[max(r[0] for r in rows)])
        doc["accessors"].append(item)
        return index

    clip = {"name": name, "channels": [], "samplers": []}
    time = accessor("SCALAR", [(0,), (duration,)])
    for name, authored in sorted(pose["joint_pose"].items()):
        require(name in names, f"Authored joint absent: {name}")
        q = authored["rotation_xyzw"]
        require(
            len(q) == 4 and all(math.isfinite(x) for x in q) and abs(sum(x * x for x in q) - 1) < 1e-5,
            f"Invalid rotation: {name}",
        )
        output = accessor("VEC4", [q, q])
        clip["channels"].append(
            {"sampler": len(clip["samplers"]), "target": {"node": names[name], "path": "rotation"}}
        )
        clip["samplers"].append({"input": time, "output": output, "interpolation": "LINEAR"})
    doc.setdefault("animations", []).append(clip)
    if animated_mount:
        # The same socket is a directly animated glTF node. Its bind/default
        # transform remains the Developer Ready mount for fallback clips.
        mount = pose["weapon_mount_local_matrix"]
        for path, kind, value in (("translation", "VEC3", [r[3] for r in mount[:3]]),
                                  ("rotation", "VEC4", rotation_xyzw(mount))):
            output = accessor(kind, [value, value])
            clip["channels"].append({"sampler": len(clip["samplers"]),
                                     "target": {"node": names["socket_rifle_ready"], "path": path}})
            clip["samplers"].append({"input": time, "output": output, "interpolation": "LINEAR"})


def multiply(a, b):
    x, y, z, w = a
    i, j, k, r = b
    return [w*i+x*r+y*k-z*j, w*j-x*k+y*r+z*i,
            w*k+x*j-y*i+z*r, w*r-x*i-y*j-z*k]


def axis_angle(axis, degrees):
    angle = math.radians(degrees) * 0.5
    return [component * math.sin(angle) for component in axis] + [math.cos(angle)]


def append_glock_grip(doc, binary, source_hinges, glock):
    nodes = {n["name"]: n for n in doc["nodes"] if "name" in n}
    keys = {}
    require(glock["fingers"].keys() == source_hinges.keys(), "Glock pose must include both complete hands")
    for identity, angles in glock["fingers"].items():
        side, finger = identity.split("/")
        axes = source_hinges[identity]
        require(len(angles) == 5 and all(0 <= v <= limit for v, limit in zip(angles, (110, 110, 85))) and
                abs(angles[3]) <= (60 if finger == "thumb" else 20) and
                abs(angles[4]) <= (60 if finger == "thumb" else 0), f"Invalid Glock finger angles: {identity}")
        for i, axis in enumerate(axes["gltf_hinge_axes_local"]):
            delta = axis_angle(axis, angles[i])
            if i == 0:
                delta = multiply(axis_angle(axes["gltf_mcp_abduction_axis_local"], angles[3]), delta)
                delta = multiply(axis_angle(axes["gltf_thumb_opposition_axis_local"], angles[4]), delta)
            joint = f"DEF-{finger}.{i+1:02}.{side}"
            rest = nodes[joint].get("rotation", [0, 0, 0, 1])
            rotation = multiply(rest, delta)
            length = math.hypot(*rotation)
            keys[joint] = {"rotation_xyzw": [component / length for component in rotation]}
    append_clip(doc, binary, {"joint_pose": keys}, glock["clip_name"])


def append_ready(doc, binary, pose, armed_idle, glock):
    names = {n.get("name"): i for i, n in enumerate(doc["nodes"])}
    append_glock_grip(doc, binary, armed_idle["finger_surface_goals"], glock)
    # Measured on the native support-hand skin against the displaced removable
    # mesh. Store bind-relative MCP adjustments in an ordinary glTF action.
    key = {}
    for digit, (x,y,z) in {
        "f_index": (10,1.5,4), "f_middle": (-20,0,10), "f_ring": (-30,0,0),
        "f_pinky": (6,-15.5,-4), "thumb": (-24,-10,1.5)
    }.items():
        joint = "DEF-" + digit + ".01.L"
        bind = doc["nodes"][names[joint]].get("rotation", [0,0,0,1])
        delta = multiply(axis_angle((0,0,1),z), multiply(axis_angle((0,1,0),y),axis_angle((1,0,0),x)))
        key[joint] = {"rotation_xyzw": multiply(bind,delta)}
    append_clip(doc,binary,{"joint_pose":key},"Project M4 Exchange Grip")
    append_clip(doc, binary, pose, "Developer Rifle Ready Idle")
    for side in ("R", "L"):
        marker(doc, "socket_palm_" + side.lower(), pose["palms"][side]["matrix"], names["DEF-hand." + side])
    require(pose["weapon_mount_parent"] in names, "Authored chest mount parent is missing")
    marker(doc, "socket_rifle_ready", pose["weapon_mount_local_matrix"], names[pose["weapon_mount_parent"]])
    mount = doc["nodes"][-1]
    del mount["matrix"]
    mount.update(translation=[r[3] for r in pose["weapon_mount_local_matrix"][:3]],
                 rotation=rotation_xyzw(pose["weapon_mount_local_matrix"]))
    append_clip(doc, binary, armed_idle, "Project M4 Armed Idle", animated_mount=True)
    for source_hint, name in (("walk", "Developer Rifle Ready Walk Composition"),
                              ("run", "Developer Rifle Ready Run Composition")):
        source = next(a for a in doc["animations"] if source_hint in a["name"].lower())
        duration = max(doc["accessors"][s["input"]]["max"][0] for s in source["samplers"])
        append_clip(doc, binary, pose, name, animated_mount=True, duration=duration)
        composed = doc["animations"][-1]
        masked = {names[n] for n in pose["joint_pose"]}
        for channel in source["channels"]:
            if channel["target"]["path"] == "rotation" and channel["target"]["node"] in masked:
                continue
            composed["channels"].append({"sampler": len(composed["samplers"]),
                                         "target": dict(channel["target"])})
            composed["samplers"].append(dict(source["samplers"][channel["sampler"]]))


def fit_field_kit(doc, binary):
    def append_view(data):
        binary.extend(b"\0" * (-len(binary) % 4))
        index = len(doc["bufferViews"])
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(data)})
        binary.extend(data)
        return index

    jacket = next(p for p in doc["meshes"][0]["primitives"] if doc["materials"][p["material"]]["name"] == "Jacket")
    positions, normals = fit_sleeves(doc, binary, jacket["attributes"])
    for channel, rows in (("POSITION", positions), ("NORMAL", normals)):
        view = append_view(b"".join(struct.pack("<3f", *row) for row in rows))
        accessor = {"bufferView": view, "componentType": 5126, "type": "VEC3", "count": len(rows)}
        if channel == "POSITION":
            accessor.update(min=list(map(min, zip(*rows))), max=list(map(max, zip(*rows))))
        jacket["attributes"][channel] = len(doc["accessors"])
        doc["accessors"].append(accessor)

    cloth = doc["materials"][jacket["material"]]
    cloth["normalTexture"]["scale"] = .24
    cloth_pbr = cloth["pbrMetallicRoughness"]
    cloth_pbr.pop("metallicRoughnessTexture", None)
    cloth_pbr.update(roughnessFactor=.91, metallicFactor=0.)
    body = next(m for m in doc["materials"] if m["name"] == "Body")
    pbr = body["pbrMetallicRoughness"]
    for slot, filename, mime in ((cloth_pbr["baseColorTexture"], "field_sleeves.jpg", "image/jpeg"),
                                 (pbr["baseColorTexture"], "field_gloves.jpg", "image/jpeg"),
                                 (body["normalTexture"], "field_gloves_normal.png", "image/png")):
        texture = doc["textures"][slot["index"]]
        data = (ROOT / "assets/generated/helion_rifle" / filename).read_bytes()
        doc["images"][texture["source"]] = {"name": Path(filename).stem, "mimeType": mime,
                                            "bufferView": append_view(data)}
    body["name"] = "Helion Field Gloves"
    body.pop("emissiveFactor", None)
    body.pop("emissiveTexture", None)
    pbr.pop("metallicRoughnessTexture", None)
    pbr.update(roughnessFactor=.77, metallicFactor=.04)


def cook(candidate):
    pose = json.loads(POSE.read_text(encoding="utf-8"))
    armed_idle = json.loads(ARMED_IDLE_POSE.read_text(encoding="utf-8"))
    glock = json.loads(GLOCK_GRIP_POSE.read_text(encoding="utf-8"))
    require(
        all(pose["weapon_model_transform"][r][c] == float(r == c) for r in range(3) for c in range(3)),
        "Ready mount currently requires authored identity rotation",
    )
    character = ROOT / "assets/processed/normalized/project_assets/chr_project_male1.glb"
    weapon = ROOT / "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"
    for path, key in ((character, "source_character_sha256"), (weapon, "weapon_sha256")):
        require(hashlib.sha256(path.read_bytes()).hexdigest() == pose[key], "Authored source hash changed")
        require(armed_idle[key] == pose[key], "Armed Idle must retain the same original geometry/rig source")
    validate_physical_contacts(pose, read(weapon)[0])
    validate_physical_contacts(armed_idle, read(weapon)[0])
    outputs = {}
    manifest = json.loads((candidate / "preview_assets.json").read_text())
    report = json.loads((candidate / "report.json").read_text())
    for name in ("arms", "body"):
        require(
            hashlib.sha256((candidate / (name + "_runtime.glb")).read_bytes()).hexdigest()
            == report["runtime_player_frames"][name]["sha256"],
            "Stale/modified runtime candidate",
        )
        doc, binary = read(candidate / (name + "_runtime.glb"))
        append_ready(doc, binary, pose, armed_idle, glock)
        if name == "arms":
            fit_field_kit(doc, binary)
        outputs[name + "_ready.glb"] = encode(doc, binary)
        asset_id = f"chr_project_male1_fp_{name}_preview"
        asset = next(a for a in manifest["assets"] if a["id"] == asset_id)
        asset["cooked"] = f"project-fps-candidate/{name}_ready.glb"
        metadata = json.loads((candidate / (name + "_runtime.metadata.json")).read_text())
        metadata.update(
            export=asset["cooked"], status="authored M4 Armed Idle; locomotion and GPU acceptance pending"
        )
        metadata["sockets"] += ["socket_palm_r", "socket_palm_l", "socket_rifle_ready"]
        outputs[name + "_ready.metadata.json"] = (json.dumps(metadata, indent=2) + "\n").encode()
    # The full observer mesh retains head, hair and all weights. Use the same
    # offline world frame, anatomical palms and held clips as the FPS subsets.
    original, _ = read(character)
    observer_bytes, _ = runtime_player_frame(original, character.read_bytes())
    size = struct.unpack_from("<I", observer_bytes, 12)[0]
    observer = json.loads(observer_bytes[20:20 + size])
    observer_binary = bytearray(observer_bytes[28 + size:])
    append_ready(observer, observer_binary, pose, armed_idle, glock)
    append_observer_lods(observer, observer_binary, character)
    outputs["observer_ready.glb"] = encode(observer, observer_binary)
    cooked_observer = "project-fps-candidate/observer_ready.glb"
    manifest["assets"].append({
        "id": OBSERVER, "kind": "mesh", "source": report["source"]["path"],
        "cooked": cooked_observer, "streamable": False,
    })
    observer_metadata = json.loads((candidate / "body_runtime.metadata.json").read_text())
    observer_metadata.update(id=OBSERVER, export=cooked_observer,
                             status="Full observer character with shared anatomical weapon contacts")
    observer_metadata["sockets"] += ["socket_palm_r", "socket_palm_l", "socket_rifle_ready"]
    outputs["observer_ready.metadata.json"] = (json.dumps(observer_metadata, indent=2) + "\n").encode()

    doc, binary = read(weapon)
    # Only the ready variant wears the Helion service finish. Preserve the
    # original geometry, UVs, sockets and authored roughness/edge-wear texture.
    finish = ROOT / "assets/generated/helion_rifle"
    for image_name, filename, mime in (("M4A1_Height", "rifle_normal.png", "image/png"),
                                       ("M4A1_Base_Color", "rifle_graphite.jpg", "image/jpeg")):
        image = next(entry for entry in doc["images"] if entry["name"] == image_name)
        pixels = (finish / filename).read_bytes()
        binary.extend(b"\0" * (-len(binary) % 4))
        image.update(name=Path(filename).stem, mimeType=mime, bufferView=len(doc["bufferViews"]))
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(pixels)})
        binary.extend(pixels)
    doc["materials"][0]["pbrMetallicRoughness"]["metallicFactor"] = 0.32
    for side in ("R", "L"):
        # Correct the physical R contact orientation/heel in the existing marker.
        # Developer fallback clips also use this frame and are not visually
        # accepted; no duplicate runtime grip owner or per-clip marker API.
        # The field glove wraps the rear third of the handguard; the fitted
        # contact was measured on the deformed glove and actual rail surface.
        contact = armed_idle["field_support_contact"] if side == "L" else armed_idle["weapon_contact_frames"][side]
        marker(doc, "socket_palm_contact_" + side.lower(), contact["matrix"])
    saddle = armed_idle["field_support_contact"]
    surface = [row.copy() for row in saddle["matrix"]]
    for row, position in zip(surface, saddle["surface_position"]):
        row[3] = position
    marker(doc, "socket_field_support_surface", surface)
    # Measured underside of the modeled removable pack. Rotate the supporting
    # palm across its long axis as it moves from fore-end to the pack.
    marker(doc, "socket_reload_l", [[1,0,0,.0005],[0,1,0,-.10770815],[0,0,1,.124],[0,0,0,1]])
    append_ads_sight(doc, armed_idle["ads_sight"])
    outputs["rifle_ready.glb"] = encode(doc, binary)
    cooked = "project-fps-candidate/rifle_ready.glb"
    manifest["assets"].append(
        {
            "id": WEAPON,
            "kind": "mesh",
            "source": str(weapon.relative_to(ROOT)).replace("\\", "/"),
            "cooked": cooked,
            "streamable": False,
        }
    )
    metadata = {
        "id": WEAPON,
        "source": manifest["assets"][-1]["source"],
        "export": cooked,
        "category": "weapon",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "sockets": ["socket_muzzle", "socket_palm_contact_r", "socket_palm_contact_l", "socket_ads_sight", "socket_reload_l"],
        "collision": "none",
        "license": "original_project_asset",
        "generated_by": "tools/assets/cook_project_rifle_ready.py",
    }
    outputs["rifle_ready.metadata.json"] = (json.dumps(metadata, indent=2) + "\n").encode()
    # Keep the canonical Ready mesh for contact and animation regressions.
    # Only the presentation override in this manifest selects the Iris variant.
    iris = copy.deepcopy(doc)
    payload = bytearray(binary)
    art = Path("assets/generated/iris")
    visual = add_iris(iris, payload, ROOT / art / "prop_iris_holographic_sight_finish.glb")
    export = "project-fps-candidate/iris_ready.glb"
    manifest["assets"][-1]["cooked"] = export
    iris_metadata = {
        **metadata,
        "export": export,
        "visual": visual,
        "modifications": iris["asset"]["extras"]["iris"]["changes"],
        "license": "original_project_asset + CC BY 4.0",
        "credits": "assets/project_assets/iris/CREDITS.md",
        "attribution": "Holographic Sight by vinish.dev, adapted for Nemisis",
        "external_assets": ["https://vinish.dev/free-3d-models/ammo-scopes-and-attachments"],
        "license_url": "https://creativecommons.org/licenses/by/4.0/",
    }
    outputs["iris_ready.glb"] = encode(iris, payload)
    outputs["iris_ready.metadata.json"] = (json.dumps(iris_metadata, indent=2) + "\n").encode()
    outputs["ready_assets.json"] = (json.dumps(manifest, indent=2) + "\n").encode()
    return outputs


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate-dir", type=Path, required=True)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for name, data in cook(args.candidate_dir).items():
        path = args.candidate_dir / name
        if args.check:
            require(path.read_bytes() == data, f"Stale Ready variant: {path}")
        else:
            path.write_bytes(data)
    print(
        "M4 equipped compositions cooked with fitted first-person sleeves, gloves and original skin palettes"
    )
