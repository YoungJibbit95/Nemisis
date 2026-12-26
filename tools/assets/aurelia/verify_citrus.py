"""Check the packed citrus GLBs and, optionally, their staged world placements."""

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

KIT = Path("assets/generated/aurelia")
IDS = {"env_aur_citrus_crate", "env_aur_lemon_basket"}


def require(condition, label):
    if not condition:
        raise AssertionError(label)


def image_size(payload, mime):
    if mime == "image/png" and payload.startswith(b"\x89PNG\r\n\x1a\n"):
        require(payload[12:16] == b"IHDR", "PNG requires an IHDR")
        return struct.unpack_from(">II", payload, 16)
    if (
        mime == "image/jpeg"
        and payload.startswith(b"\xff\xd8")
        and payload.endswith(b"\xff\xd9")
    ):
        start = 2
        while start + 8 < len(payload) and payload[start] == 255:
            marker = payload[start + 1]
            length = struct.unpack_from(">H", payload, start + 2)[0]
            require(length >= 2, "invalid JPEG segment length")
            if marker in (0xC0, 0xC1, 0xC2):
                height, width = struct.unpack_from(">HH", payload, start + 5)
                return width, height
            start += 2 + length
    raise AssertionError(f"unrecognized image {mime}")


def verify_asset(root, name):
    path = root / KIT / f"{name}.glb"
    require(path.is_file(), f"missing cooked asset {name}")
    data = path.read_bytes()
    meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
    require(meta["sha256"] == hashlib.sha256(data).hexdigest(), f"{name} digest")
    require(
        struct.unpack_from("<4sII", data) == (b"glTF", 2, len(data)),
        f"{name} GLB header",
    )
    size, tag = struct.unpack_from("<I4s", data, 12)
    start = 28 + size
    subject = json.loads(data[20 : 20 + size])
    require(tag == b"JSON" and data[start - 4 : start] == b"BIN\0", f"{name} chunks")
    require(
        len(subject["nodes"]) == len(subject["meshes"]) == 1, f"{name} resource count"
    )
    (primitive,) = subject["meshes"][0]["primitives"]
    pos, normal, uv = (
        subject["accessors"][primitive["attributes"][key]]
        for key in ("POSITION", "NORMAL", "TEXCOORD_0")
    )
    count = pos["count"]
    indices = subject["accessors"][primitive["indices"]]
    require(
        indices["count"] == 3 * meta["triangles"] <= 22500, f"{name} triangle budget"
    )
    require(count == normal["count"] == uv["count"], f"{name} vertex counts")
    require(
        abs(pos["min"][1]) < 1e-5 and 0.18 < pos["max"][1] < 0.44,
        f"{name} base and height",
    )
    require(subject["nodes"][0] == {"mesh": 0}, f"{name} baked transforms")
    require(not subject.get("skins"), f"{name} static mesh")
    views = subject["bufferViews"]

    def content(accessor):
        view = views[accessor["bufferView"]]
        offset = view["byteOffset"]
        return data[start + offset : start + offset + view["byteLength"]]

    require(
        all(i < count for (i,) in struct.iter_unpack("<H", content(indices))),
        f"{name} index range",
    )
    require(
        all(
            abs(math.hypot(*p) - 1) < 0.001
            for p in struct.iter_unpack("<3f", content(normal))
        ),
        f"{name} normals",
    )
    require(
        all(
            0 <= u <= 1 and 0 <= v <= 1
            for u, v in struct.iter_unpack("<2f", content(uv))
        ),
        f"{name} UVs",
    )
    (material,) = subject["materials"]
    channels = (
        material["pbrMetallicRoughness"]["baseColorTexture"],
        material["normalTexture"],
        material["pbrMetallicRoughness"]["metallicRoughnessTexture"],
    )
    for binding in channels:
        image = subject["images"][subject["textures"][binding["index"]]["source"]]
        embedded = content(image)
        require(
            image_size(embedded, image["mimeType"]) == (1024, 1024),
            f"{name} image resolution",
        )
    return pos["min"], pos["max"]


def blocking(objects):
    return [
        obj
        for obj in objects
        if obj["kind"] == "box" and obj.get("blocksMovement", True)
    ]


def table_support(root, basket, table):
    """Test the actual woven base against a scanned bistro top, in world space."""
    from verify_giardino import parse_glb

    def triangles(item):
        pitch, yaw, roll = item["rotationDegrees"]
        require(not pitch and not roll and min(item["scale"]) > 0, "upright display")
        sn, cs = math.sin(math.radians(yaw)), math.cos(math.radians(yaw))
        sx, sy, sz = item["scale"]
        x, y, z = item["position"]
        doc, views = parse_glb((root / KIT / (item["assetId"] + ".glb")).read_bytes())
        (primitive,) = doc["meshes"][0]["primitives"]
        pos = doc["accessors"][primitive["attributes"]["POSITION"]]
        idx = doc["accessors"][primitive["indices"]]
        require(idx["componentType"] in (5123, 5125) and pos["componentType"] == 5126, "display encoding")
        points = [(x+cs*u*sx+sn*w*sz, y+v*sy, z-sn*u*sx+cs*w*sz)
                  for u, v, w in struct.iter_unpack("<3f", views[pos["bufferView"]])]
        fmt = "<3H" if idx["componentType"] == 5123 else "<3I"
        for i, j, k in struct.iter_unpack(fmt, views[idx["bufferView"]]):
            yield points[i], points[j], points[k]

    def height(p, a, b, c):
        # Barycentric coordinates in the horizontal projection.
        dx, dz = p[0]-a[0], p[2]-a[2]
        bx, bz = b[0]-a[0], b[2]-a[2]
        cx, cz = c[0]-a[0], c[2]-a[2]
        area = bx*cz - bz*cx
        if abs(area) > 1e-10:
            u, v = (dx*cz-dz*cx)/area, (bx*dz-bz*dx)/area
            if min(u, v, 1-u-v) >= -1e-6:
                return a[1] + u*(b[1]-a[1]) + v*(c[1]-a[1])
        return -math.inf

    base = {p for tri in triangles(basket) for p in tri if p[1] < basket["position"][1]+.002}
    top = [tri for tri in triangles(table) if max(p[1] for p in tri) >= basket["position"][1]-.005]
    return bool(base) and all(
        abs(p[1]-max((height(p, *tri) for tri in top), default=-math.inf)) < .005 for p in base
    )


def verify_world(root, baseline, bounds):
    world = Path("configs/maps/aurelia-study.world.json")
    after = json.loads((root / world).read_bytes())["objects"]
    by_id = {obj["id"]: obj for obj in after}
    require(len(by_id) == len(after), "object IDs")
    obstacles = blocking(after)
    if baseline:
        before = json.loads((baseline / world).read_bytes())["objects"]
        require(blocking(before) == obstacles, "movement blocking boxes changed")
        for obj in before:
            if obj["name"] == "Mercato | Produce":
                require(
                    by_id[obj["id"]]["assetId"] in IDS, f"{obj['id']} was not replaced"
                )
            else:
                require(by_id.get(obj["id"]) == obj, f"unrelated edit to {obj['id']}")
    tables = [
        o for o in after if o["name"] in ("Market stall counter", "Mercato | Vendor")
    ]
    bistro = [o for o in after if o.get("assetId") == "env_aur_bistro_table"]
    citrus = [o for o in after if o.get("assetId") in IDS]
    require(len(citrus) >= 30, "stand coverage")
    for obj in citrus:
        x, y, z = obj["position"]
        lo, hi = bounds[obj["assetId"]]
        angle = math.radians(obj["rotationDegrees"][1])
        sn, cs = math.sin(angle), math.cos(angle)
        corners = [
            (x + cs * u + sn * v, z - sn * u + cs * v)
            for u in (lo[0], hi[0])
            for v in (lo[2], hi[2])
        ]
        seated = []
        for table in tables:
            tx, ty, tz = table["position"]
            rx, ry, rz = table["halfExtents"]
            if abs(y - (ty + ry)) < 0.0001 and all(
                abs(u - tx) <= rx and abs(v - tz) <= rz for u, v in corners
            ):
                seated.append(table)
        if obj["assetId"] == "env_aur_lemon_basket":
            seated.extend(t for t in bistro if math.dist((x, z), t["position"][::2]) < 1 and
                          table_support(root, obj, t))
        require(len(seated) == 1, f"{obj['id']} needs a single supporting surface")
        require(obj["scale"] == [1, 1, 1] and obj["kind"] == "mesh", obj["id"])
        for obstacle in obstacles:
            if obstacle == seated[0]:
                continue
            ox, oy, oz = obstacle["position"]
            rx, ry, rz = obstacle["halfExtents"]
            if oy + ry <= y or oy - ry >= y + hi[1]:
                continue
            require(
                max(p[0] for p in corners) <= ox - rx
                or min(p[0] for p in corners) >= ox + rx
                or max(p[1] for p in corners) <= oz - rz
                or min(p[1] for p in corners) >= oz + rz,
                f"{obj['id']} intersects {obstacle['id']}",
            )
    entries = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
        "assets"
    ]
    entries = [e for e in entries if e["id"] in IDS]
    require(len(entries) == 2, "citrus catalog")
    for entry in entries:
        require(
            entry["estimated_bytes"] == (root / entry["cooked"]).stat().st_size,
            entry["id"],
        )
    print(f"{len(citrus)} citrus props supported by counters or tables")


def verify_citrus(root, baseline=None, *, check_world=True):
    """Validate embedded assets and optional scene overlay without Pillow or NumPy."""
    bounds = {name: verify_asset(root, name) for name in sorted(IDS)}
    if check_world:
        verify_world(root, baseline, bounds)
    return bounds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--root", type=Path, default=Path(__file__).resolve().parents[3]
    )
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    verify_citrus(args.root, args.baseline)
    print("Citrus GLB verification passed")


if __name__ == "__main__":
    main()
