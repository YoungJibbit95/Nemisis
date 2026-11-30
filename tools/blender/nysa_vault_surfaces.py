"""Create the original local color, metal/roughness and normal atlas for the Nysa cryobank.

Run with host Python (Pillow and NumPy). Blender imports only the constants.
"""

from pathlib import Path

SIZE = 1024
# Pixel coordinates use a top-left origin; preserve a margin around each island.
PANELS = {
    "header": (520, 8, 1016, 108),
    "display": (520, 122, 1016, 336),
    "badge": (520, 348, 1016, 498),
    "tray1": (520, 510, 1016, 582),
    "tray2": (520, 594, 1016, 666),
    "tray3": (520, 678, 1016, 750),
    "service": (520, 762, 1016, 860),
    "side": (520, 872, 1016, 1016),
}
FINISHES = {
    # sRGB, approximate perceptual roughness, metallic
    "shell": ((197, 204, 194), 0.42, 0),
    "petrol": ((51, 87, 83), 0.40, 0),
    "charcoal": ((50, 59, 63), 0.46, 0),
    "rubber": ((37, 43, 47), 0.72, 0),
    "alloy": ((180, 190, 189), 0.30, 1),
    "amber": ((230, 152, 57), 0.36, 0),
    "glass": ((46, 105, 118), 0.18, 0),
    "ice": ((130, 201, 196), 0.29, 0),
}


def swatch(name):
    index = list(FINISHES).index(name)
    return (index % 2 * 256 + 5, index // 2 * 256 + 5,
            index % 2 * 256 + 251, index // 2 * 256 + 251)


def make(directory):
    import math
    import numpy as np
    from PIL import Image, ImageDraw, ImageFont

    directory.mkdir(parents=True, exist_ok=True)
    color = np.empty((SIZE, SIZE, 3), dtype=np.uint8)
    color[:] = (50, 59, 63)
    orm = np.empty_like(color)
    orm[:] = (255, 108, 0)
    normal = np.empty_like(color)
    normal[:] = (128, 128, 255)
    rng = np.random.default_rng(704)
    for name, (rgb, rough, metal) in FINISHES.items():
        left, top, right, bottom = swatch(name)
        rows = slice(top - 5, bottom + 5)
        cols = slice(left - 5, right + 5)
        # Satin paint and fine brushed aluminum are kept low-contrast at eye height.
        grain = rng.normal(0, 1.35, (256, 256))
        if name == "alloy":
            grain += rng.normal(0, 2.0, (256, 1))
        grain *= 0.35 if name == "glass" else 1
        color[rows, cols] = np.clip(np.array(rgb) + grain[:, :, None], 0, 255)
        orm[rows, cols, 0] = 255
        orm[rows, cols, 1] = np.clip(rough * 255 + grain * 2.6, 0, 255)
        orm[rows, cols, 2] = 255 * metal
        dy, dx = np.gradient(grain)
        normal[rows, cols, 0] = np.clip(128 - dx * 1.6, 0, 255)
        normal[rows, cols, 1] = np.clip(128 + dy * 1.6, 0, 255)

    atlas = Image.fromarray(color)
    parchment, blue, ink = (197, 204, 194), (128, 204, 197), (20, 38, 41)
    gold, dark = (236, 166, 74), (27, 48, 51)
    for name, (x0, y0, x1, y1) in PANELS.items():
        w, h = x1 - x0, y1 - y0
        bg = parchment if name in ("header", "badge", "side") else dark
        tile = Image.new("RGB", (w, h), bg)
        d = ImageDraw.Draw(tile)

        def text(x, y, string, size, color):
            d.text((x, y), string, fill=color, font=ImageFont.load_default(size=size), anchor="lt")

        if name == "header":
            # Three offset strata form the original Nysa field-station mark.
            for j in range(3):
                d.polygon([(12, 50 + j*12), (43, 18+j*12), (69, 18+j*12), (38, 50+j*12)], fill=ink)
            text(86, 14, "NYSA  /  COLD CHAIN", 32, ink)
            text(89, 64, "FIELD SYSTEMS     |     SERIES   07", 16, ink)
            d.line((430, 12, 430, 87), fill=ink, width=2)
            text(449, 24, "N", 34, ink)
        elif name == "display":
            d.rectangle((6, 6, w-7, h-7), outline=(73, 111, 108), width=2)
            text(24, 20, "THERMAL  /  VAULT A", 17, blue)
            text(21, 55, "-72.4", 64, (188, 230, 218))
            text(206, 64, "°C", 29, blue)
            d.rounded_rectangle((340, 18, 470, 46), radius=8, fill=(84, 130, 107))
            text(357, 25, "REGULATED", 15, (231, 241, 211))
            for j in range(4):
                d.line((24, 145 + j*13, 469, 145+j*13), fill=(44, 76, 76))
            line = [(x, 165 + 8*math.sin(x*.037) + 3*math.sin(x*.123)) for x in range(24, 470, 3)]
            d.line(line, fill=blue, width=3)
            text(341, 72, "03  CELLS", 19, gold)
            text(340, 105, "SEALED", 15, blue)
        elif name == "badge":
            text(7, 10, "C  /  07", 72, ink)
            text(13, 108, "SUBZERO SPECIMEN ARCHIVE", 18, ink)
            for j in range(5):
                d.polygon([(331+j*28, 17), (348+j*28, 17), (318+j*28, 97), (301+j*28, 97)], fill=gold)
        elif name.startswith("tray"):
            n = name[-1]
            text(12, 9, "0" + n, 49, parchment)
            d.line((82, 8, 82, 63), fill=blue, width=2)
            text(100, 8, "CRYOCELL  /  " + {"1":"AQUATIC","2":"SPORE","3":"CORE"}[n], 21, parchment)
            text(101, 44, "SEALED TRANSFER   •   NYS-0" + n, 13, blue)
            d.polygon([(445, 23), (472, 23), (458, 47)], fill=gold)
        elif name == "service":
            text(13, 13, "HX - 02", 30, gold)
            text(16, 61, "THERMAL RETURN", 15, parchment)
            for i, b in enumerate([1,3,2,1,2,4,1,3,1,2,1,3,2,2,1,4,2,1,2,1]):
                x = 258+i*10
                d.rectangle((x, 15, x+b, 67), fill=parchment)
        elif name == "side":
            text(14, 13, "C O L D   /   0 7", 38, ink)
            text(16, 77, "NYSA FIELD OPERATIONS", 19, ink)
            d.line((15, 116, 470, 116), fill=ink, width=2)
            d.rectangle((385, 12, 472, 96), fill=gold)
            for j in range(3):
                d.line((398+j*22, 67, 414+j*22, 40), fill=ink, width=5)
        # Extend background into the gutter so bilinear filtering remains stable.
        ImageDraw.Draw(atlas).rectangle((x0-3, y0-3, x1+3, y1+3), fill=bg)
        atlas.paste(tile, (x0, y0))
    atlas.save(directory / "nysa_vault_color.png")
    Image.fromarray(orm).save(directory / "nysa_vault_orm.png")
    Image.fromarray(normal).save(directory / "nysa_vault_normal.png")


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    make(parser.parse_args().directory)
