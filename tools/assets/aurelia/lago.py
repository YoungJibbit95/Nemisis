"""Cook an editable, irregular pond surface in metres, Y up."""

import argparse
import hashlib
import io
import math
from pathlib import Path

import numpy as np
from PIL import Image
from canopy import pack
from cook import KIT, load_cooker, write_json

NAME = "env_aur_lago_acqua"
SCRIPT = "tools/assets/aurelia/lago.py"
HERE = Path(__file__).resolve().parent


def png(array):
    out = io.BytesIO()
    Image.fromarray(np.uint8(np.clip(array, 0, 255))).save(out, format="PNG")
    return out.getvalue()


def textures():
    n = 512
    u, v = np.meshgrid((np.arange(n) + 0.5) / n, (np.arange(n) + 0.5) / n)
    r = np.sqrt((u * 2 - 1) ** 2 + (v * 2 - 1) ** 2)
    shallow = np.clip((r - 0.45) / 0.55, 0, 1)
    broad = 0.5 + 0.5 * np.sin(2 * np.pi * (u + v)) * np.cos(2 * np.pi * (u - v))
    color = np.array([18, 54, 58]) + (shallow * 0.6 + broad * 0.10)[
        ..., None
    ] * np.array([36, 36, 24])
    phase = 2 * np.pi * (8 * u + 3 * v)
    phase2 = 2 * np.pi * (15 * u - 7 * v + 0.3)
    nx = 0.085 * np.cos(phase) + 0.035 * np.cos(phase2)
    ny = 0.04 * np.cos(phase) - 0.025 * np.cos(phase2)
    norm = np.sqrt(nx * nx + ny * ny + 1)
    normal = np.stack((-nx / norm, -ny / norm, 1 / norm), axis=-1) * 127.5 + 127.5
    orm = np.stack(
        (np.full_like(u, 255), 255 * (0.20 + 0.03 * broad), np.zeros_like(u)), axis=-1
    )
    return {"water.png": png(color), "surface.png": png(orm), "normal.png": png(normal)}


def geometry():
    count = 65
    vertices = []
    for j in range(count):
        v = j / (count - 1) * 2 - 1
        for i in range(count):
            u = i / (count - 1) * 2 - 1
            x = u * math.sqrt(1 - v * v / 2)
            z = v * math.sqrt(1 - u * u / 2)
            angle = math.atan2(z, x)
            radius = 1 + 0.007 * math.sin(5 * angle) + 0.005 * math.sin(9 * angle + 1)
            edge = max(abs(u), abs(v))
            y = -0.026 * max(0, (edge - 0.93) / 0.07) + 0.003 * math.sin(
                4 * u + 3 * v
            ) * (1 - edge)
            vertices.append(
                [
                    18 * x * radius,
                    y,
                    10.5 * z * radius,
                    0,
                    1,
                    0,
                    (x + 1) / 2,
                    (z + 1) / 2,
                ]
            )
    faces = []
    for j in range(count - 1):
        for i in range(count - 1):
            a = j * count + i
            faces.extend([[a, a + count, a + 1], [a + 1, a + count, a + count + 1]])
    return np.array(vertices, dtype="<f4"), np.array(faces, dtype="<u2")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    rel = KIT / (NAME + ".glb")
    data, faces, dims, sizes = pack(
        load_cooker(HERE.parent, "architecture"),
        NAME,
        textures(),
        *geometry(),
        material_name="Aurelia pond water",
        metallic_factor=1,
    )
    path = args.output_root / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    write_json(
        path.with_suffix(".metadata.json"),
        {
            "id": NAME,
            "source": SCRIPT,
            "export": rel.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "water_surface_center",
            "collision": "visual_only",
            "sockets": [],
            "lods": [],
            "dimensions_m": dims,
            "triangles": faces,
            "texture_sizes": sizes,
            "license": "Original Nemisis artwork",
            "provenance": "Procedural material inspired by tools/assets/terrain_hd/cook_pond_water.py",
            "sha256": hashlib.sha256(data).hexdigest(),
        },
    )
    write_json(
        args.output_root / "lago.json",
        [
            {
                "id": NAME,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": rel.as_posix(),
                "streamable": True,
                "priority": 44,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "water",
                    "pond",
                    "pbr",
                    "category:Nature/Water",
                ],
            }
        ],
    )
    print(NAME, faces, dims, len(data))


if __name__ == "__main__":
    main()
