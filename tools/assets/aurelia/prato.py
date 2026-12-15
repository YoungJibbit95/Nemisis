"""Cook Aurelia's Prato grass mats. Pass --download to fill the pinned source cache."""

import argparse
import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path
from tempfile import TemporaryDirectory

from canopy import pack
from cook import KIT, load_cooker, write_json
from prato_blades import BEDS, curves, geometry, texture

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/prato.py"
sys.path.insert(0, str(HERE.parent))
import static_prop_lods as lod


def bake(art, style, name, raw, clumps, root, evidence, *, geometry_data=None):
    vertices, streams = geometry(style, clumps) if geometry_data is None else geometry_data
    near, faces, dims, sizes = pack(
        art,
        name,
        texture(raw, style),
        vertices,
        streams[0],
        material_name="Prato - " + style,
        metallic_factor=1,
    )
    if faces != len(streams[0]):
        raise ValueError(f"{style}: degenerate blade")
    with TemporaryDirectory(dir=root) as tmp:
        source = Path(tmp) / "near.glb"
        target = Path(tmp) / "result.glb"
        recipe = Path(tmp) / "grass.indices.zlib"
        source.write_bytes(near)
        doc, binary = lod.open_glb(source)
        doc["materials"][0]["doubleSided"] = True
        near = lod.encode(doc, binary)
        source.write_bytes(near)
        # Reuse the canonical source-bound index writer. All levels share one
        # vertex buffer and the blade tips stay in place as segments collapse.
        header = hashlib.sha256(near).digest() + struct.pack(
            "<II", streams[1].size, streams[2].size
        )
        recipe.write_bytes(
            zlib.compress(header + b"".join(s.tobytes() for s in streams[1:]))
        )
        levels = lod.attach(source, target, recipe)
        if evidence:
            lod.validate(source, target, evidence / name)
        return target.read_bytes(), [faces, *levels], dims, sizes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True, type=Path)
    parser.add_argument("--output-root", required=True, type=Path)
    parser.add_argument("--download", action="store_true")
    parser.add_argument(
        "--evidence", type=Path, help="Validate and save LOD silhouette comparisons"
    )
    args = parser.parse_args()
    art = load_cooker(HERE.parent, "architecture")
    source = json.loads((HERE / "prato.json").read_bytes())
    raw = art.files(
        {**source, "key": source["source_key"]}, args.source_root, args.download
    )
    clumps = curves(raw)
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    records = []
    for style in BEDS:
        name = "env_aur_prato_" + style
        relative = KIT / (name + ".glb")
        data, levels, dims, sizes = bake(
            art, style, name, raw, clumps, args.output_root, args.evidence
        )
        path = args.output_root / relative
        path.write_bytes(data)
        meta = {
            "id": name,
            "source": SCRIPT,
            "export": relative.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "base_center",
            "collision": "visual_only",
            "sockets": [],
            "dimensions_m": dims,
            "texture_sizes": sizes,
            "triangles": levels[0],
            "lods": [name + "_lod" + str(i) for i in range(3)],
            "index_lod_triangles": levels,
            "license": source["license"],
            "license_url": source["license_url"],
            "authors": source["authors"],
            "external_assets": [source["page"]],
            "source_manifest": "tools/assets/aurelia/prato.json",
            "sha256": hashlib.sha256(data).hexdigest(),
        }
        write_json(path.with_suffix(".metadata.json"), meta)
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": relative.as_posix(),
                "streamable": True,
                "priority": 42,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "polyhaven",
                    "cc0",
                    "pbr",
                    "botany",
                    "foliage",
                    "grass",
                    "gras",
                    "prato",
                    "category:Nature/Grass",
                ],
            }
        )
        print(name, dims, levels, len(data), meta["sha256"])
    write_json(args.output_root / "prato.json", records)


if __name__ == "__main__":
    main()
