"""An original riverside study, glazed clock face and worn PBR finishes for Logge."""

import io
from math import cos, sin, tau

import numpy as np
from PIL import Image, ImageDraw

# Atlas coordinates in pixels. Model.vertex leaves six pixels of bleed per edge.
PANELS = {"study": (0, 0, 288, 208), "dial": (288, 0, 224, 208)}
# Albedo, roughness, metallic.
SURFACES = {
    "walnut": ((109, 55, 33), 141, 0),
    "maple": ((205, 132, 65), 116, 0),
    "leather": ((128, 57, 34), 168, 0),
    "brass": ((230, 170, 82), 100, 226),
    "iron": ((55, 54, 53), 154, 185),
    "patina": ((57, 112, 103), 150, 107),
    "ivory": ((235, 219, 180), 146, 0),
    "blue": ((34, 69, 98), 105, 0),
    "brick": ((189, 87, 52), 199, 0),
    "leaf": ((68, 105, 43), 178, 0),
    "sage": ((129, 154, 77), 172, 0),
    "ruby": ((205, 42, 59), 170, 0),
    "lilac": ((121, 92, 161), 181, 0),
    "cream": ((248, 192, 154), 191, 0),
    "stone": ((181, 165, 136), 216, 0),
    "ink": ((42, 31, 31), 170, 0),
}
for i, key in enumerate(SURFACES):
    PANELS[key] = (128 * (i % 4), 208 + 76 * (i // 4), 128, 76)


def hillside():
    """Sunset over an aqueduct. Shadowed arches frame the ochre skyline."""
    im = Image.new("RGB", (288, 208))
    d = ImageDraw.Draw(im)
    for y in range(208):
        u = min(1, y / 107)
        d.line((0, y, 287, y), (int(88 + u * 160), int(138 + u * 47), 132))
    d.ellipse((186, 47, 219, 80), "#ffe6ac")
    for x, y, w in [(66, 42, 79), (126, 62, 42), (211, 38, 59), (15, 54, 81)]:
        d.polygon([(x, y), (x + w, y + 3), (x + w // 3, y - 4)], "#ffcf9f")
    d.polygon(
        [
            (0, 98),
            (44, 71),
            (83, 91),
            (172, 76),
            (216, 99),
            (280, 55),
            (288, 145),
            (0, 145),
        ],
        "#9c8077",
    )
    d.polygon(
        [(0, 132), (146, 101), (182, 136), (288, 95), (288, 192), (0, 190)], "#88684b"
    )
    d.rectangle((0, 126, 287, 207), "#78908c")
    rng = np.random.default_rng(623)
    for x in range(32, 215, 8):
        y = int(89 + (x - 116) ** 2 / 490 + rng.uniform(-5, 6))
        d.rectangle((x, y, x + 12, 118), "#e8ba7a")
        d.rectangle((x, y, x + 4, 115), "#915747")
        d.polygon([(x - 1, y), (x + 5, y - 6), (x + 13, y)], "#9c4832")
    d.pieslice((110, 53, 144, 96), 180, 360, "#3d756a")
    d.rectangle((111, 75, 143, 106), "#f2cb8f")
    d.rectangle((124, 48, 129, 57), "#613c35")
    for x in (114, 123, 132):
        d.rectangle((x, 78, x + 4, 91), "#6f4a38")
    for i in range(70):
        x, y = int(rng.normal(196, 21)), int(rng.uniform(126, 200))
        d.line((x, y, x + int(rng.uniform(4, 22)), y), "#f1bd76")
    for x in range(-10, 300, 41):
        d.arc((x, 99, x + 41, 175), 180, 360, "#573836", 8)
        d.arc((x + 2, 102, x + 41, 175), 180, 340, "#c77e48", 3)
        d.rectangle((x, 135, x + 6, 148), "#5b3837")
    d.rectangle((0, 94, 287, 102), "#763c30")
    d.line((0, 94, 287, 94), "#ffcc7c", 2)
    for x, y in [(6, 150), (22, 107), (44, 155), (62, 173), (251, 158), (273, 122)]:
        d.polygon(
            [
                (x - 12, 204),
                (x - 9, y - 12),
                (x, y - 77),
                (x + 8, y - 26),
                (x + 10, 204),
            ],
            "#2b473e",
        )
    d.polygon(
        [(0, 132), (97, 171), (211, 203), (288, 148), (288, 208), (0, 208)], "#4f5130"
    )
    return np.asarray(im, float)


def clock_face():
    im = Image.new("RGB", (224, 208), "#e9dcb6")
    d = ImageDraw.Draw(im)
    for r, ink, w in [(96, "#1c3947", 9), (85, "#994c31", 2), (60, "#c4904e", 2)]:
        d.ellipse((112 - r, 104 - r, 112 + r, 104 + r), outline=ink, width=w)
    for j in range(60):
        a = j * tau / 60

        def point(u, v, a=a):
            return 112 + cos(a) * u + sin(a) * v, 104 + sin(a) * u - cos(a) * v

        d.line([point(0, 84), point(0, 79 if j % 5 == 0 else 81)], "#183242", 2)
        if j % 5:
            continue
        label = (
            "XII",
            "I",
            "II",
            "III",
            "IV",
            "V",
            "VI",
            "VII",
            "VIII",
            "IX",
            "X",
            "XI",
        )[j // 5]
        for k, c in enumerate(label):
            u = (k - (len(label) - 1) / 2) * 7
            if c == "I":
                d.line([point(u, 64), point(u, 76)], "#1f3031", 2)
            else:
                d.line(
                    [point(u - 3, 76), point(u + (3 if c == "X" else 0), 64)],
                    "#1f3031",
                    2,
                )
                d.line(
                    [point(u + 3, 76), point(u - (3 if c == "X" else 0), 64)],
                    "#1f3031",
                    2,
                )
    return np.asarray(im, float)


def texture():
    rgb = np.zeros((512, 512, 3))
    mr = np.zeros_like(rgb)
    height = np.zeros((512, 512))
    rng = np.random.default_rng(823)
    for key, (x, y, w, h) in PANELS.items():
        cell = np.s_[y : y + h, x : x + w]
        j, i = np.mgrid[:h, :w]
        dust = rng.normal(size=(h, w))
        cloud = np.asarray(
            Image.fromarray(rng.normal(size=(7, 9)).astype("f")).resize((w, h))
        )
        broad = 0.9 + 0.08 * cloud + 0.055 * dust
        relief = 0.12 * dust + cloud * 0.36
        if key in ("study", "dial"):
            base = hillside() if key == "study" else clock_face()
            rough, metal = 180, 0
            broad += 0.06 * np.sin(i * 2.8) * np.cos(j * 2.6)
            relief += 0.13 * np.sin(j * 2.6)
        else:
            base, rough, metal = SURFACES[key]
            if key in ("walnut", "maple"):
                vein = np.sin(j * 1.33 + 1.6 * cloud + np.sin(i * 0.062))
                relief += vein * 0.25
                broad += 0.13 * vein
            if metal:
                patina = cloud + dust * 0.42 > 1.13
                base = np.where(patina[..., None], (66, 100, 79), base)
                rough = rough + patina * 90
                metal = metal - patina * 96
            if key in ("sage", "leaf", "ruby", "lilac"):
                vein = np.cos(0.5 * i + np.abs(j - h / 2) * 0.76)
                broad += vein * 0.10 + 0.21 * np.exp(-0.4 * np.abs(j - h / 2))
                relief += 0.18 * vein
        rgb[cell] = broad[..., None] * base
        height[cell] = relief
        mr[cell] = np.stack(np.broadcast_arrays(255, rough + 9 * dust, metal), axis=2)

    def half(field):
        return field.reshape(256, 2, 256, 2, -1).mean(axis=(1, 3))

    def png(image):
        data = io.BytesIO()
        Image.fromarray(np.clip(image + 0.5, 0, 255).astype("uint8")).save(data, "PNG")
        return data.getvalue()

    dy, dx = np.gradient(half(height)[..., 0])
    normals = np.stack((-dx, -dy, np.ones_like(dx)), 2)
    normals /= np.linalg.norm(normals, axis=2, keepdims=True)
    return {
        "color.png": png(rgb),
        "mr.png": png(half(mr)),
        "normal.png": png(127.5 + 127.5 * normals),
    }
