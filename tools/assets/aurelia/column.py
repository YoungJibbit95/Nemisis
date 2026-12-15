"""Cook an original fluted travertine pavilion column, metres and Y up."""

import argparse
import hashlib
import io
import json
import math
from pathlib import Path

import cook
import numpy as np
from canopy import pack
from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
NAME = "env_aur_pavilion_column"


def texture():
    """Produce one coherent limestone material and packed AO/roughness map."""
    yy, xx = np.indices((512, 512), dtype=np.float32)
    u = xx / 511.0
    y = yy * (4.8 / 511.0)
    rng = np.random.default_rng(20261215)
    coarse = (
        np.asarray(
            Image.fromarray(rng.random((32, 32), dtype=np.float32)).resize(
                (512, 512), Image.Resampling.BICUBIC
            )
        )
        - 0.5
    )
    fine = rng.random((512, 512), dtype=np.float32) - 0.5
    veins = np.sin(7.7 * y + 2.3 * np.sin(u * math.tau * 3) + coarse * 4.0)
    groove = (1 - np.cos(u * math.tau * 24)) * 0.5
    shaft = np.clip((y - 0.33) * 15, 0, 1) * np.clip((4.38 - y) * 15, 0, 1)
    grime = sum(
        np.exp(-(((y - band) / 0.025) ** 2)) for band in (0.19, 0.30, 4.40, 4.54, 4.70)
    )
    patina = (
        1
        - 0.16 * groove * shaft
        - 0.10 * grime
        + 0.07 * coarse
        + 0.018 * veins
        + 0.012 * fine
    )
    color = (
        np.array([224, 211, 182], dtype=np.float32)[None, None, :] * patina[:, :, None]
    )
    ao = np.clip(1 - 0.27 * groove * shaft - 0.12 * grime, 0.55, 1)
    orm = np.empty((512, 512, 3), dtype=np.uint8)
    orm[:, :, 0] = np.uint8(255 * ao)
    orm[:, :, 1] = np.uint8(np.clip(216 + 16 * coarse + 5 * fine, 0, 255))
    orm[:, :, 2] = 0
    # Geometry supplies the fluting normals. Fine surface relief avoids a
    # second strong normal deflection at the grooves and keeps seams quiet.
    height = 0.12 * coarse + 0.018 * veins + 0.007 * fine
    gy, gx = np.gradient(height)
    normal = np.stack([-gx * 1.1, -gy * 1.1, np.ones_like(gx)], axis=-1)
    normal = normal / np.linalg.norm(normal, axis=-1, keepdims=True)

    def enc(data, fmt):
        out = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(data, 0, 255))).save(out, format=fmt)
        return out.getvalue()

    return {
        "color.png": enc(color, "PNG"),
        "rough.png": enc(orm, "PNG"),
        "normal.png": enc((normal + 1) * 127.5, "PNG"),
    }


class WithOcclusion:
    def __init__(self, base):
        self.base = base

    def pack(self, spec, doc, binary, images):
        doc["materials"][0]["occlusionTexture"] = {"index": 1, "strength": 1}
        return self.base.pack(spec, doc, binary, images)


def column():
    # Continuous profile surrounds the pre-existing 0.28 m square collider.
    # The 24 physical flutes have gently rounded valleys, with raised fillets.
    profile = [
        (0.48, 0),
        (0.48, 0.08),
        (0.465, 0.11),
        (0.46, 0.19),
        (0.44, 0.22),
        (0.455, 0.245),
        (0.455, 0.265),
        (0.435, 0.30),
        (0.43, 0.36),
        (0.43, 4.35),
        (0.44, 4.40),
        (0.46, 4.415),
        (0.46, 4.43),
        (0.46, 4.44),
        (0.47, 4.48),
        (0.49, 4.54),
        (0.50, 4.55),
        (0.51, 4.57),
        (0.51, 4.65),
        (0.49, 4.70),
        (0.47, 4.75),
        (0.47, 4.8),
    ]
    v = []
    indices = []
    segments = 192
    for j, (radius, y) in enumerate(profile):
        flute = 0.014 if y in (0.36, 4.35) else 0
        prev = profile[max(0, j - 1)]
        nxt = profile[min(len(profile) - 1, j + 1)]
        dy = nxt[1] - prev[1]
        dr = nxt[0] - prev[0]
        for i in range(segments + 1):
            t = math.tau * i / segments
            c = math.cos(t)
            s = math.sin(t)
            rr = radius + flute * math.cos(24 * t)
            angular = -flute * 24 * math.sin(24 * t)
            ny = -dr / (dy or 1e-8)
            nx = c + angular * s / rr
            nz = s - angular * c / rr
            length = math.sqrt(nx * nx + ny * ny + nz * nz)
            v.append(
                [
                    rr * c,
                    y,
                    rr * s,
                    nx / length,
                    ny / length,
                    nz / length,
                    i / segments,
                    y / 4.8,
                ]
            )
    for j in range(len(profile) - 1):
        for i in range(segments):
            a = j * (segments + 1) + i
            b = a + segments + 1
            indices.extend([(a, b, a + 1), (a + 1, b, b + 1)])
    return np.array(v, dtype="<f4"), np.array(indices, dtype="<u2")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    vertices, triangles = column()
    art = cook.load_cooker(Path(cook.__file__).resolve().parent.parent, "architecture")
    payload, faces, dimensions, sizes = pack(
        WithOcclusion(art),
        NAME,
        texture(),
        vertices,
        triangles,
        material_name="Carved travertine",
        metallic_factor=1,
    )
    rel = Path("assets/generated/aurelia") / (NAME + ".glb")
    path = args.output_root / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(payload)
    meta = {
        "id": NAME,
        "source": "tools/assets/aurelia/column.py",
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
    path.with_suffix(".metadata.json").write_text(
        json.dumps(meta, indent=2) + "\n", encoding="utf-8"
    )
    print(NAME, faces, dimensions, len(payload))


if __name__ == "__main__":
    main()
