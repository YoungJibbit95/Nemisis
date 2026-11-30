"""Original passenger-baggage and water-survey equipment, authored in metres."""

from math import cos, pi, sin

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from dressing import pipe
from salvage_kit import drum, tubing
from surfaces import ALLOY, COPPER, EQUIPMENT_PLATE, FRAME, GLASS, HULL, PANEL, ROOT, SIGNAL, WHITE


def plate_textures(slug):
    """Two 2:1 plates share an atlas. Machining, recessed border and peened rivets drive the PBR channels."""
    transit = slug == "helion"
    width, height = 512, 512
    font_dir = ROOT / "assets/ui/fonts"

    def font(size, weight="Bold"):
        return ImageFont.truetype(str(font_dir / f"SpaceGrotesk-{weight}.otf"), size)

    with Image.open(ROOT / "assets/source/textures/lore_industrial/machined.jpg") as im:
        grain = np.asarray(im.convert("L").resize((width, height)), dtype=np.float32) / 255
    grain = grain - np.median(grain)
    bump = Image.new("L", (width, height), 154)
    relief = ImageDraw.Draw(bump)
    face = Image.new("RGB", (width, height), (53, 59, 55))
    ink = ImageDraw.Draw(face)
    accent = (214, 165, 65) if transit else (135, 185, 164)
    light = (218, 218, 198)
    for top in (0, 256):
        ink.rounded_rectangle((8, top + 8, 503, top + 247), 12, outline=(128, 130, 115), width=3)
        relief.rounded_rectangle((8, top + 8, 503, top + 247), 12, outline=72, width=3)
        for x in (18, 493):
            for y in (top + 18, top + 237):
                ink.ellipse((x - 4, y - 4, x + 4, y + 4), fill=(163, 165, 151))
                relief.ellipse((x - 5, y - 5, x + 5, y + 5), fill=202)
                relief.line((x - 3, y + 2, x + 3, y - 2), fill=54, width=2)
    ink.rectangle((28, 27, 42, 213), fill=accent)
    ink.text((58, 29), "HELION   /   TRANSIT" if transit else "NYSA-3   /   WATER SURVEY", font=font(22), fill=accent)
    ink.text((56, 67), "BAGGAGE" if transit else "FILTRATE", font=font(71), fill=light)
    ink.line((59, 161, 463, 161), fill=accent, width=3)
    ink.text((58, 178), "PIER 04     TRANSFER" if transit else "INTAKE 02    RETURN", font=font(27), fill=light)
    if transit:
        ink.text((34, 283), "HLS    04 / B", font=font(42), fill=light)
        ink.text((37, 343), "BAGGAGE CLAIM", font=font(24), fill=accent)
        for i in range(68):
            x = 39 + i * 6
            ink.rectangle((x, 398, x + (1 if i % 5 in (0, 2) else 3), 460), fill=light)
    else:
        ink.text((32, 282), "FLOW", font=font(36), fill=light)
        ink.text((34, 338), "L / MIN", font=font(24), fill=accent)
        cx, cy, radius = 310, 453, 134
        ink.arc((cx-radius, cy-radius, cx+radius, cy+radius), 195, 345, fill=light, width=4)
        for i in range(25):
            a = (195 + i * 150 / 24) * pi / 180
            length = 19 if i % 4 == 0 else 9
            ink.line((cx + (radius-length)*cos(a), cy + (radius-length)*sin(a),
                      cx + radius*cos(a), cy + radius*sin(a)), fill=light, width=3)
        ink.line((cx, cy, cx - 51, cy - 87), fill=accent, width=7)
        ink.ellipse((cx-8, cy-8, cx+8, cy+8), fill=light)

    height_map = np.asarray(bump, dtype=np.float32) / 255
    exposed = np.clip((height_map - 0.63) * 5, 0, 1)
    indent = np.clip((0.58 - height_map) * 3, 0, 1)
    detail = height_map + grain * 0.12
    dy, dx = np.gradient(detail)
    normal = np.stack((-dx * 1.8, dy * 1.8, np.ones_like(dx)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    orm = np.stack((1 - 0.29 * indent, np.clip(0.54 + grain * 0.19 - 0.2 * exposed, 0.2, 0.85),
                    0.31 + 0.64 * exposed), axis=-1)
    color = np.asarray(face, dtype=np.float32) / 255 * (1 + 0.38 * grain[:, :, None])
    return [Image.fromarray(np.uint8(np.clip(channel, 0, 1) * 255 + 0.5))
            for channel in (color, 0.5 + normal * 0.5, orm)]


def plate(mesh, x, y, z, width, row, face=-1):
    half = width / 2
    a, b = (row + 0.01) / 2, (row + 0.99) / 2
    mesh.quad(EQUIPMENT_PLATE, (x-face*half, y, z), (x+face*half, y, z),
              (x+face*half, y+half, z), (x-face*half, y+half, z),
              ((0.005, b), (0.995, b), (0.995, a), (0.005, a)))


def trolley(w, site, x, z, face, loaded):
    c, e = w.core, w.detail
    w.collider("baggage_" + site, FRAME, x, 0.61, z, 1.38, 1.22, 0.84, "cover")
    c.box(FRAME, x, 0.23, z, 1.36, 0.12, 0.82)
    c.box(HULL, x, 0.316, z, 1.26, 0.065, 0.75)
    for dx in (-0.53, 0.53):
        for dz in (-0.28, 0.28):
            drum(c, PANEL, (x+dx, 0.108, z+dz),
                 [(-0.045, 0.075), (-0.034, 0.108), (0.034, 0.108), (0.045, 0.075)], 12)
            drum(e, ALLOY, (x+dx, 0.108, z+dz), [(-0.049, 0.015), (-0.045, 0.064),
                 (0.045, 0.064), (0.049, 0.015)], 10)
    # A bent tubular handle rises above the luggage. Two braces tie into the rolling deck.
    hx = x+0.59
    rail = [(hx, 0.32, z-0.34), (hx, 1.13, z-0.34), (hx, 1.21, z-0.26),
            (hx, 1.21, z+0.26), (hx, 1.13, z+0.34), (hx, 0.32, z+0.34)]
    tubing(c, ALLOY, rail, 0.032, 10)
    pipe(c, PANEL, (hx, 1.21, z-0.19), (hx, 1.21, z+0.19), 0.045, 10)
    for i in range(3 if loaded else 2):
        xx = x - 0.445 + i * 0.35
        h = (0.55, 0.72, 0.49)[i]
        color = (SIGNAL, HULL, PANEL)[i]
        c.box(color, xx, 0.35+h/2, z, 0.31, h, 0.61)
        c.box(FRAME, xx, 0.35+h*0.53, z, 0.32, 0.035, 0.623)
        for dz in (-0.12, 0.12):
            e.box(ALLOY, xx, h+0.38, z+dz, 0.055, 0.061, 0.04)
        c.box(PANEL, xx, h+0.42, z, 0.05, 0.038, 0.29)
        for dz in (-0.20, -0.08, 0.08, 0.20):
            e.box(PANEL, xx-0.157, 0.35+h*0.47, z+dz, 0.018, h*0.69, 0.028)
    c.box(FRAME, x-0.04, 0.43, z+face*0.383, 0.91, 0.43, 0.043)
    plate(c, x-0.04, 0.24, z+face*0.406, 0.80, 0 if loaded else 1, face)


def intake(w, site, x, z, face):
    c, e = w.core, w.detail
    w.collider("intake_" + site, FRAME, x, 0.69, z, 1.40, 1.38, 0.80, "cover")
    c.box(FRAME, x, 0.085, z, 1.40, 0.17, 0.8)
    for i, xx in enumerate((x-0.38, x+0.02)):
        c.lathe(WHITE if i else HULL, xx, 0.16, z, [(0,0.12), (0.08,0.165),
                (0.64,0.165), (0.71,0.12), (0.76,0.075)], 20)
        for y in (0.29, 0.69):
            c.lathe(FRAME, xx, y, z, [(0,0.168), (0.035,0.172)], 16)
        c.lathe(ALLOY, xx, 0.90, z, [(0,0.069), (0.10,0.069)], 12)
    tubing(c, COPPER, [(x-0.38,0.99,z), (x-0.38,1.12,z), (x-0.31,1.19,z),
                       (x-0.05,1.19,z), (x+0.02,1.12,z), (x+0.02,0.99,z)], 0.045, 12)
    c.box(SIGNAL, x+0.42, 0.62, z, 0.40, 0.88, 0.51)
    # The flow gauge sits above the filters on two visible legs. Inlet and drain have distinct diameters.
    for xx in (x+0.28,x+0.54):
        c.box(ALLOY, xx, 1.08, z, 0.041, 0.27, 0.05)
    c.box(FRAME, x+0.39, 1.25, z, 0.56, 0.28, 0.14)
    plate(c, x+0.39, 1.12, z+face*0.071, 0.52, 1, face)
    plate(c, x+0.42, 0.62, z+face*0.256, 0.35, 0, face)
    for i in range(6):
        e.box(PANEL, x+0.42, 0.28+i*0.046, z+face*0.259, 0.28, 0.019, 0.014)
    for side in (-1, 1):
        tubing(e, PANEL, [(x+0.40,0.30,z-side*0.21), (x+0.32,0.22,z-side*0.30),
                   (x-0.32,0.22,z-side*0.30), (x-0.38,0.29,z-side*0.13)], 0.025, 8)


def place(w):
    if w.slug == "helion":
        trolley(w, "customs", -17.15, -9.85, -1, True)
        trolley(w, "transit", 20.60, 23.65, 1, False)
        trolley(w, "transfer", 15.70, -9.65, -1, True)
    elif w.slug == "nysa":
        intake(w, "lab", 3.55, -10.22, -1)
        intake(w, "wet_gate", -3.95, 10.35, 1)
        intake(w, "survey", -24.0, 17.5, -1)
