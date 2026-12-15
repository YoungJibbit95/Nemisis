"""Hand-dyed linen, chipped paint and veined travertine. Atlas cells include bleed."""

import io

import numpy as np
from PIL import Image

# Three full-width strips per subject, plus shared fittings and secondary details.
STRIPS = {
    "bucato": ("linen", "azure", "damask"),
    "carretto": ("pine", "verde", "sail"),
    "spolia": ("marble", "ashlar", "frieze"),
}
DETAIL = ("iron", "brass", "oak", "ochre", "cotto", "orange", "leaf", "coal")


def layout(style):
    slots = {key: (0, i * 128, 512, 128) for i, key in enumerate(STRIPS[style])}
    for i, key in enumerate(DETAIL):
        slots[key] = (i % 4 * 128, 384 + i // 4 * 64, 128, 64)
    return slots


def texture(style):
    rng = np.random.default_rng(1425)
    color = np.empty((512, 512, 3))
    height = np.empty((512, 512))
    mr = np.zeros_like(color)
    for name, (x, y, w, h) in layout(style).items():
        rect = np.s_[y : y + h, x : x + w]
        j, i = np.mgrid[:h, :w]
        u, v = (i - 6) / (w - 12), (j - 6) / (h - 12)

        def noise(nx, ny, size=(w, h)):
            a = rng.standard_normal((ny, nx)).astype("f")
            return np.array(Image.fromarray(a).resize(size, Image.Resampling.BICUBIC))

        fine = noise(w, h)
        cloud = noise(w // 32, h // 24)
        grit = noise(w // 6, h // 6)
        weather = 0.077 * cloud + 0.043 * grit + 0.05 * fine

        def put(
            base, tint, relief, rough=198, metal=0, *, rect=rect, cloud=cloud, fine=fine
        ):
            color[rect] = np.asarray(base) * (1 + tint[..., None])
            height[rect] = relief
            mr[rect][..., 1] = rough - 13 * cloud + 8 * fine
            mr[rect][..., 2] = metal

        if name in ("linen", "azure", "damask", "sail"):
            ground, dye = {
                "linen": ((246, 234, 201), (150, 63, 38)),
                "azure": ((46, 92, 138), (239, 228, 190)),
                "damask": ((165, 30, 35), (244, 191, 91)),
                "sail": ((244, 215, 164), (169, 48, 31)),
            }[name]
            # A double selvedge and geometric needlework along the folded hems.
            edge = np.minimum(v, 1 - v)
            band = (abs(edge - 0.08) < 0.017) | (abs(edge - 0.127) < 0.008)
            if name == "sail":
                band |= u * 6 % 1 < 0.33
            elif name == "damask":
                # Sun / eight-pointed rosette over an empty field.
                a, b = (u - 0.5) * 1.1, v - 0.5
                d = np.hypot(a, b)
                phase = np.cos(8 * np.arctan2(b, a))
                band |= (
                    (abs(d - 0.177 - 0.066 * phase) < 0.021)
                    | (d < 0.058)
                    | (abs(d - 0.295) < 0.009)
                )
                band |= abs(np.abs((u * 20) % 1 - 0.5) * 0.11 + 0.015 - edge) < 0.009
            elif name == "azure":
                band |= abs(np.abs((u * 16) % 1 - 0.5) * 0.28 + 0.18 - edge) < 0.022
            else:
                band |= (abs(u - 0.95) < 0.006) | (abs(u - 0.05) < 0.006)
            thread = np.cos(i * 2.7) * np.sin(j * 2.6)
            grime = np.clip(v + 0.32 * cloud - 0.88, 0, 0.8)
            put(
                np.where(band[..., None], dye, ground),
                0.56 * weather + 0.05 * thread - 0.25 * grime,
                0.4 * thread + 0.07 * fine + 0.23 * band,
                219,
            )
        elif name in ("pine", "verde", "oak"):
            grain = noise(10, h) + 0.55 * noise(4, h // 3)
            knot = np.hypot((u - 0.24) * 2.5, v - 0.6)
            streak = np.sin(
                j * 1.6 + np.sin(i * 0.036) + cloud * 2 + 10 * np.exp(-6 * knot)
            )
            wear = (
                np.minimum(v, 1 - v) + 0.027 * grain + 0.032 * grit + 0.015 * fine
                < 0.036
            ) | (grain + grit > 2.88)
            base = {
                "pine": (170, 111, 63),
                "verde": (41, 104, 96),
                "oak": (103, 59, 38),
            }[name]
            put(
                np.where(wear[..., None], (195, 146, 90), base),
                weather + 0.104 * grain + 0.06 * streak - 0.22 * np.exp(-7 * knot),
                0.28 * grain + 0.07 * streak - 0.34 * wear,
                170 + 42 * wear,
            )
        elif name in ("marble", "ashlar", "frieze"):
            vein = np.abs(
                np.sin(11 * u - 2.8 * v + 0.46 * cloud + 0.117 * grit + 0.034 * fine)
            )
            pits = fine + grit > 2.5
            marks = np.exp(-13 * vein) + 0.4 * np.exp(-90 * abs(vein - 0.12))
            base = (209, 189, 155) if name == "marble" else (167, 139, 112)
            relief = 0.22 * grit - 0.6 * pits - 0.39 * marks
            if name == "frieze":
                # Worn Greek key carved into the abacus.
                a, b = (u * 12) % 1, v
                key = (
                    ((a < 0.2) & (b > 0.43) & (b < 0.9))
                    | ((a < 0.6) & (b > 0.39) & (b < 0.57))
                    | ((a < 0.83) & (b > 0.76) & (b < 0.9))
                    | ((a > 0.65) & (a < 0.83) & (b > 0.08) & (b < 0.81))
                    | (b < 0.19)
                )
                relief -= 0.85 * key
                base = np.where(key[..., None], (122, 89, 61), (231, 204, 161))
            put(
                base,
                weather + 0.06 * grit - 0.37 * marks - 0.38 * pits,
                relief,
                189 + 26 * pits,
            )
        else:
            base = {
                "iron": (55, 52, 49),
                "brass": (223, 156, 62),
                "ochre": (240, 166, 64),
                "cotto": (179, 80, 48),
                "orange": (247, 126, 17),
                "leaf": (69, 92, 39),
                "coal": (82, 68, 61),
            }[name]
            if name in ("iron", "brass"):
                rust = cloud + 0.5 * grit + 0.22 * fine > 1.17
                put(
                    np.where(rust[..., None], (134, 68, 35), base),
                    weather,
                    0.15 * grit + 0.37 * rust,
                    112 + 94 * rust,
                    198 - 164 * rust,
                )
            else:
                put(base, weather, 0.16 * grit + 0.16 * fine)

    def half(field):
        return field.reshape(256, 2, 256, 2, -1).mean(axis=(1, 3))

    dy, dx = np.gradient(half(height)[..., 0])
    slope = np.stack((-dx, -dy, np.ones_like(dx)), axis=-1)
    normal = 127.5 + 127.5 * slope / np.linalg.norm(slope, axis=2, keepdims=True)

    def png(image):
        stream = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(image + 0.5, 0, 255))).save(stream, "PNG")
        return stream.getvalue()

    return {"color.png": png(color), "mr.png": png(half(mr)), "normal.png": png(normal)}
