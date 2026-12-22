"""Cook wooden trim for Aurelia market counters, dimensions in metres."""

import argparse
import hashlib
import json
from pathlib import Path

import cook
import numpy as np
from canopy import pack
from palazzo import texture

NAME = "env_aur_market_counter_trim"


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
                pts = []
                for aa, bb in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    pt = np.zeros(3)
                    pt[axis] = hi[axis] if sign > 0 else lo[axis]
                    pt[a] = hi[a] if aa else lo[a]
                    pt[b] = hi[b] if bb else lo[b]
                    pts.append(pt)
                first = len(vertices)
                for pt, uv in zip(
                    pts, ((0.53, 0.1), (0.72, 0.1), (0.72, 0.9), (0.53, 0.9))
                ):
                    vertices.append([*pt, *norm, *uv])
                for face in (
                    ((0, 1, 2), (0, 2, 3)) if sign > 0 else ((0, 2, 1), (0, 3, 2))
                ):
                    triangles.append([first + i for i in face])

    # Trim sits just outside the original visible collision counter. The clear
    # top preserves the positions of all existing crates, baskets and produce.
    for z in (-0.65, 0.65):
        for y in (0.16, 0.82):
            box(0, y, z, 2.95, 0.09, 0.08)
        for x in (-1.42, -0.70, 0, 0.70, 1.42):
            box(x, 0.49, z, 0.08, 0.75, 0.08)
    for x in (-1.46, 1.46):
        for z in (-0.59, 0.59):
            box(x, 0.49, z, 0.08, 0.90, 0.08)
        for y in (0.16, 0.82):
            box(x, y, 0, 0.08, 0.09, 1.28)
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
        material_name="Market painted timber",
        metallic_factor=1,
    )
    rel = Path("assets/generated/aurelia") / (NAME + ".glb")
    out = args.output_root / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(payload)
    meta = {
        "id": NAME,
        "source": "tools/assets/aurelia/market_detail.py",
        "export": rel.as_posix(),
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
        "sha256": hashlib.sha256(payload).hexdigest(),
    }
    out.with_suffix(".metadata.json").write_text(
        json.dumps(meta, indent=2) + "\n", encoding="utf-8"
    )
    print(NAME, faces, dimensions, len(payload))


if __name__ == "__main__":
    main()
