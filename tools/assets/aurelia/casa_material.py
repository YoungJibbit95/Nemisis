"""One atlas per house. Keep the Isolato plaster, roof and moulding palette."""

import io

import numpy as np
from isolato_material import ATLAS, texture, uv
from PIL import Image, ImageDraw

STYLES = {"osteria": "vino", "fioraio": "ochre"}
CELLS = (
    "floor",
    "wall",
    "fresco",
    "sign",
    "plank",
    "panel",
    "glass",
    "glow",
    "cloth",
    "wine",
    "leaf",
    "porcelain",
    "clay",
    "olive",
    "rose",
    "petal",
)
REGION = {
    "floor": (0, 768, 256, 256),
    "fresco": (256, 768, 256, 256),
    "wall": (512, 768, 256, 256),
    "sign": (768, 0, 256, 128),
}
for i, key in enumerate(CELLS[4:]):
    REGION[key] = (768 + 128 * (i % 2), 128 + 128 * (i // 2), 128, 128)


def mapped(key, u, v):
    if key in ATLAS:
        a, b = uv(key, u, v)
        return a * 0.75, b * 0.75
    x, y, w, h = REGION[key]
    return (x + 6 + (w - 12) * u) / 1024, (y + 6 + (h - 12) * v) / 1024


def emblem(style):
    # Hand drawn Roman sign, not dependent on installed workstation fonts.
    letters = {
        "V": [(0, 0, 4, 10, 8, 0)],
        "I": [(4, 0, 4, 10), (1, 0, 7, 0), (1, 10, 7, 10)],
        "N": [(0, 10, 0, 0, 8, 10, 8, 0)],
        "O": [(2, 0, 6, 0, 8, 2, 8, 8, 6, 10, 2, 10, 0, 8, 0, 2, 2, 0)],
        "F": [(0, 10, 0, 0, 8, 0), (0, 5, 6, 5)],
        "R": [(0, 10, 0, 0, 6, 0, 8, 2, 8, 4, 6, 5, 0, 5), (3, 5, 8, 10)],
    }
    image = Image.new("L", (256, 128))
    pen = ImageDraw.Draw(image)
    pen.rectangle((10, 12, 245, 115), outline=230, width=3)
    word = "VINO" if style == "osteria" else "FIORI"
    for i, letter in enumerate(word):
        x = 128 + (i - len(word) / 2) * 42 + 5
        for line in letters[letter]:
            pen.line(
                [(x + 4 * a, 30 + 7 * b) for a, b in zip(line[::2], line[1::2])],
                fill=255,
                width=6,
            )
    return np.array(image) / 255


def fresco(style):
    """Sunset, receding ridges and umbrella pines for the framed wall paintings."""
    im = Image.new("RGB", (256, 256), (234, 178, 108))
    pen = ImageDraw.Draw(im)
    pen.ellipse((118, 47, 194, 123), fill=(255, 231, 141))
    for j, c in enumerate(((182, 101, 70), (145, 79, 63), (68, 95, 84), (45, 64, 59))):
        pen.polygon(
            [(x, 108 + 30 * j + 23 * np.sin(0.023 * x + 2 * j)) for x in range(256)]
            + [(255, 255), (0, 255)],
            fill=c,
        )
    for x, y in ((42, 145), (185, 200), (213, 208)):
        pen.line((x, y, x + 2, y - 87), fill=(57, 51, 39), width=4)
        for t in range(5):
            a = x + t * 13 - 26
            b = y - 87 + 2 * (t - 2) ** 2
            pen.line((x, y - 45, a, b), fill=(47, 53, 38), width=2)
            pen.ellipse(
                (a - 21, b - 18, a + 20, b + 8),
                fill=(51, 66, 44) if style == "osteria" else (51, 85, 71),
            )
    return np.array(im)


def materials(style):
    old = texture(STYLES[style])
    color = np.zeros((1024, 1024, 3))
    mr = np.zeros_like(color)
    bump = np.zeros((1024, 1024))
    rng = np.random.default_rng(411)
    warm = style == "osteria"
    paint = (114, 40, 33) if warm else (28, 92, 81)
    for key, (x, y, w, h) in REGION.items():
        rect = np.s_[y : y + h, x : x + w]
        j, i = np.mgrid[:h, :w]
        u, v = (i - 6) / (w - 12), (j - 6) / (h - 12)

        def noise(nx, ny, size=(w, h)):
            return np.array(
                Image.fromarray(rng.standard_normal((ny, nx)).astype("f")).resize(
                    size, Image.Resampling.BICUBIC
                )
            )

        cloud, grit, fine = noise(6, 7), noise(38, 33), noise(w, h)
        shade = 1 + 0.052 * cloud + 0.038 * grit + 0.035 * fine
        relief = 0.136 * grit + 0.085 * fine
        rough = 184 + 12 * cloud
        metal = 0
        if key == "floor":
            a, b = abs(u * 4 % 1 - 0.5), abs(v * 4 % 1 - 0.5)
            star = (np.maximum(a, b) < 0.206) | (a + b < 0.29)
            edge = (a + b > 0.773) | (np.minimum(a, b) < 0.031)
            joint = (a > 0.477) | (b > 0.477)
            base = np.where(star[..., None], paint, (217, 186, 138))
            base = np.where(
                edge[..., None], (161, 99, 65) if warm else (72, 122, 114), base
            )
            shade -= 0.42 * joint + 0.16 * (abs(a + b - 0.41) < 0.023)
            relief += 0.17 * star - 0.61 * joint
            rough -= 47
        elif key == "wall":
            base = (227, 181, 125) if warm else (234, 219, 179)
            shade += (
                0.18 * np.cos(u * 6.28) * np.sin(v * 3.14) - 0.31 * abs(2 * v - 1) ** 3
            )
        elif key == "fresco":
            base = fresco(style)
        elif key == "sign":
            foil = emblem(style)
            base = np.where(foil[..., None] > 0, (255, 225, 147), paint)
            relief += foil * 0.61
            metal = foil * 121
        elif key in ("plank", "panel"):
            base = paint if key == "panel" else (127, 73, 43)
            grain = noise(5, 113)
            shade += 0.107 * grain
            relief += 0.171 * grain
            inset = np.minimum.reduce((u, v, 1 - u, 1 - v))
            if key == "panel":
                shade += 0.25 * (abs(inset - 0.102) < 0.022) - 0.31 * (
                    abs(inset - 0.146) < 0.02
                )
        elif key == "glass":
            base = (143, 189, 193)
            shade += (
                0.41 * (1 - v)
                - 0.49 * (abs(u - 0.5) > 0.457)
                - 0.19 * ((v + 0.37 * u) % 0.41 < 0.045)
            )
            rough = 66
            metal = 43
        elif key == "cloth":
            a, b = u * 11 % 1 < 0.5, v * 11 % 1 < 0.5
            base = np.where((a & b)[..., None], paint, (255, 232, 177))
            shade -= 0.23 * (a ^ b)
        else:
            base = {
                "glow": (255, 230, 145),
                "wine": (74, 38, 31),
                "leaf": (69, 127, 51),
                "porcelain": (240, 219, 178),
                "clay": (185, 86, 52),
                "olive": (38, 68, 34),
                "rose": (204, 45, 57),
                "petal": (254, 180, 61),
            }[key]
            if key in ("porcelain", "wine", "olive", "glow"):
                rough = 72
        color[rect] = np.asarray(base) * shade[..., None]
        bump[rect] = relief
        mr[rect][..., 1] = rough
        mr[rect][..., 2] = metal

    def down(a):
        return a.reshape(512, 2, 512, 2, -1).mean(axis=(1, 3))

    dy, dx = np.gradient(down(bump)[:, :, 0])
    norm = np.stack((-dx, -dy, np.ones_like(dy)), axis=2)
    normals = 127.5 + 127.5 * norm / np.linalg.norm(norm, axis=2, keepdims=True)
    result = {}
    for (name, data), field in zip(old.items(), (color, down(mr), normals)):
        side = len(field) * 3 // 4
        field[:side, :side] = np.asarray(
            Image.open(io.BytesIO(data)).resize((side, side), Image.Resampling.LANCZOS)
        )
        buf = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(field + 0.5, 0, 255))).save(buf, "PNG")
        result[name.split(".")[0] + ".png"] = buf.getvalue()
    return result
