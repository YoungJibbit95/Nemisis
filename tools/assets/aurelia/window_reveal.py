"""Cook a dimensional masonry surround for existing Aurelia shutter windows."""

import argparse
import hashlib
import json
from pathlib import Path

import cook
import numpy as np
from canopy import pack
from palazzo import texture

NAME = "env_aur_window_reveal"


def geometry():
    vertices = []
    triangles = []

    def box(x, y, z, w, h, d):
        lo = np.array([x - w / 2, y - h / 2, z - d / 2])
        hi = np.array([x + w / 2, y + h / 2, z + d / 2])
        for axis in range(3):
            a, b = (axis + 1) % 3, (axis + 2) % 3
            for sign in (-1, 1):
                norm = np.zeros(3)
                norm[axis] = sign
                for aa, bb in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    pt = np.zeros(3)
                    pt[axis] = hi[axis] if sign > 0 else lo[axis]
                    pt[a] = hi[a] if aa else lo[a]
                    pt[b] = hi[b] if bb else lo[b]
                    vertices.append([*pt, *norm, 0.025 + 0.18 * aa, 0.1 + 0.8 * bb])
                first = len(vertices) - 4
                for face in (
                    ((0, 1, 2), (0, 2, 3)) if sign > 0 else ((0, 2, 1), (0, 3, 2))
                ):
                    triangles.append([first + i for i in face])

    # Existing sash extends x +/- .84, y 0..1.89, z -0.134..0.134.
    # Project masonry towards the viewer to give a genuine 0.21 m reveal.
    for x in (-0.97, 0.97):
        box(x, 0.945, -0.24, 0.24, 2.18, 0.27)
    box(0, 2.015, -0.24, 2.18, 0.22, 0.27)
    box(0, -0.12, -0.24, 2.18, 0.22, 0.27)
    for x in (-1.10, 1.10):
        box(x, 0.945, -0.32, 0.08, 2.27, 0.14)
    box(0, 2.17, -0.30, 2.30, 0.09, 0.16)
    box(0, -0.25, -0.30, 2.30, 0.09, 0.16)
    return np.array(vertices, dtype="<f4"), np.array(triangles, dtype="<u2")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--output-root", type=Path, required=True)
    args = ap.parse_args()
    v, t = geometry()
    payload, faces, dimensions, sizes = pack(
        cook.load_cooker(Path(cook.__file__).resolve().parent.parent, "architecture"),
        NAME,
        texture("window"),
        v,
        t,
        material_name="Carved window reveal",
        metallic_factor=1,
    )
    rel = Path("assets/generated/aurelia") / (NAME + ".glb")
    out = args.output_root / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(payload)
    meta = {
        "id": NAME,
        "source": "tools/assets/aurelia/window_reveal.py",
        "export": rel.as_posix(),
        "category": "environment",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "window_base_center",
        "dimensions_m": dimensions,
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": faces,
        "texture_sizes": sizes,
        "license": "Original Nemisis artwork",
        "sha256": hashlib.sha256(payload).hexdigest(),
    }
    out.with_suffix(".metadata.json").write_text(
        json.dumps(meta, indent=2) + "\n", encoding="utf-8"
    )
    print(NAME, faces, dimensions, len(payload))


if __name__ == "__main__":
    main()
