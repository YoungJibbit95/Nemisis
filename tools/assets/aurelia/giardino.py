"""Cook the original Aurelia pond bridge and wisteria walk. Metres, Y up."""

import argparse
from hashlib import sha256
from pathlib import Path

from canopy import pack
from cook import KIT, load_cooker, write_json
from giardino_material import texture
from giardino_shapes import deck, pergola, rail


SCRIPT = "tools/assets/aurelia/giardino.py"
ASSETS = (
    ("bridge_deck", "Ponte dei Germogli - oak deck", deck, 16628, "Bridge"),
    ("bridge_rail", "Ponte dei Germogli - iron balustrade", rail, 30758, "Bridge"),
    ("pergola", "Loggia dei Glicini - flowering trellis", pergola, 10627, "Garden"),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", required=True, type=Path)
    parser.add_argument("--records", type=Path, help="Override the catalog rows output path.")
    args = parser.parse_args()
    architecture = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    records = []
    for key, label, geometry, seed, use in ASSETS:
        asset_id = f"env_aur_giardino_{key}"
        relative = KIT / f"{asset_id}.glb"
        data, faces, dimensions, sizes = pack(
            architecture, asset_id, texture(seed), *geometry(), material_name=label, metallic_factor=1
        )
        path = args.output_root / relative
        path.write_bytes(data)
        write_json(
            path.with_suffix(".metadata.json"),
            {
                "id": asset_id,
                "source": SCRIPT,
                "export": relative.as_posix(),
                "category": "environment",
                "scale_meters": True,
                "runtime_up_axis": "Y",
                "gameplay_forward_axis": "+Z",
                "origin": "base_center",
                "dimensions_m": dimensions,
                "collision": "visual_only",
                "sockets": [],
                "lods": [],
                "triangles": faces,
                "texture_sizes": sizes,
                "license": "Original Nemisis artwork",
                "sha256": sha256(data).hexdigest(),
            },
        )
        records.append(
            {
                "id": asset_id,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": relative.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "pbr",
                    use.lower(),
                    "category:Architecture/Architecture",
                ],
            }
        )
        print(asset_id, faces, dimensions, len(data))
    records_path = args.records or args.output_root / "giardino.json"
    records_path.parent.mkdir(parents=True, exist_ok=True)
    write_json(records_path, records)


if __name__ == "__main__":
    main()
