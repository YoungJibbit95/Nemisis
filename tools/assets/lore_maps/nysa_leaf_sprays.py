"""Opaque curved, cut-to-shape broadleaf clusters for Nysa's trees and eaves."""

from functools import lru_cache
from math import cos, sin, tau
from random import Random

import numpy as np
from PIL import Image, ImageFilter

from surfaces import FOREST_STAND, NATURAL_SOURCE, RAIN_SPRAY
from natural_mesh import tube


def source(material):
    name = "nysa_forest_stand" if material == FOREST_STAND else "nysa_leaf_spray"
    with Image.open(NATURAL_SOURCE / (name + ".png")) as image:
        return image.convert("RGBA")


def textures(material=RAIN_SPRAY):
    image = source(material)
    # Extend colour into transparent gaps for the small sub-texel difference
    # between the sampled silhouette and the original photograph.
    premul = image.convert("RGBa")
    channels = [
        np.asarray(channel.filter(ImageFilter.GaussianBlur(7)), dtype=float)
        for channel in premul.split()
    ]
    alpha = np.asarray(image.getchannel("A"), dtype=float) / 255
    bleed = (
        np.stack(channels[:3], axis=-1) * (255 / np.maximum(1, channels[3]))[..., None]
    )
    rgb = np.asarray(image.convert("RGB")) * alpha[..., None] + bleed * (
        1 - alpha[..., None]
    )
    lum = rgb @ np.array([0.213, 0.715, 0.072]) / 255
    gy, gx = np.gradient(lum)
    n = np.stack((-gx * 0.8, gy * 0.8, np.ones_like(lum)), axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    rough = np.clip(
        (0.67 if material == FOREST_STAND else 0.48) + 0.20 * lum, 0.46, 0.86
    )
    orm = np.stack((np.ones_like(lum), rough, np.zeros_like(lum)), axis=-1)
    return [
        Image.fromarray(np.uint8(np.clip(a, 0, 255)))
        for a in (rgb, (n * 0.5 + 0.5) * 255, orm * 255)
    ]


@lru_cache(maxsize=4)
def silhouette(cells, material):
    # March small triangles only along the boundary. Long interior strips share
    # two triangles each, independent of the texture resolution.
    mask = np.asarray(
        source(material)
        .getchannel("A")
        .resize((cells + 1, cells + 1), Image.Resampling.BILINEAR)
    )
    faces = []

    def clip(corners):
        polygon = []
        for a, b in zip(corners, corners[1:] + corners[:1]):
            if a[2] >= 0.46:
                polygon.append(a[:2])
            if (a[2] >= 0.46) != (b[2] >= 0.46):
                t = (0.46 - a[2]) / (b[2] - a[2])
                polygon.append((a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])))
        if len(polygon) >= 3:
            faces.append(polygon)

    for y in range(cells):
        x = 0
        while x < cells:
            full = min(mask[y : y + 2, x : x + 2].flat) >= 118
            if full:
                end = x + 1
                while end < cells and min(mask[y : y + 2, end + 1]) >= 118 and end % 5:
                    end += 1
                faces.append(
                    [
                        (x / cells, y / cells),
                        (end / cells, y / cells),
                        (end / cells, (y + 1) / cells),
                        (x / cells, (y + 1) / cells),
                    ]
                )
                x = end
                continue
            corners = [
                (a / cells, b / cells, float(mask[b, a]) / 255)
                for a, b in ((x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1))
            ]
            clip([corners[0], corners[1], corners[2]])
            clip([corners[0], corners[2], corners[3]])
            x += 1
    return faces


def spray(mesh, foot, heading, width, rise, reach, cells=15, material=RAIN_SPRAY):
    sideways = (-sin(heading), cos(heading))
    for uv in silhouette(cells, material):
        points = []
        for u, v in uv:
            t = 1 - v
            lateral = (u - 0.46) * width
            extension = reach * (
                t + 0.15 * sin(t * 3.14)
            ) + lateral * lateral * 0.20 / max(1, abs(width))
            points.append(
                (
                    foot[0] + cos(heading) * extension + sideways[0] * lateral,
                    foot[1] + rise * t + 0.13 * width * sin(t * 3.14),
                    foot[2] + sin(heading) * extension + sideways[1] * lateral,
                )
            )
        if len(points) == 4:
            mesh.quad(material, *points, uv)
        else:
            mesh.triangle(material, *points)
            mesh.batches[material][2][-3:] = uv


def build(w):
    rng = Random(41382)
    for name, x, y, z, width, depth, height in w.rooms:
        if name == "observation":
            continue
        for side in (-1, 1):
            for offset in (-0.39, -0.27, 0.28, 0.39):
                pos = (
                    x + width * offset,
                    y + height + 0.12,
                    z + side * (depth * 0.5 + 0.42),
                )
                spray(
                    w.core,
                    pos,
                    side * 1.57 + rng.uniform(-0.31, 0.31),
                    rng.uniform(1.18, 1.72),
                    -rng.uniform(1.2, 2.8),
                    rng.uniform(0.28, 0.51),
                )
        # A live root mat wraps the broad windowless flanks. Trail vertically on
        # the wall first, then lean into open air near the damp lower ledges.
        for side in (-1, 1):
            for j in range(7):
                offset = depth * ((j + 0.5) / 7 - 0.5)
                foot = (x + side * (width / 2 + 0.28), y + height + 0.23, z + offset)
                length = rng.uniform(1.9, height * 0.80)
                middle = (
                    foot[0] + side * 0.16,
                    foot[1] - length * 0.47,
                    foot[2] + rng.uniform(-0.26, 0.26),
                )
                tip = (
                    foot[0] + side * 0.19,
                    foot[1] - length,
                    foot[2] + rng.uniform(-0.39, 0.39),
                )
                tube(w.core, [foot, middle, tip], [0.075, 0.052, 0.015], 6)
                for anchor in (foot, middle):
                    spray(
                        w.core,
                        anchor,
                        (0 if side > 0 else 3.14) + rng.uniform(-0.5, 0.5),
                        rng.uniform(0.98, 1.54),
                        -length * 0.61,
                        rng.uniform(0.23, 0.48),
                        12,
                    )
    for key, _, x, y, z, _, _, _, _ in w.boxes:
        if not key.startswith("trunk") or not key[5:].isdigit():
            continue
        for j in range(8):
            a = tau * (j / 8 + rng.uniform(-0.04, 0.04))
            pos = (
                x + 2.8 * cos(a),
                y / 0.32 * rng.uniform(0.68, 0.84),
                z + 2.8 * sin(a),
            )
            spray(w.core, pos, a, 2.8, rng.uniform(-0.8, 0.5), 2.9, 12)
    for x, z in (
        (-19, 14),
        (-17, 18),
        (-8, 12),
        (8, 11),
        (12, 7),
        (-38, 31),
        (-54, 40),
        (-32, 36),
        (5, 29),
        (11, 28),
        (19, 28),
        (36, 26),
        (49, 28),
        (54, -28),
        (-39, -34),
        (-34, -36),
        (-59, -25),
        (-49, 20),
        (39, -31),
        (55, -43),
    ):
        for j in range(4):
            a = tau * j / 4 + rng.uniform(-0.46, 0.46)
            spray(
                w.detail,
                (x, 0.03, z),
                a,
                rng.uniform(0.61, 1.16),
                rng.uniform(0.49, 1.12),
                rng.uniform(0.58, 1.0),
                12,
            )
