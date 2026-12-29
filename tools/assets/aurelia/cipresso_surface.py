"""Original bark, cypress scales and woodland floor tiles in one opaque PBR atlas."""
from io import BytesIO
from math import cos, sin
from random import Random

import numpy as np
from PIL import Image, ImageDraw

# The first three rectangles share the same layout for differently aged sprays.
TILES = ((0, 0, 224, 800), (224, 0, 448, 800), (448, 0, 672, 800),
         (672, 0, 1024, 1024), (0, 800, 192, 1024), (192, 800, 384, 1024),
         (384, 800, 544, 1024), (544, 800, 672, 1024))


def uv(tile, u, v):
    x, y, a, b = TILES[tile]
    return (x + 6 + (a - x - 12) * u) / 1024, (y + 6 + (b - y - 12) * v) / 1024


def sprays(seed):
    # Overpaint from the deep, shaded branches to the exposed tip fans.
    rng = Random(seed)
    field = Image.new("L", (224, 800), 62)
    draw = ImageDraw.Draw(field)
    for i in range(510):
        x, y = rng.uniform(-12, 236), rng.uniform(0, 875)
        angle = rng.uniform(-0.74, 0.74)
        l = rng.uniform(27, 86)
        value = rng.uniform(52, 124) + i * 0.059
        for j in range(12):
            t = j / 12
            a, b = x + sin(angle) * t * l, y - cos(angle) * t * l
            for sign in (-1, 1):
                d = angle + sign * (0.28 + 0.51 * (1 - t))
                reach = (1 - t * 0.69) * l * rng.uniform(0.19, 0.37)
                end = a + sin(d) * reach, b - cos(d) * reach
                draw.line([(a, b), end], int(value * 0.65), 4)
                draw.line([(a, b), end], int(value * (1.06 + t * 0.44)), 2)
                draw.line([(a, b), (a + sin(angle) * 7, b - cos(angle) * 7)], int(value), 2)
    return np.asarray(field, dtype=np.float32)


def atlas(style):
    rng = np.random.default_rng(4137)
    color = np.zeros((1024, 1024, 3), dtype=np.float32)
    relief = np.zeros((1024, 1024), dtype=np.float32)
    surface = np.zeros_like(color)
    surface[:, :, 0] = 255
    evergreen = [(58, 86, 51), (53, 87, 67), (69, 92, 48)][style]
    for k, (left, top, right, bottom) in enumerate(TILES):
        sl = np.s_[top:bottom, left:right]
        h, w = bottom - top, right - left
        j, i = np.indices((h, w), dtype=np.float32)
        u, v = i / w, j / h

        def grain(width, height):
            f = rng.standard_normal((height, width), dtype=np.float32)
            return np.asarray(Image.fromarray(f).resize((w, h), Image.Resampling.BICUBIC))

        fine = grain(w, h)
        age = grain(8, 19)
        if k < 3:
            density = sprays(131 + k) / 145
            scale = (0.83, 1.04, 1.31)[k]
            pigment = np.array(evergreen) * scale + np.array([14, 9, 0]) * k ** 2 / 4
            shade = (0.43 + 0.64 * density + 0.049 * fine + 0.067 * age) * (1.23 - 0.58 * v)
            color[sl] = pigment * shade[..., None]
            relief[sl] = density * 0.73 + 0.12 * fine
            surface[sl][:, :, 1] = 202 - 24 * density + 4 * age
        elif k == 3:
            # Fissures, lichen and split ochre ridges follow the taper of the bole.
            warp = grain(11, 12) * 2.8 + grain(39, 61) * 0.85
            grooves = np.sin((i + warp) * 0.36 + np.sin(i * 0.037)) * 0.5 + 0.5
            fibers = grain(178, 14)
            crack = (grooves < 0.091) | (fibers < -1.84)
            moss = np.clip((age + grain(56, 144) * 0.66 - 1.55) * 1.8, 0, 1)
            wood = (0.89 + grooves * 0.18 + 0.095 * fibers + 0.085 * fine - 0.26 * crack)
            color[sl] = wood[..., None] * ((101, 75, 50) + moss[..., None] * (18, 46, 34))
            relief[sl] = -1.81 * crack + 0.6 * grooves + fibers * 0.34 + 0.14 * fine
            surface[sl][:, :, 1] = 218 + 8 * age
        else:
            rgb = ((76, 105, 45), (143, 157, 71), (236, 218, 180), (199, 144, 48))[k-4]
            rib = np.exp(-abs(u-0.5) * 57)
            vein = np.cos((v + 0.44 * abs(u - 0.5)) * 50)
            factor = 1.16 - 0.53 * v + rib * 0.31 + vein * 0.082 + 0.04 * age
            color[sl] = factor[..., None] * rgb
            relief[sl] = 0.58 * rib + 0.22 * vein
            surface[sl][:, :, 1] = 161 + v * 20
    height = relief.reshape(512, 2, 512, 2).mean((1, 3))
    dy, dx = np.gradient(height)
    slope = np.stack((-dx, -dy, np.ones_like(dx)), axis=2)
    normal = 127.5 + 127.5 * slope / np.linalg.norm(slope, axis=2, keepdims=True)

    def encode(data, fmt):
        b = BytesIO()
        Image.fromarray(np.uint8(np.clip(data + 0.5, 0, 255))).save(b, fmt, quality=91, subsampling=0)
        return b.getvalue()

    return {"color.jpg": encode(color, "JPEG"),
            "rough.png": encode(surface.reshape(512, 2, 512, 2, 3).mean((1, 3)), "PNG"),
            "normal.png": encode(normal, "PNG")}
