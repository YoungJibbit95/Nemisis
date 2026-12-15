"""Cook an original Y-up Mediterranean cypress for Aurelia."""

import argparse
import hashlib
import io
import json
import math
from pathlib import Path

import numpy as np
from canopy import pack
from cook import load_cooker
from PIL import Image


def crown():
    rng = np.random.default_rng(411821)
    verts = []
    faces = []

    def clump(cx, cy, cz, rx, ry, rz, uv):
        start = len(verts)
        rings = 5
        seg = 9
        for j in range(rings + 1):
            ph = math.pi * j / rings
            for i in range(seg + 1):
                a = math.tau * i / seg
                wobble = (
                    1 + 0.12 * math.sin(3 * a + cy * 3) + 0.05 * math.cos(5 * a + cy)
                )
                nx = math.sin(ph) * math.cos(a)
                ny = math.cos(ph)
                nz = math.sin(ph) * math.sin(a)
                x = cx + rx * nx * wobble
                y = cy + ry * ny
                z = cz + rz * nz * wobble
                normal = np.array([nx / rx, ny / ry, nz / rz])
                normal /= max(np.linalg.norm(normal), 1e-8)
                verts.append(
                    [
                        x,
                        y,
                        z,
                        *normal,
                        uv[0] + i / seg * uv[2],
                        uv[1] + j / rings * uv[3],
                    ]
                )
        for j in range(rings):
            for i in range(seg):
                a = start + j * (seg + 1) + i
                b = a + seg + 1
                faces.extend([[a, a + 1, b], [a + 1, b + 1, b]])

    # Gnarled trunk and radial base, covered by overlapping foliage sprays.
    clump(0, 3.8, 0, 0.18, 3.8, 0.18, (0.77, 0, 0.22, 0.98))
    for j in range(7):
        a = j * math.tau / 7
        clump(
            0.18 * math.cos(a),
            0.12,
            0.18 * math.sin(a),
            0.23,
            0.12,
            0.17,
            (0.77, 0, 0.22, 0.98),
        )
    for j in range(22):
        y = 0.48 + j * 0.345
        envelope = (0.89 * (1 - y / 9) ** 0.68 + 0.13) * min(1, (y + 0.6) / 1.4)
        for k in range(7 if j < 17 else 5):
            angle = k * math.tau / 7 + j * 2.399 + rng.uniform(-0.17, 0.17)
            radial = envelope * rng.uniform(0.28, 0.78)
            x = radial * math.cos(angle) + 0.07 * math.sin(y * 0.9)
            z = radial * math.sin(angle) + 0.04 * math.cos(y)
            width = rng.uniform(0.20, 0.36) * (1 - 0.35 * y / 9)
            clump(
                x,
                y + rng.uniform(-0.14, 0.14),
                z,
                width,
                rng.uniform(0.36, 0.60),
                width * rng.uniform(0.8, 1.15),
                (rng.uniform(0.02, 0.52), rng.uniform(0.02, 0.65), 0.15, 0.22),
            )
    clump(0.08, 8.05, 0, 0.16, 0.46, 0.15, (0.2, 0.2, 0.15, 0.22))
    # A bark strip and shaded, finely mottled evergreen atlas.
    y, x = np.indices((512, 512))
    n = rng.normal(0, 1, (512, 512))
    grain = np.sin(x * 0.31 + np.sin(y * 0.039) * 2)
    sprays = np.sin(x * 0.17 + y * 0.11) + np.cos(x * 0.23 - y * 0.14) + n * 0.65
    color = np.empty((512, 512, 3))
    color[:, :, :] = np.stack(
        (42 + sprays * 5, 65 + sprays * 7, 42 + sprays * 4), axis=2
    )
    mask = x > 390
    color[mask] = np.stack(
        (72 + grain * 9 + n * 3, 59 + grain * 7 + n * 2, 43 + grain * 5 + n * 2), axis=2
    )[mask]

    def enc(arr):
        b = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(arr, 0, 255))).save(b, format="PNG")
        return b.getvalue()

    normal = np.zeros((512, 512, 3))
    normal[:] = [128, 128, 255]
    orm = np.zeros((512, 512, 3))
    orm[:, :, 0] = 220
    orm[:, :, 1] = np.clip(225 + sprays * 3, 185, 245)
    images = {"color.png": enc(color), "orm.png": enc(orm), "normal.png": enc(normal)}
    return verts, faces, images


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tools-root", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    verts, faces, images = crown()
    architecture = load_cooker(args.tools_root, "architecture")
    data, tris, dims, sizes = pack(
        architecture,
        "env_aur_cypress",
        images,
        np.asarray(verts, dtype="<f4"),
        np.asarray(faces, dtype="<u2"),
        material_name="Mediterranean cypress",
        metallic_factor=0,
    )
    rel = Path("assets/generated/aurelia/env_aur_cypress.glb")
    out = args.output_root / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(data)
    meta = {
        "id": "env_aur_cypress",
        "source": "tools/assets/aurelia/cypress.py",
        "export": rel.as_posix(),
        "category": "environment",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "base_center",
        "dimensions_m": dims,
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": tris,
        "texture_sizes": sizes,
        "license": "Original Nemisis artwork",
        "sha256": hashlib.sha256(data).hexdigest(),
    }
    out.with_suffix(".metadata.json").write_text(json.dumps(meta, indent=2) + "\n")
    row = {
        "id": meta["id"],
        "kind": "mesh",
        "source": meta["source"],
        "cooked": meta["export"],
        "streamable": True,
        "priority": 42,
        "estimated_bytes": len(data),
        "tags": [
            "environment",
            "aurelia",
            "original",
            "vegetation",
            "tree",
            "cypress",
            "category:Nature/Trees",
        ],
    }
    stage = args.output_root / "stage"
    stage.mkdir(exist_ok=True)
    (stage / "catalog-rows.json").write_text(json.dumps([row], indent=2) + "\n")
    print(tris, dims, len(data), meta["sha256"])


if __name__ == "__main__":
    main()
