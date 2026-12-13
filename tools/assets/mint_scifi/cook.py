"""Rebuild the decorative Mint kit from verified GLBs with the Nemisis GLB writer."""

import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from cook_frontier_kit import GROUND, Mesh, SPEC, write_mesh

ROOT = Path(__file__).resolve().parents[3]
KIT = Path("assets/generated/mint_scifi")
SOURCE = "tools/assets/mint_scifi/cook.py"


def write_json(path, data):
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8", newline="\n")


def verified_source(item, cache, download):
    if not re.fullmatch(r"prop_mint_[a-z0-9_]+", item["id"]):
        raise ValueError("Invalid Mint asset identifier")
    path = cache / (item["id"] + ".glb")
    if download and not path.exists():
        if not re.fullmatch(r"https://cdn\.mint\.gg/owned-artifacts/[a-f0-9]{64}", item["download"]):
            raise ValueError("Unexpected Mint CDN URL")
        data = subprocess.check_output([
            "curl", "--disable", "--fail", "--silent", "--show-error", "--location",
            "--proto", "=https", "--proto-redir", "=https", "--max-redirs", "4",
            "--max-time", "60", "--max-filesize", str(item["bytes"]), item["download"],
        ])
    else:
        data = path.read_bytes()
    if len(data) != item["bytes"] or hashlib.sha256(data).hexdigest() != item["sha256"]:
        raise ValueError(f"{path.name}: source digest changed, review before recooking")
    if not path.exists():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return data


def maps(images):
    # All twelve originals use JPEG base color, packed metallic/roughness and normal.
    result = []
    for channel in ("diffuse", "normal", "orm"):
        with Image.open(io.BytesIO(images[channel]), formats=["JPEG"]) as image:
            if image.mode != "RGB" or image.size != (2048, 2048):
                raise ValueError(f"Unexpected image format for {channel}")
            image = image.resize((1024, 1024), Image.Resampling.LANCZOS)
            if channel == "normal":
                unit = np.asarray(image, dtype=np.float32) / 127.5 - 1
                unit /= np.maximum(1e-6, np.linalg.norm(unit, axis=2, keepdims=True))
                image = Image.fromarray(np.rint((unit + 1) * 127.5).astype("uint8"))
            buffer = io.BytesIO()
            image.save(buffer, "JPEG", quality=92, subsampling=0)
            result.append((buffer.getvalue(), "image/jpeg"))
    return result


def cook(item, source, output):
    # This is a fixed-layout cook for the hash-pinned originals, not a general importer.
    length = struct.unpack_from("<I", source, 12)[0]
    doc = json.loads(source[20:20 + length])
    binary = memoryview(source)[28 + length:]

    def view(index):
        desc = doc["bufferViews"][index]
        start = desc.get("byteOffset", 0)
        return binary[start:start + desc["byteLength"]]

    positions = np.frombuffer(view(0), "<f4").reshape(-1, 3)
    normals = np.frombuffer(view(1), "<f4").reshape(-1, 3)
    uv = np.frombuffer(view(2), "<f4").reshape(-1, 2)
    triangles = np.frombuffer(view(3), "<u4").reshape(-1, 3)
    if (len(triangles) != item["triangles"] or triangles.max() >= len(positions) or
            len(positions) != len(normals) or len(positions) != len(uv) or
            not all(np.isfinite(a).all() for a in (positions, normals, uv))):
        raise ValueError(f"Invalid source geometry: {item['id']}")
    a, b, c = positions[triangles].transpose(1, 0, 2)
    keep = np.linalg.norm(np.cross(b - a, c - a), axis=1) > 1e-10
    low, high = positions.min(axis=0), positions.max(axis=0)
    pivot = (low + high) / 2
    pivot[1] = low[1]
    positions = (positions - pivot) * (item["span_m"] / (high - low).max())
    mesh = Mesh(bevels=False)
    mesh.batches[GROUND] = (positions, normals, uv, triangles[keep].ravel().tolist())
    images = {image["name"]: view(image["bufferView"]) for image in doc["images"]}
    name = item["id"]
    path = KIT / (name + ".glb")
    count = write_mesh(output / path, mesh, SPEC, {GROUND: maps(images)})
    write_json((output / path).with_suffix(".metadata.json"), dict(
        id=name, category="environment", source=SOURCE, export=path.as_posix(),
        scale_meters=True, runtime_up_axis="Y", gameplay_forward_axis="+Z",
        origin="base_center", dimensions_m=np.ptp(positions, axis=0).tolist(),
        collision="visual_only", sockets=[], lods=[], near_triangles=count,
        license="CC0-1.0", external_assets=[item["page"]],
        sha256=hashlib.sha256((output / path).read_bytes()).hexdigest()))
    return dict(id=name, kind="mesh", source=SOURCE, cooked=path.as_posix(),
                streamable=True, priority=40, estimated_bytes=(output / path).stat().st_size,
                tags=["environment", "prop", "scifi", "mint", "cc0", *item["tags"]])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/mint-cache")
    parser.add_argument("--download", action="store_true", help="Fetch missing originals via curl")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--records", type=Path)
    args = parser.parse_args()
    manifest = json.loads(Path(__file__).with_name("sources.json").read_text(encoding="utf-8"))
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    records = []
    for item in manifest["models"]:
        record = cook(item, verified_source(item, args.cache, args.download), args.output_root)
        records.append(record)
        print(record["id"], record["estimated_bytes"])
    if args.records:
        write_json(args.records, records)


if __name__ == "__main__":
    main()
