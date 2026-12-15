"""Cook two original Aurelia produce props with embedded PBR maps."""

import argparse
import hashlib
import json
import struct
from pathlib import Path

from citrus_material import make_atlas
from citrus_shapes import basket_mesh, crate_mesh

KIT = Path("assets/generated/aurelia")
SOURCE = "tools/assets/aurelia/citrus.py"
MODELS = {
    "env_aur_citrus_crate": (
        crate_mesh,
        "Piazza | Timber crate with oranges",
        "oranges",
    ),
    "env_aur_lemon_basket": (
        basket_mesh,
        "Piazza | Wicker basket with lemons",
        "lemons",
    ),
}


def export_glb(name, mesh, textures):
    binary = bytearray()
    views = []
    accessors = []

    def store(data, target=None):
        binary.extend(bytes((-len(binary)) % 4))
        index = len(views)
        view = {"buffer": 0, "byteOffset": len(binary), "byteLength": len(data)}
        if target is not None:
            view["target"] = target
        views.append(view)
        binary.extend(data)
        return index

    def attribute(sequence, packing, kind, component, target, limits=None):
        fmt = struct.Struct(packing)
        data = b"".join(fmt.pack(*v) for v in sequence)
        record = {
            "bufferView": store(data, target),
            "componentType": component,
            "count": len(sequence),
            "type": kind,
        }
        if limits is not None:
            record["min"], record["max"] = limits
        accessors.append(record)
        return len(accessors) - 1

    bounds = [
        [operator(axis) for axis in zip(*mesh.positions)] for operator in (min, max)
    ]
    attributes = {
        "POSITION": attribute(mesh.positions, "<3f", "VEC3", 5126, 34962, bounds),
        "NORMAL": attribute(mesh.normals, "<3f", "VEC3", 5126, 34962),
        "TEXCOORD_0": attribute(mesh.uv, "<2f", "VEC2", 5126, 34962),
    }
    indices = attribute([(i,) for i in mesh.indices], "<H", "SCALAR", 5123, 34963)
    texture_names = (
        "Citrus base color",
        "Citrus tangent-space normal",
        "Citrus roughness",
    )
    pictures = [
        {"bufferView": store(data), "mimeType": mime, "name": label}
        for (data, mime), label in zip(textures, texture_names)
    ]
    material = {
        "name": "Aurelia citrus materials",
        "pbrMetallicRoughness": {
            "baseColorTexture": {"index": 0},
            "metallicRoughnessTexture": {"index": 2},
            "metallicFactor": 0,
            "roughnessFactor": 1,
        },
        "normalTexture": {"index": 1, "scale": 0.74},
    }
    gltf = {
        "asset": {"version": "2.0", "generator": "Nemisis Aurelia citrus"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}],
        "meshes": [
            {
                "name": name,
                "primitives": [
                    {"attributes": attributes, "indices": indices, "material": 0}
                ],
            }
        ],
        "materials": [material],
        "textures": [{"source": i, "sampler": 0} for i in range(len(pictures))],
        "samplers": [
            {"wrapS": 33071, "wrapT": 33071, "magFilter": 9729, "minFilter": 9987}
        ],
        "buffers": [{"byteLength": len(binary)}],
        "bufferViews": views,
        "accessors": accessors,
        "images": pictures,
    }
    document = json.dumps(gltf, separators=(",", ":"), allow_nan=False).encode()
    document += b" " * ((-len(document)) % 4)
    binary.extend(bytes((-len(binary)) % 4))
    return (
        struct.pack("<4sII", b"glTF", 2, 28 + len(document) + len(binary))
        + struct.pack("<I4s", len(document), b"JSON")
        + document
        + struct.pack("<I4s", len(binary), b"BIN\0")
        + binary
    )


def cook(output_root):
    destination = output_root / KIT
    destination.mkdir(parents=True, exist_ok=True)
    records = []
    textures = make_atlas()
    for name, (construct, display_name, keywords) in MODELS.items():
        mesh = construct()
        data = export_glb(name, mesh, textures)
        relative = KIT / f"{name}.glb"
        path = output_root / relative
        path.write_bytes(data)
        metadata = {
            "id": name,
            "name": display_name,
            "export": relative.as_posix(),
            "source": SOURCE,
            "category": "environment",
            "scale_meters": True,
            "origin": "base center, Y up",
            "license": "Original Nemisis artwork",
            "triangles": len(mesh.indices) // 3,
            "vertices": len(mesh.positions),
            "dimensions_m": [
                round(max(axis) - min(axis), 6) for axis in zip(*mesh.positions)
            ],
            "sha256": hashlib.sha256(data).hexdigest(),
            "material": "1024px embedded base color (sRGB), normal and roughness (linear)",
            "collision": "decoration; place on the existing authored counter collision",
        }
        path.with_suffix(".metadata.json").write_text(
            json.dumps(metadata, indent=2) + "\n", encoding="utf-8", newline="\n"
        )
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SOURCE,
                "cooked": relative.as_posix(),
                "streamable": True,
                "priority": 42,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "1k",
                    "market",
                    "citrus",
                    "produce",
                    keywords,
                    "basket" if keywords == "lemons" else "crate",
                    "category:Props/Market",
                ],
            }
        )
        print(name, metadata["triangles"], "triangles,", len(data), "bytes")
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output-root", type=Path, default=Path(__file__).resolve().parents[3]
    )
    parser.add_argument("--catalog-records", type=Path)
    args = parser.parse_args()
    records = cook(args.output_root)
    if args.catalog_records:
        args.catalog_records.write_text(
            json.dumps(records, indent=2) + "\n", encoding="utf-8", newline="\n"
        )


if __name__ == "__main__":
    main()
