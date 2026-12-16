"""Validate Passeggio GLBs and authored metadata before registration."""

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path


def verify_passeggio(root):
    root = Path(root)
    rows_path = root / "rows.json"
    if rows_path.exists():
        rows = json.loads(rows_path.read_bytes())
    else:
        records = json.loads(
            (root / "configs/assets/nemisis_assets.json").read_bytes()
        )["assets"]
        rows = [r for r in records if r["id"].startswith("env_aur_passeggio_")]
    assert len(rows) == 7 and len({r["id"] for r in rows}) == 7
    for row in rows:
        raw = (root / row["cooked"]).read_bytes()
        meta = json.loads(
            (root / row["cooked"]).with_suffix(".metadata.json").read_bytes()
        )
        assert (
            meta["id"] == row["id"]
            and meta["sha256"] == hashlib.sha256(raw).hexdigest()
        )
        assert (
            row["estimated_bytes"] == len(raw)
            and meta["license"] == "Original Nemisis artwork"
        )
        magic, version, total, n, kind = struct.unpack_from("<4sIII4s", raw)
        assert (magic, version, total, kind) == (b"glTF", 2, len(raw), b"JSON")
        doc = json.loads(raw[20 : 20 + n])
        binary = memoryview(raw)[28 + n :]
        assert struct.unpack_from("<I4s", raw, 20 + n) == (len(binary), b"BIN\0")
        mesh = doc["meshes"][0]["primitives"][0]
        attrs = mesh["attributes"]

        def read(index, fmt, doc=doc, binary=binary):
            acc = doc["accessors"][index]
            view = doc["bufferViews"][acc["bufferView"]]
            start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
            size = struct.calcsize(fmt)
            assert start + size * acc["count"] <= len(binary)
            return list(
                struct.iter_unpack(fmt, binary[start : start + size * acc["count"]])
            )

        pos = read(attrs["POSITION"], "<3f")
        norm = read(attrs["NORMAL"], "<3f")
        uv = read(attrs["TEXCOORD_0"], "<2f")
        assert len(pos) == len(norm) == len(uv)
        assert all(
            all(math.isfinite(x) for x in p + n + t) and abs(math.hypot(*n) - 1) < 1e-3
            for p, n, t in zip(pos, norm, uv)
        )
        accessor = doc["accessors"][mesh["indices"]]
        indices = read(
            mesh["indices"], "<I" if accessor["componentType"] == 5125 else "<H"
        )
        assert (
            len(indices) % 3 == 0
            and max(i[0] for i in indices) < len(pos)
            and len(indices) // 3 == meta["triangles"]
        )
        dims = [max(v) - min(v) for v in zip(*pos)]
        assert all(abs(a - b) < 0.0001 for a, b in zip(dims, meta["dimensions_m"]))
        assert min(p[1] for p in pos) > -0.001
        assert len(doc["images"]) == 3 and len(doc["materials"]) == 1
        print(row["id"], len(indices) // 3, meta["dimensions_m"])

    scene = root / "configs/maps/aurelia-study.world.json"
    if scene.exists():
        verify_street_furniture(root, json.loads(scene.read_bytes())["objects"], rows)


def verify_street_furniture(root, objects, rows):
    """The ponds and flowers have different pivots. Check visible water height."""
    by_id = {o["id"]: o for o in objects}
    for row in rows:
        assert any(o.get("assetId") == row["id"] for o in objects), row["id"]
    pond = by_id["aur-lago"]
    file = root / "assets/generated/aurelia" / (pond["assetId"] + ".glb")
    raw = file.read_bytes()
    size = struct.unpack_from("<I", raw, 12)[0]
    doc = json.loads(raw[20 : 20 + size])
    attr = doc["meshes"][0]["primitives"][0]["attributes"]
    height = doc["accessors"][attr["POSITION"]]["max"][1]
    level = pond["position"][1] + pond["scale"][1] * height
    pads = [o for o in objects if o.get("assetId") == "env_aur_passeggio_ninfee"]
    assert pads and all(level <= o["position"][1] <= level + 0.006 for o in pads)
    for o in objects:
        if o.get("assetId") == "env_aur_passeggio_panca":
            for piece in ("seduta", "spalliera"):
                assert by_id[o["id"] + "-" + piece]["blocksMovement"]
        if o.get("assetId") == "env_aur_passeggio_tenda":
            assert o["position"][1] > 2.2, "awning below pedestrian clearance"


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("root", type=Path)
    verify_passeggio(p.parse_args().root)
