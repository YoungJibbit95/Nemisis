"""Hand-painted Galleria shop window, patina, gilt tooling and bookbindings."""

import io

import numpy as np
from PIL import Image

SLOTS = (
    "teal",
    "sea",
    "oak",
    "gold",
    "bronze",
    "stone",
    "glass",
    "iron",
    "paper",
    "russet",
    "blue",
    "ochre",
)


def atlas():
    rng = np.random.default_rng(411)
    rgb = np.zeros((768, 768, 3))
    mr = np.zeros_like(rgb)
    relief = np.zeros((768, 768))
    j, i = np.mgrid[:192, :256]
    u, v = (i - 8) / 240, (j - 8) / 176
    edge = np.minimum.reduce((u, 1 - u, v, 1 - v))

    def noise(nx, ny):
        return np.array(
            Image.fromarray(rng.standard_normal((ny, nx)).astype("f")).resize(
                (256, 192), Image.Resampling.BICUBIC
            )
        )

    for k, key in enumerate(SLOTS):
        x, y = k % 3 * 256, k // 3 * 192
        rect = np.s_[y : y + 192, x : x + 256]
        cloud, grit, fine = noise(8, 7), noise(47, 37), noise(256, 192)
        tint = 0.061 * cloud + 0.049 * grit + 0.053 * fine
        bump = 0.084 * fine + 0.061 * grit
        rough = 184 + 13 * cloud + 9 * fine
        metal = 0
        if key in ("teal", "sea", "oak"):
            grain = noise(7, 149) + 0.39 * noise(10, 45)
            flake = (edge + 0.014 * grain + 0.027 * grit + 0.012 * fine < 0.012) | (
                grain + grit + cloud > 4.24
            )
            paint = {"teal": (23, 69, 67), "sea": (43, 105, 95), "oak": (95, 54, 32)}[
                key
            ]
            base = np.where(flake[..., None], (154, 103, 63), paint)
            tint += 0.067 * grain
            bump += 0.16 * grain - 0.27 * flake
        elif key in ("gold", "bronze", "iron"):
            base = {
                "gold": (255, 195, 91),
                "bronze": (156, 96, 44),
                "iron": (37, 34, 32),
            }[key]
            stain = cloud + grit * 0.75 + fine * 0.29 > (2.4 if key == "gold" else 1.52)
            base = np.where(stain[..., None], (92, 88, 56), base)
            metal = 172 - 108 * stain
            rough = 88 + 22 * grit + 81 * stain
            tint += 0.16 * (1 - v)
        elif key == "stone":
            wave = np.sin(u * 4 + v * 12 + 0.45 * cloud + 0.11 * grit + 0.03 * fine)
            vein = np.exp(-15 * abs(wave))
            base = (201, 173, 136)
            tint -= 0.23 * vein
            bump += 0.18 * grit - 0.26 * vein
        elif key == "glass":
            # Glazed backing, warm interior below cool reflections of the arcade.
            streak = v + 0.38 * u + 0.031 * cloud
            arc = abs(u - 0.5) ** 2 + 0.09
            lights = ((streak % 0.83) < 0.05) | (abs(v - arc) < 0.014)
            frame = ((u * 4) % 1 < 0.035) | (abs(v - 0.33) < 0.018)
            glow = np.clip(1 - 2.7 * (u - 0.5) ** 2 - 2.2 * (v - 0.34) ** 2, 0, 1)
            base = (
                np.array([37, 44, 46])
                + glow[..., None] * np.array([127, 76, 15])
                + np.clip(0.45 - v, 0, 1)[..., None] * np.array([30, 82, 143])
            )
            tint = (
                0.022 * cloud
                + 0.017 * fine
                + 0.18 * lights
                - 0.19 * frame
                - 0.23 * np.exp(-11 * abs(edge))
            )
            rough = 51 + 4 * grit
            metal = 47
            bump = 0.018 * cloud
        elif key == "paper":
            base = (231, 201, 146)
            tint += 0.08 * noise(4, 170)
        else:
            binding = {
                "russet": (129, 43, 34),
                "blue": (38, 60, 78),
                "ochre": (130, 87, 41),
            }[key]
            line = (
                (abs(v - 0.158) < 0.024)
                | (abs(v - 0.824) < 0.017)
                | (abs(v - 0.897) < 0.014)
            )
            tooling = (abs(abs(u - 0.5) * 0.24 + abs(v - 0.413) - 0.12) < 0.013) | (
                abs(v - 0.625) < 0.007
            )
            foil = (line | tooling) & (grit + fine < 2.1)
            base = np.where(foil[..., None], (236, 178, 77), binding)
            bump += 0.32 * foil
            metal = foil * 105
            tint -= 0.33 * np.exp(-22 * abs(edge))

        rgb[rect] = np.asarray(base) * (1 + tint[..., None])
        relief[rect] = bump
        mr[rect][..., 1] = rough
        mr[rect][..., 2] = metal

    def down(a):
        return a.reshape(384, 2, 384, 2, -1).mean(axis=(1, 3))

    dy, dx = np.gradient(down(relief)[:, :, 0])
    normal = np.stack([-dx, -dy, np.ones_like(dy)], axis=2)
    normal = 127.5 + 127.5 * normal / np.linalg.norm(normal, axis=2, keepdims=True)

    def png(array):
        buf = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(array + 0.5, 0, 255))).save(buf, "PNG")
        return buf.getvalue()

    return {"base.png": png(rgb), "mr.png": png(down(mr)), "normal.png": png(normal)}
