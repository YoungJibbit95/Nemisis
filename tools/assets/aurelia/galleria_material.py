"""Small stamped bindings, inlaid end boards and oxidised roof metals for Aurelia."""

import io
import math

import numpy as np
from PIL import Image, ImageDraw

# sRGB pigments, roughness, metallic and finish. One 4 x 4 atlas per object.
BINDINGS = [
    (115, 36, 36),
    (40, 82, 72),
    (169, 90, 43),
    (46, 60, 84),
    (212, 171, 106),
    (73, 48, 36),
    (141, 54, 27),
    (90, 95, 55),
]


def palette(kind):
    if kind.startswith("vault"):
        return {
            "iron": ((44, 63, 64), 132, 145, "oxide"),
            "edge": ((68, 109, 101), 144, 120, "oxide"),
            "brass": ((206, 148, 73), 92, 175, "oxide"),
            "milk": ((237, 215, 164), 62, 16, "opal"),
            "opal": ((153, 196, 199), 76, 80, "opal"),
            "sky": ((87, 136, 158), 85, 67, "opal"),
            "amber": ((200, 128, 64), 83, 80, "opal"),
            "rust": ((123, 66, 38), 200, 60, "oxide"),
        }
    green = kind == "libreria"
    paint = (41, 90, 79) if green else (130, 48, 40)
    return {
        "dark": ((53, 32, 24), 201, 0, "back"),
        "wood": ((114, 66, 38), 147, 0, "wood"),
        "paint": (paint, 129, 10, "wood"),
        "brass": ((211, 153, 72), 109, 166, "oxide"),
        "paper": ((208, 175, 121), 202, 0, "paper"),
        "crest": (paint, 134, 5, "intarsia"),
        "chip": ((173, 125, 69), 204, 0, "wood"),
        "shadow": ((72, 39, 20), 174, 0, "wood"),
        **{f"book{i}": (p, 143, 0, "binding") for i, p in enumerate(BINDINGS)},
    }


def stamp(style, i, moon):
    """Raise the gilt ornaments and recess the label panels. No external fonts."""
    im = Image.new("L", (512, 512))
    d = ImageDraw.Draw(im)
    if style == "binding":
        for y in [57, 118, 287, 389, 456]:
            d.rectangle((43, y - 4, 469, y + 9), fill=85)
            d.rectangle((43, y, 469, y + 4), fill=255)
        d.rounded_rectangle(
            (70, 146, 442, 264), radius=36, fill=76, outline=220, width=6
        )
        for k, w in enumerate((90, 122, 75)):
            y = 172 + k * 27
            d.line((256 - w, y, 256 + w, y), fill=252, width=8)
        # Roman numerals and lozenges embossed on the spine.
        chars = ("I", "II", "III", "IV", "V", "VI", "VII", "X")[i % 8]
        for j, c in enumerate(chars):
            x = 256 + (j - 0.5 * (len(chars) - 1)) * 100
            if c in "VX":
                d.line(
                    [(x - 37, 316), (x + (33 if c == "X" else 0), 361)],
                    fill=240,
                    width=12,
                )
                d.line(
                    [(x + 37, 316), (x - (33 if c == "X" else 0), 361)],
                    fill=240,
                    width=12,
                )
            else:
                d.rectangle((x - 8, 316, x + 8, 361), fill=255)
                for y in (316, 358):
                    d.line((x - 32, y, x + 32, y), fill=255, width=6)
        for x in range(108, 412, 74):
            d.polygon([(x - 27, 86), (x, 75), (x + 27, 86), (x, 97)], fill=230)
    else:
        d.rounded_rectangle((54, 54, 458, 458), radius=35, outline=242, width=7)
        d.ellipse((75, 75, 437, 437), fill=60, outline=230, width=9)
        d.ellipse((92, 92, 420, 420), outline=230, width=3)
        for a in np.linspace(-math.pi, 0, 21):

            def ray(r, angle=a):
                return (256 + r * math.cos(angle), 244 + r * math.sin(angle))

            d.line((ray(65), ray(107 if int(a * 31) % 2 else 135)), fill=255, width=6)
        d.ellipse((210, 198, 302, 290), fill=235)
        if moon:
            d.ellipse((234, 186, 310, 261), fill=60)
        for s in (-1, 1):
            # Two fanned page blocks joined at the spine.
            for dy in (30, 15, 0):
                d.polygon(
                    [
                        (256, 278 + dy),
                        (256 + s * 59, 255 + dy),
                        (256 + s * 129, 259 + dy),
                        (256 + s * 129, 305 + dy),
                        (256 + s * 66, 305 + dy),
                        (256, 330 + dy),
                    ],
                    fill=234,
                    outline=65,
                    width=5,
                )
            for x in (80, 432):
                y = 256 + s * 174
                d.ellipse((x - 10, y - 10, x + 10, y + 10), fill=255)
        d.ellipse((244, 361, 268, 385), fill=245)
    return np.asarray(im.resize((128, 128), Image.Resampling.LANCZOS)) / 255.0


def atlas(kind):
    rng = np.random.default_rng(10881)
    v, u = np.indices((128, 128), dtype=float) / 127.0

    def noise(x, y):
        im = Image.fromarray(rng.random((y, x), dtype=np.float32) - 0.5)
        return np.asarray(im.resize((128, 128), Image.Resampling.BICUBIC))

    def half(field):
        return field.reshape(64, 2, 64, 2).mean((1, 3))

    color = np.zeros((512, 512, 3), np.uint8)
    orm = np.full((256, 256, 3), (255, 145, 0), np.uint8)
    normal = np.full_like(orm, (128, 128, 255))
    for index, (pigment, rough, metal, style) in enumerate(palette(kind).values()):
        row, col = divmod(index, 4)
        broad, spot, grit = noise(7, 6), noise(26, 35), noise(128, 128)
        shade = 1 + 0.14 * broad + 0.11 * spot + 0.095 * grit
        height = 0.08 * spot + 0.06 * grit
        fleck = np.clip((broad + 0.6 * spot + 0.38 * grit - 0.38) * 4, 0, 1)
        if style in {"back", "wood", "paper"}:
            grain = noise(99, 5) + 0.46 * np.cos(130 * u + 7 * broad + noise(24, 7) * 3)
            if style == "back":
                grain = noise(90, 6) + 0.52 * np.cos(125 * u)
                shade *= 0.87 - 0.38 * np.abs(np.sin(38 * u)) ** 24
            if style == "paper":
                grain = noise(2, 118)
            shade += grain * 0.22
            height += grain * 0.16
        elif style == "opal":
            shade += 0.18 * np.cos(12 * u + 4 * v + broad) + 0.12 * v
            height *= 0.23
        elif style == "binding":
            roll = np.clip(np.sin(math.pi * (u - 0.08) / 0.84), 0, 1)
            shade *= 0.64 + 0.47 * roll**0.55
            height += 0.35 * roll
        rgb = shade[..., None] * pigment
        if style in {"oxide", "wood"}:
            rgb += fleck[..., None] * ((141, 83, 49) - rgb) * 0.76
            height -= 0.25 * fleck
        if style in {"binding", "intarsia"}:
            relief = stamp(style, index, kind == "archivio")
            gold = np.clip((relief - 0.38) * 2, 0, 1) * (1 - 0.83 * fleck)
            rgb *= 1 - 0.3 * ((relief > 0.1) & (relief < 0.39))[..., None]
            rgb += gold[..., None] * ((250, 206, 125) - rgb)
            metal = half(gold) * 135
            height += 0.45 * gold
        small = np.s_[64 * row : 64 * (row + 1), 64 * col : 64 * (col + 1)]
        color[128 * row : 128 * (row + 1), 128 * col : 128 * (col + 1)] = np.clip(
            rgb + 0.5, 0, 255
        )
        dy, dx = np.gradient(half(height))
        n = np.stack((-dx, -dy, np.ones_like(dx)), axis=-1)
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        normal[small] = (n + 1) * 127.5 + 0.5
        orm[small][..., 1] = np.clip(
            rough + half(40 * spot + 55 * fleck - height * 65), 0, 255
        )
        orm[small][..., 2] = metal
    result = {}
    for name, pixels in (("color", color), ("orm", orm), ("normal", normal)):
        stream = io.BytesIO()
        Image.fromarray(pixels).save(stream, format="PNG")
        result[name + ".png"] = stream.getvalue()
    return result
