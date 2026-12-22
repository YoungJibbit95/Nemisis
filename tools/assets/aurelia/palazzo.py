"""Cook original plaster, glass and shutter window modules for Aurelia."""

import argparse
import hashlib
import io
import json
from pathlib import Path

import numpy as np
from PIL import Image

from canopy import pack
from cook import load_cooker

SOURCE = Path(__file__).resolve().parents[3]


def texture(kind):
    """Four atlas strips for limestone, glazing or iron, timber and clay."""
    rng = np.random.default_rng(413)

    def noise(width, height):
        field = rng.standard_normal((height, width), dtype=np.float32)
        return np.asarray(
            Image.fromarray(field).resize((1024, 1024), Image.Resampling.BICUBIC)
        )

    def small(field):
        return np.asarray(
            Image.fromarray(field.astype(np.float32)).resize(
                (256, 256), Image.Resampling.BOX
            )
        )

    # Coordinate albedo, microrelief and roughness. Long grain follows the
    # shutters. The glass stays smooth and the painted rails catch highlights.
    grain = noise(160, 14)
    chips = noise(480, 480)
    weather = noise(23, 23)
    relief = 0.45 * noise(132, 132) + 0.28 * chips + 0.24 * weather
    relief[:, 256:512] *= 0.06
    relief[:, 512:768] += 0.64 * grain[:, 512:768]
    relief[:, 768:] *= 0.65
    colors = np.empty((1024, 1024, 3), dtype=np.float32)
    colors[:, :256] = [202, 186, 153]
    colors[:, 256:512] = [54, 74, 78] if kind == "window" else [73, 80, 74]
    colors[:, 512:768] = [76, 98, 77]
    colors[:, 768:] = [158, 77, 45]
    colors *= np.clip(0.94 + 0.075 * weather + 0.105 * relief, 0.58, 1.18)[:, :, None]
    dy, dx = np.gradient(small(relief))
    slope = np.stack((-dx * 0.52, -dy * 0.52, np.ones_like(dy)), axis=-1)
    normal = 127.5 + 127.5 * slope / np.linalg.norm(slope, axis=-1, keepdims=True)
    mr = np.zeros((256, 256, 3), dtype=np.float32)
    mr[:, :, 0] = 255
    mr[:, :, 1] = 204 + 13 * small(weather) + 9 * small(relief)
    mr[:, 64:128, 1] = 114 if kind == "balcony" else 60
    if kind == "balcony":
        mr[:, 64:128, 2] = 192

    def enc(a, f):
        b = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(a, 0, 255))).save(b, format=f)
        return b.getvalue()

    return {
        "color.jpg": enc(colors, "JPEG"),
        "rough.png": enc(mr, "PNG"),
        "normal.png": enc(normal, "PNG"),
    }


def geometry(kind="window"):
    v = []
    t = []

    def box(x, y, z, w, h, d, region):
        lo = np.array([x - w / 2, y - h / 2, z - d / 2])
        hi = np.array([x + w / 2, y + h / 2, z + d / 2])
        # Per-face winding is derived from the outward normal.
        for axis in range(3):
            a = (axis + 1) % 3
            b = (axis + 2) % 3
            for sign in (-1, 1):
                normal = np.zeros(3)
                normal[axis] = sign
                pts = []
                for aa, bb in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    p = lo.copy()
                    p[axis] = hi[axis] if sign > 0 else lo[axis]
                    p[a] = hi[a] if aa else lo[a]
                    p[b] = hi[b] if bb else lo[b]
                    pts.append(p)
                idx = len(v)
                u = 0.125 + 0.25 * region
                for point, uv in zip(
                    pts,
                    (
                        (u - 0.10, 0.1),
                        (u + 0.10, 0.1),
                        (u + 0.10, 0.9),
                        (u - 0.10, 0.9),
                    ),
                ):
                    v.append([*point, *normal, *uv])
                faces = [(0, 1, 2), (0, 2, 3)] if sign > 0 else [(0, 2, 1), (0, 3, 2)]
                t.extend([[idx + i for i in tri] for tri in faces])

    if kind == "eave":
        box(0, 0.10, 0, 9.30, 0.20, 0.38, 0)
        box(0, 0.26, 0, 9.16, 0.12, 0.48, 0)
        box(0, 0.38, 0, 9.05, 0.10, 0.55, 0)
        for x in np.linspace(-4.42, 4.42, 56):
            box(x, 0.49, -0.04, 0.12, 0.13, 0.60, 3)
        return np.array(v, dtype="<f4"), np.array(t, dtype="<u2")
    if kind == "balcony":
        box(0, 0.08, 0, 2.38, 0.16, 0.78, 0)
        box(0, 0.23, -0.27, 2.20, 0.12, 0.16, 0)
        box(0, 1.20, -0.35, 2.30, 0.045, 0.045, 1)
        box(0, 0.42, -0.35, 2.30, 0.04, 0.04, 1)
        for x in np.linspace(-1.10, 1.10, 19):
            box(x, 0.81, -0.35, 0.035, 0.78, 0.035, 1)
        for x in (-1.10, 1.10):
            box(x, 0.81, -0.16, 0.035, 0.78, 0.035, 1)
            box(x, 1.20, -0.16, 0.035, 0.045, 0.40, 1)
        return np.array(v, dtype="<f4"), np.array(t, dtype="<u2")
    box(0, 0.92, 0, 1.52, 1.84, 0.045, 0)
    box(0, 0.94, -0.045, 1.10, 1.53, 0.045, 1)
    for x in (-0.68, 0.68):
        box(x, 0.94, -0.10, 0.24, 1.50, 0.08, 2)
        for y in np.linspace(0.27, 1.60, 14):
            box(x, y, -0.15, 0.22, 0.035, 0.075, 2)
    for x in (-0.60, 0.60):
        box(x, 0.94, -0.07, 0.08, 1.65, 0.08, 0)
    for y in (0.11, 1.77):
        box(0, y, -0.08, 1.45, 0.09, 0.11, 0)
    box(0, 0.045, -0.13, 1.65, 0.09, 0.23, 0)
    box(0, 1.84, -0.09, 1.68, 0.10, 0.18, 0)
    box(0, 0.94, -0.08, 0.04, 1.5, 0.04, 3)
    return np.array(v, dtype="<f4"), np.array(t, dtype="<u2")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--output-root", required=True, type=Path)
    args = ap.parse_args()
    art = load_cooker(SOURCE / "tools/assets", "architecture")
    for kind in ("window", "eave", "balcony"):
        name = "env_aur_palazzo_" + kind
        vertices, triangles = geometry(kind)
        payload, faces, dimensions, sizes = pack(
            art,
            name,
            texture(kind),
            vertices,
            triangles,
            material_name=f"Palazzo {kind}",
            metallic_factor=1,
        )
        dest = args.output_root / "assets/generated/aurelia"
        dest.mkdir(parents=True, exist_ok=True)
        path = dest / (name + ".glb")
        path.write_bytes(payload)
        meta = {
            "id": name,
            "source": "tools/assets/aurelia/palazzo.py",
            "export": "assets/generated/aurelia/" + name + ".glb",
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
        path.with_suffix(".metadata.json").write_text(
            json.dumps(meta, indent=2) + "\n", encoding="utf-8"
        )
        print(name, faces, dimensions, len(payload))


if __name__ == "__main__":
    main()
