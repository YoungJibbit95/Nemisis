"""Cook walk-through Aurelia townhouses and local-space collision recipes."""

import argparse
from hashlib import sha256
from pathlib import Path

from canopy import pack
from casa_interiors import furnish
from casa_material import STYLES, materials
from casa_shell import WALK, Room, shell
from cook import KIT, load_cooker, write_json
from piano import upper_floors

SCRIPT = "tools/assets/aurelia/casa.py"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    root = parser.parse_args().output_root
    (root / KIT).mkdir(parents=True, exist_ok=True)
    art = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    catalog = []
    collision = {}
    for style, original in STYLES.items():
        name = "env_aur_casa_" + style
        room = Room(style)
        shell(room)
        furnish(room)
        stair_waypoints = upper_floors(room, original)
        payload, faces, dims, sizes = pack(
            art,
            name,
            materials(style),
            *room.arrays(),
            material_name="Aurelia - Casa " + style,
            metallic_factor=1,
        )
        rel = KIT / (name + ".glb")
        (root / rel).write_bytes(payload)
        recipe = {
            "boxes": room.boxes,
            "path": WALK,
            "stair_waypoints": stair_waypoints,
            "replaces": "env_aur_isolato_" + original,
            "transform": "Scale local position and half extents first. Rotate position about Y by object yaw, then add translation. Swap X and Z half extents on odd quarter turns. Use axis aligned boxes.",
        }
        collision[name] = recipe
        meta = {
            "id": name,
            "source": SCRIPT,
            "export": rel.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "base_center",
            "collision": "visual_only",
            "sockets": [],
            "lods": [],
            "triangles": faces,
            "dimensions_m": dims,
            "texture_sizes": sizes,
            "license": "Original Nemisis artwork",
            "sha256": sha256(payload).hexdigest(),
            "placement_recipe": recipe,
        }
        write_json((root / rel).with_suffix(".metadata.json"), meta)
        catalog.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": rel.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(payload),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "architecture",
                    "building",
                    "interior",
                    "pbr",
                    style,
                    "category:Architecture/Townhouses",
                ],
            }
        )
        print(name, dims, faces, len(payload), len(room.boxes), meta["sha256"])
    write_json(root / "casa.json", catalog)
    write_json(root / "collision.json", collision)


if __name__ == "__main__":
    main()
