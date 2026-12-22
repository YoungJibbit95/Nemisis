"""Cook the original Contrada street props for Aurelia."""

import argparse
from hashlib import sha256
from pathlib import Path

from canopy import pack
from contrada_bucato import bucato
from contrada_carretto import carretto
from contrada_material import texture
from contrada_spolia import spolia
from cook import KIT, load_cooker, write_json

SCRIPT = "tools/assets/aurelia/contrada.py"
MODELS = {
    "bucato": (bucato, "Contrada - Festival linen", "laundry", "Props/Street"),
    "carretto": (carretto, "Contrada - Citrus cart", "cart", "Props/Market"),
    "spolia": (spolia, "Contrada - Fallen Ionic column", "ruins", "Props/Wreckage"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", required=True, type=Path)
    args = parser.parse_args()
    art = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    records = []
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    for style, (build, material, tag, category) in MODELS.items():
        name = "env_aur_contrada_" + style
        relative = KIT / (name + ".glb")
        data, faces, dimensions, sizes = pack(
            art,
            name,
            texture(style),
            *build().arrays(),
            material_name=material,
            metallic_factor=1,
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
            "dimensions_m": dimensions,
            "collision": "visual_only",
            "sockets": [],
            "lods": [],
            "triangles": faces,
            "texture_sizes": sizes,
            "license": "Original Nemisis artwork",
            "sha256": sha256(data).hexdigest(),
        }
        write_json(path.with_suffix(".metadata.json"), meta)
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": meta["export"],
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "contrada",
                    tag,
                    "pbr",
                    "category:" + category,
                ],
            }
        )
        print(name, faces, dimensions, len(data), meta["sha256"])
    write_json(args.output_root / "contrada.json", records)


if __name__ == "__main__":
    main()
