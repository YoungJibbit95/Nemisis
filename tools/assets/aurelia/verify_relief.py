"""Verify native relief, study ground cutouts, catalog and source textures."""

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

EXPECTED = {
    "env_aur_crater_study": (
        -1.8,
        "eb5ce41b37272e3f24e07514b8498002ab4fb0fb19a65a5ace7d977718ab453e",
    ),
    "env_aur_hill_study": (
        1.6,
        "8f54ded7b086480ec20ea61edfb8031f38020fe72040768596a06ee578591907",
    ),
}


def confined(root, relative):
    path = (root / relative).resolve()
    if not path.is_relative_to(root.resolve()):
        raise ValueError("path outside root")
    return path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("--catalog", type=Path)
    parser.add_argument("--source-root", type=Path)
    args = parser.parse_args()
    root = args.root.resolve()
    source = (args.source_root or root).resolve()
    catalog = json.loads(
        (args.catalog or root / "configs/assets/nemisis_assets.json").read_bytes()
    )
    rows = catalog["assets"] if isinstance(catalog, dict) else catalog
    by_id = {}
    for row in rows:
        if row["id"] in by_id:
            raise ValueError("duplicate catalog ID")
        by_id[row["id"]] = row
    world = json.loads(
        confined(root, "configs/maps/aurelia-relief-study.world.json").read_bytes()
    )
    assert world["schemaVersion"] == 3 and world["id"] == "aurelia-relief-study"
    objects = world["objects"]
    assert len({o["id"] for o in objects}) == len(objects)
    boxes = [o for o in objects if o["kind"] == "box"]
    assert len(boxes) == 5 and all(o.get("blocksMovement") is True for o in boxes)
    meshes = [o for o in objects if o["kind"] == "mesh"]
    assert len(meshes) == 2 and {o["assetId"] for o in meshes} == set(EXPECTED)
    for obj in meshes:
        name = obj["assetId"]
        center, expected_hash = EXPECTED[name]
        row = by_id[name]
        relative = "assets/generated/aurelia/" + name + ".glb"
        assert (
            row["kind"] == "mesh"
            and row["cooked"] == relative
            and row["source"] == "tools/assets/aurelia/relief.py"
        )
        path = confined(root, relative)
        data = path.read_bytes()
        assert row["estimated_bytes"] == len(data)
        assert data[:4] == b"glTF" and struct.unpack_from("<I", data, 8)[0] == len(data)
        length = struct.unpack_from("<I", data, 12)[0]
        doc = json.loads(data[20 : 20 + length])
        start = 28 + length
        primitive = doc["meshes"][0]["primitives"][0]

        def values(index, fmt, doc=doc, data=data, start=start):
            acc = doc["accessors"][index]
            view = doc["bufferViews"][acc["bufferView"]]
            width = struct.calcsize(fmt)
            return [
                struct.unpack_from(fmt, data, start + view["byteOffset"] + i * width)
                for i in range(acc["count"])
            ]

        pos = values(primitive["attributes"]["POSITION"], "<3f")
        normals = values(primitive["attributes"]["NORMAL"], "<3f")
        indices = values(primitive["indices"], "<I")
        assert (
            len(pos) == 4225
            and len(indices) == 24576
            and abs(pos[2112][1] - center) < 1e-5
        )
        assert all(abs(math.sqrt(sum(x * x for x in n)) - 1) < 1e-4 for n in normals)
        for k in range(0, len(indices), 3):
            a, b, c = (pos[indices[k + i][0]] for i in range(3))
            assert (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]) > 0
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        assert (
            meta["id"] == name
            and meta["export"] == relative
            and meta["category"] == "environment"
        )
        assert meta["source"] == row["source"] and meta["gameplay_forward_axis"] == "+Z"
        assert (
            meta["collision"] == "visual_only"
            and meta["sockets"] == []
            and meta["lods"] == []
        )
        assert (
            meta["external_assets"] == [meta["material_provenance"]["page"]]
            and meta["license"] == "Original Nemisis artwork"
            and meta["material_license"]
            == meta["material_provenance"]["license"]
            == "CC0-1.0"
        )
        assert hashlib.sha256(data).hexdigest() == meta["sha256"]
        assert meta["material_source_sha256"] == expected_hash
        assert (
            hashlib.sha256(
                confined(source, meta["material_asset"]).read_bytes()
            ).hexdigest()
            == expected_hash
        )
        assert obj["rotationDegrees"] == [0, 0, 0] and obj["scale"] == [1, 1, 1]
        bounds = [
            (
                min(p[i] for p in pos) + obj["position"][i],
                max(p[i] for p in pos) + obj["position"][i],
            )
            for i in range(3)
        ]
        assert all(
            abs(meta["dimensions_m"][i] - (bounds[i][1] - bounds[i][0])) < 1e-5
            for i in range(3)
        )
        for box in boxes:
            ext = [
                (
                    box["position"][i] - box["halfExtents"][i],
                    box["position"][i] + box["halfExtents"][i],
                )
                for i in range(3)
            ]
            assert not (
                min(bounds[0][1], ext[0][1]) - max(bounds[0][0], ext[0][0]) > 1e-5
                and min(bounds[2][1], ext[2][1]) - max(bounds[2][0], ext[2][0]) > 1e-5
            ), box["id"]
        # Every perimeter sample must touch the top of a ground box, leaving
        # the complete mesh footprint open while closing the cutout seam.
        for i in range(129):
            u = i / 128
            x = bounds[0][0] * (1 - u) + bounds[0][1] * u
            z = bounds[2][0] * (1 - u) + bounds[2][1] * u
            for px, pz in (
                (x, bounds[2][0]),
                (x, bounds[2][1]),
                (bounds[0][0], z),
                (bounds[0][1], z),
            ):
                assert any(
                    abs(b["position"][1] + b["halfExtents"][1] - obj["position"][1])
                    < 1e-5
                    and abs(px - b["position"][0]) <= b["halfExtents"][0] + 1e-5
                    and abs(pz - b["position"][2]) <= b["halfExtents"][2] + 1e-5
                    for b in boxes
                ), (px, pz)
        print(name, "center", pos[2112][1], "triangles", len(indices) // 3, "OK")


if __name__ == "__main__":
    main()
