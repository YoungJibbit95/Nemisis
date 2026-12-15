"""Cook Y-up offline relief from NovaCore's radial terrain OBJ exporter."""

import argparse
import hashlib
import io
import json
import struct
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

RECIPES = [
    (
        "env_aur_crater_study",
        "crater",
        "6",
        "1.8",
        ".65",
        "64",
        "2",
        "assets/generated/aurelia/textures/tex_thd_aur_broken_brick_wall_basecolor.jpg",
    ),
    (
        "env_aur_hill_study",
        "hill",
        "6",
        "1.6",
        "0",
        "64",
        "2",
        "assets/generated/terrain_hd/textures/tex_thd_meadow_grass_basecolor.jpg",
    ),
]


def build(cli, root, output):
    kit = output / "assets/generated/aurelia"
    kit.mkdir(parents=True, exist_ok=True)
    records = []
    with tempfile.TemporaryDirectory() as tmp:
        for name, kind, radius, height, rim, cells, uvsize, texture in RECIPES:
            obj = Path(tmp) / (name + ".obj")
            subprocess.run(
                [str(cli), kind, radius, height, rim, cells, uvsize, str(obj)],
                check=True,
            )
            positions, normals, uvs, indices = [], [], [], []
            for line in obj.read_text().splitlines():
                row = line.split()
                if not row:
                    continue
                if row[0] == "v":
                    positions.append(tuple(map(float, row[1:])))
                if row[0] == "vn":
                    normals.append(tuple(map(float, row[1:])))
                if row[0] == "vt":
                    uvs.append(tuple(map(float, row[1:])))
                if row[0] == "f":
                    for vertex in row[1:]:
                        p, t, n = map(int, vertex.split("/"))
                        if p != t or p != n:
                            raise ValueError("OBJ requires aligned indices")
                        indices.append(p - 1)
            if len(positions) != len(normals) or len(positions) != len(uvs):
                raise ValueError("vertex count")
            data = bytearray()
            views, accessors = [], []

            def add(payload, target=None, data=data, views=views):
                data.extend(b"\0" * (-len(data) % 4))
                view = {
                    "buffer": 0,
                    "byteOffset": len(data),
                    "byteLength": len(payload),
                }
                if target:
                    view["target"] = target
                views.append(view)
                data.extend(payload)
                return len(views) - 1

            def attr(rows, typ, width, add=add, accessors=accessors):
                view = add(
                    b"".join(struct.pack("<" + "f" * width, *v) for v in rows), 34962
                )
                accessors.append(
                    {
                        "bufferView": view,
                        "componentType": 5126,
                        "count": len(rows),
                        "type": typ,
                        "min": [min(v[i] for v in rows) for i in range(width)],
                        "max": [max(v[i] for v in rows) for i in range(width)],
                    }
                )
                return len(accessors) - 1

            p, n, t = (
                attr(positions, "VEC3", 3),
                attr(normals, "VEC3", 3),
                attr(uvs, "VEC2", 2),
            )
            iv = add(struct.pack("<" + "I" * len(indices), *indices), 34963)
            accessors.append(
                {
                    "bufferView": iv,
                    "componentType": 5125,
                    "count": len(indices),
                    "type": "SCALAR",
                }
            )
            image = (
                Image.open(root / texture)
                .convert("RGB")
                .resize((512, 512), Image.Resampling.LANCZOS)
            )
            stream = io.BytesIO()
            image.save(stream, format="JPEG", quality=92, subsampling=0)
            imageview = add(stream.getvalue())
            doc = {
                "asset": {"version": "2.0", "generator": "Nemisis relief.py"},
                "scene": 0,
                "scenes": [{"nodes": [0]}],
                "nodes": [{"mesh": 0}],
                "meshes": [
                    {
                        "name": name,
                        "primitives": [
                            {
                                "attributes": {
                                    "POSITION": p,
                                    "NORMAL": n,
                                    "TEXCOORD_0": t,
                                },
                                "indices": len(accessors) - 1,
                                "material": 0,
                            }
                        ],
                    }
                ],
                "materials": [
                    {
                        "name": kind,
                        "pbrMetallicRoughness": {
                            "baseColorTexture": {"index": 0},
                            "metallicFactor": 0,
                            "roughnessFactor": 0.94,
                        },
                    }
                ],
                "images": [{"bufferView": imageview, "mimeType": "image/jpeg"}],
                "textures": [{"source": 0}],
                "buffers": [{"byteLength": len(data)}],
                "bufferViews": views,
                "accessors": accessors,
            }
            encoded = json.dumps(doc, separators=(",", ":")).encode()
            encoded += b" " * (-len(encoded) % 4)
            data.extend(b"\0" * (-len(data) % 4))
            blob = (
                struct.pack("<4sII", b"glTF", 2, 28 + len(encoded) + len(data))
                + struct.pack("<I4s", len(encoded), b"JSON")
                + encoded
                + struct.pack("<I4s", len(data), b"BIN\0")
                + data
            )
            path = kit / (name + ".glb")
            path.write_bytes(blob)
            provenance = (
                {
                    "page": "https://polyhaven.com/a/broken_brick_wall",
                    "author": "Amal Kumar",
                    "license": "CC0-1.0",
                    "license_url": "https://polyhaven.com/license",
                }
                if kind == "crater"
                else {
                    "page": "https://ambientcg.com/view?id=Grass003",
                    "author": "Lennart Demes",
                    "license": "CC0-1.0",
                    "license_url": "https://docs.ambientcg.com/license/",
                }
            )
            dims = [
                max(p[i] for p in positions) - min(p[i] for p in positions)
                for i in range(3)
            ]
            meta = {
                "id": name,
                "export": path.relative_to(output).as_posix(),
                "source": "tools/assets/aurelia/relief.py",
                "category": "environment",
                "scale_meters": True,
                "runtime_up_axis": "Y",
                "gameplay_forward_axis": "+Z",
                "origin": "surface_center",
                "dimensions_m": dims,
                "collision": "visual_only",
                "sockets": [],
                "lods": [],
                "triangles": len(indices) // 3,
                "geometry": "Original Nemisis procedural geometry using NovaCore radial terrain",
                "external_assets": [provenance["page"]],
                "license": "Original Nemisis artwork",
                "material_license": provenance["license"],
                "material_license_url": provenance["license_url"],
                "authors": {provenance["author"]: "material"},
                "material_asset": texture,
                "material_source_sha256": hashlib.sha256(
                    (root / texture).read_bytes()
                ).hexdigest(),
                "material_provenance": provenance,
                "sha256": hashlib.sha256(blob).hexdigest(),
            }
            path.with_suffix(".metadata.json").write_text(
                json.dumps(meta, indent=2) + "\n"
            )
            records.append(
                {
                    "id": name,
                    "kind": "mesh",
                    "source": meta["source"],
                    "cooked": meta["export"],
                    "streamable": True,
                    "priority": 42,
                    "estimated_bytes": len(blob),
                    "tags": [
                        "environment",
                        "aurelia",
                        "terrain",
                        "study",
                        "category:Environment/Terrain",
                    ],
                }
            )
            print(name, len(positions), len(indices) // 3, meta["sha256"])
    (output / "relief-catalog-rows.json").write_text(
        json.dumps(records, indent=2) + "\n"
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cli", type=Path, required=True)
    parser.add_argument("--source-root", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    build(args.cli, args.source_root, args.output_root)
