"""Cook the original Logge props into an isolated Studio catalog fragment."""

import argparse
from hashlib import sha256
from pathlib import Path

from canopy import pack
from cook import KIT, load_cooker, write_json
from logge_garden import drain, geraniums, iris, rose_vine
from logge_material import texture
from logge_props import clock, easel, luggage, mandolin

SCRIPT = "tools/assets/aurelia/logge.py"
MODELS = {
    "orologio": (clock, "Station clock", "Props/Street"),
    "gerani": (geraniums, "Geranium window box", "Environment/Park Props"),
    "valigia": (luggage, "Travelling case", "Props/Interiors"),
    "pittore": (easel, "Riverside painting", "Props/Interiors"),
    "mandolino": (mandolin, "Mandolin", "Props/Interiors"),
    "iris": (iris, "Water iris and rushes", "Environment/Vegetation"),
    "rosaio": (rose_vine, "Climbing rose", "Environment/Vegetation"),
    "selci": (drain, "Cobblestone drain", "Props/Street"),
}


def cook(root):
    architecture = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    images = texture()
    rows = []
    (root / KIT).mkdir(parents=True, exist_ok=True)
    for style, (build, label, category) in MODELS.items():
        name = "env_aur_logge_" + style
        path = KIT / (name + ".glb")
        data, triangles, dims, sizes = pack(
            architecture,
            name,
            images,
            *build().arrays(),
            material_name="Logge - " + label,
            metallic_factor=1,
        )
        if triangles > 10_000:
            raise ValueError(f"{name} exceeds the detail budget")
        (root / path).write_bytes(data)
        meta = {
            "id": name,
            "source": SCRIPT,
            "export": path.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "base_center",
            "dimensions_m": dims,
            "collision": "visual_only",
            "sockets": [],
            "lods": [],
            "triangles": triangles,
            "texture_sizes": sizes,
            "license": "Original Nemisis artwork",
            "sha256": sha256(data).hexdigest(),
        }
        write_json((root / path).with_suffix(".metadata.json"), meta)
        rows.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": path.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "logge",
                    style,
                    "pbr",
                    "category:" + category,
                ],
            }
        )
        print(name, triangles, dims, len(data))
    write_json(root / "logge.json", rows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", required=True, type=Path)
    cook(parser.parse_args().output_root)
