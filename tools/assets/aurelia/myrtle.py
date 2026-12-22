"""Deterministic original garden myrtle with individual curved leaves, Y-up meters."""

import argparse
import hashlib
import io
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

NAME = "env_aur_myrtle"


def atlas():
    rng = np.random.default_rng(41391)
    y, x = np.indices((512, 512))
    n = rng.normal(0, 3, (512, 512))
    c = np.zeros((512, 512, 3))
    colors = [[62, 91, 46], [86, 111, 55], [134, 101, 58], [215, 207, 168]]
    for i, col in enumerate(colors):
        mask = (x // 256) == i % 2
        mask &= (y // 256) == i // 2
        for k in range(3):
            c[:, :, k][mask] = np.clip(
                col[k] + n[mask] + 4 * np.sin(y[mask] / 41), 0, 255
            )
    # The two top tiles represent mature foliage and pale new growth. Use
    # the same midrib and secondary veins for pigment, wax and microrelief.
    leaf = y < 256
    v = (y + 0.5) / 256
    u = (x % 256 + 0.5) / 128 - 1
    radius = np.abs(u)
    spine = np.exp(-((u / 0.029) ** 2))
    phase = (v - 0.27 * radius - 0.044 * u) * 7
    lateral = np.exp(-((np.sin(np.pi * phase) / 0.19) ** 2)) * (1 - radius)
    veins = spine * 15 + lateral * 6
    pigment = veins + 5 * np.sin(v * np.pi) - 6 * radius + 1.8 * np.cos(14 * u + 11 * v)
    c[leaf] += pigment[leaf, None] * [0.83, 1, 0.38]
    c = np.clip(c, 0, 255)
    rough = np.zeros((512, 512, 3), dtype="uint8")
    rough[:, :, 0] = 220
    rough[:, :, 1] = 190
    rough[:, :, 1][leaf] = np.rint(160 + 24 * radius[leaf] + 1.4 * veins[leaf])
    # Small tangent slopes keep glints broad enough to survive mip filtering.
    dy, dx = np.gradient(0.27 * spine + 0.08 * lateral)
    slopes = np.stack((0.08 * u - dx, -dy, np.ones_like(u)), axis=2)
    slopes /= np.linalg.norm(slopes, axis=2, keepdims=True)
    normal = np.empty((512, 512, 3), dtype="uint8")
    normal[:] = [128, 128, 255]
    normal[leaf] = np.rint(127.5 * (1 + slopes[leaf]))
    result = {}
    for name, arr, fmt in [
        ("color.jpg", c.astype("uint8"), "JPEG"),
        ("rough.png", rough, "PNG"),
        ("normal.png", normal, "PNG"),
    ]:
        b = io.BytesIO()
        Image.fromarray(arr).save(b, format=fmt, quality=95, subsampling=0)
        result[name] = b.getvalue()
    return result


def geometry():
    rng = np.random.default_rng(8719)
    verts = []
    faces = []

    def tri(a, b, c, uv):
        normal = np.cross(b - a, c - a)
        normal = normal / np.linalg.norm(normal)
        start = len(verts)
        for point, tex in zip((a, b, c), uv):
            verts.append([*point, *normal, *tex])
        faces.append([start, start + 1, start + 2])

    def leaf(center, length, width, theta, tilt, region):
        d = np.array(
            [
                math.cos(theta) * math.cos(tilt),
                math.sin(tilt),
                math.sin(theta) * math.cos(tilt),
            ]
        )
        side = np.array([-math.sin(theta), 0, math.cos(theta)])
        arch = np.array([0, 0.008, 0])
        base = center
        l1 = center + d * length * 0.28 - side * width * 0.78 + arch * 0.7
        r1 = center + d * length * 0.28 + side * width * 0.78 + arch * 0.7
        l2 = center + d * length * 0.68 - side * width * 0.85 + arch
        r2 = center + d * length * 0.68 + side * width * 0.85 + arch
        tip = center + d * length
        u = 0.02 if region == 0 else 0.52
        uv = [
            (u + 0.23, 0.03),
            (u + 0.03, 0.17),
            (u + 0.43, 0.17),
            (u + 0.03, 0.34),
            (u + 0.43, 0.34),
            (u + 0.23, 0.47),
        ]
        points = [base, l1, r1, l2, r2, tip]
        # One double-sided sheet per leaf. Share its six vertices, never
        # share a normal across different leaves or with the supporting twig.
        sheet = [(2, 1, 0), (2, 3, 1), (4, 3, 2), (4, 5, 3)]
        first = len(verts)
        normals = np.zeros((6, 3))
        for a, b, c in sheet:
            area = np.cross(points[b] - points[a], points[c] - points[a])
            normals[[a, b, c]] += area
            faces.append([first + a, first + b, first + c])
        normals /= np.linalg.norm(normals, axis=1, keepdims=True)
        for point, normal, tex in zip(points, normals, uv, strict=True):
            verts.append([*point, *normal, *tex])

    for branch in range(90):
        angle = rng.uniform(0, math.tau)
        rad = rng.uniform(0.15, 0.55)
        height = rng.uniform(0.22, 0.76)
        start = np.array([0.0, 0.08, 0.0])
        end = np.array([math.cos(angle) * rad, height, math.sin(angle) * rad])
        axis = end - start
        direction = axis / np.linalg.norm(axis)
        side = np.cross(direction, [0, 0, 1.0])
        if np.linalg.norm(side) < 0.01:
            side = np.cross(direction, [1.0, 0, 0])
        side /= np.linalg.norm(side)
        other = np.cross(direction, side)
        # Three tapered sides give each twig a closed cross-section.
        for j in range(3):
            a = j * math.tau / 3
            b = (j + 1) * math.tau / 3
            p = side * math.cos(a) + other * math.sin(a)
            q = side * math.cos(b) + other * math.sin(b)
            x = start + p * 0.006
            y = start + q * 0.006
            z = end + q * 0.0025
            w = end + p * 0.0025
            tri(x, y, z, [(0.10, 0.64), (0.18, 0.64), (0.18, 0.82)])
            tri(x, z, w, [(0.10, 0.64), (0.18, 0.82), (0.10, 0.82)])
        for j in range(9):
            t = 0.38 + j * 0.065
            center = start + axis * t
            for sign in (-1, 1):
                theta = angle + sign * rng.uniform(0.65, 1.18)
                tilt = rng.uniform(-0.05, 0.8)
                leaf(
                    center,
                    rng.uniform(0.075, 0.13),
                    rng.uniform(0.022, 0.035),
                    theta,
                    tilt,
                    int(t > 0.78),
                )
        # Flowers originate exactly at the twig end, never in free space.
        if branch % 3 == 0:
            center = end
            for j in range(5):
                a = j * math.tau / 5
                side = np.array([math.cos(a), 0, math.sin(a)])
                cross = np.array([-side[2], 0, side[0]])
                tip = center + side * 0.019 + np.array([0, 0.004, 0])
                left = center + side * 0.009 - cross * 0.006
                right = center + side * 0.009 + cross * 0.006
                tri(center, tip, left, [(0.66, 0.68), (0.73, 0.68), (0.70, 0.71)])
                tri(center, right, tip, [(0.66, 0.68), (0.70, 0.65), (0.73, 0.68)])
    vertices = np.array(verts, dtype="<f4")
    vertices[:, :3] *= [1.28, 1.4, 1.28]
    vertices[:, 3:6] /= [1.28, 1.4, 1.28]
    vertices[:, 3:6] /= np.linalg.norm(vertices[:, 3:6], axis=1)[:, None]
    indices = np.array(faces, dtype="<u2")
    return vertices, indices


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--tools-root", type=Path, required=True)
    p.add_argument("--output-root", type=Path, required=True)
    a = p.parse_args()
    sys.path.insert(0, str(a.tools_root / "aurelia"))
    from canopy import pack
    from cook import load_cooker

    v, f = geometry()
    payload, count, dims, sizes = pack(
        load_cooker(a.tools_root, "architecture"),
        NAME,
        atlas(),
        v,
        f,
        material_name="Garden myrtle foliage",
        double_sided=True,
    )
    rel = Path("assets/generated/aurelia") / (NAME + ".glb")
    out = a.output_root / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(payload)
    meta = {
        "id": NAME,
        "category": "environment",
        "source": "tools/assets/aurelia/myrtle.py",
        "export": rel.as_posix(),
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "base_center",
        "dimensions_m": dims,
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": count,
        "texture_sizes": sizes,
        "license": "Original Nemisis artwork",
        "sha256": hashlib.sha256(payload).hexdigest(),
    }
    out.with_suffix(".metadata.json").write_text(json.dumps(meta, indent=2) + "\n")
    row = {
        "id": NAME,
        "kind": "mesh",
        "source": meta["source"],
        "cooked": meta["export"],
        "streamable": True,
        "priority": 42,
        "estimated_bytes": len(payload),
        "tags": [
            "environment",
            "aurelia",
            "original",
            "botany",
            "myrtle",
            "category:Nature/Shrubs",
        ],
    }
    (a.output_root / "stage").mkdir(exist_ok=True)
    (a.output_root / "stage/catalog-rows.json").write_text(
        json.dumps([row], indent=2) + "\n"
    )
    print(count, dims, len(payload), meta["sha256"])


if __name__ == "__main__":
    main()
