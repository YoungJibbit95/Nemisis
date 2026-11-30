"""Author the dock's two weathered tile sets and diegetic signs for its offline GLB cook."""
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont


TILE = 512
SIGN_SIZE = (1024, 128)
SIGNS = (
    ("HELION", "ORBITAL FREIGHT TERMINAL", "H / 07", (233, 171, 79)),
    ("CUSTOMS", "NEMISIS COMPANY   /   MANIFEST CONTROL", "C / 01", (228, 158, 76)),
    ("TRANSIT", "CIVIL DOCKS   /   MAINTENANCE ACCESS", "T / 02", (116, 219, 224)),
    ("KAIRON", "BONDED CARGO   /   RESTRICTED", "K / 09", (234, 168, 75)),
)


def surface_maps(deck):
    """Color, height-derived tangent normal and glTF roughness/metallic for a 4 m repeat."""
    color = Image.new("RGB", (TILE, TILE))
    relief = Image.new("L", color.size, 128)
    metal = Image.new("L", color.size, 55)
    rough = Image.new("L", color.size, 170)
    paint, depth = ImageDraw.Draw(color), ImageDraw.Draw(relief)
    gloss, alloy = ImageDraw.Draw(rough), ImageDraw.Draw(metal)
    rng = random.Random(2220 if deck else 2152)
    height = 128 if deck else 256
    for y in range(0, TILE, height):
        for x in range(-128 if (y // height) % 2 else 0, TILE, 256):
            v = rng.randrange(-6, 7)
            base = (100, 112, 117) if deck else (161, 169, 162)
            face = tuple(c + v for c in base)
            paint.rectangle((x, y, x + 255, y + height - 1), fill=(46, 55, 59))
            p = (x + 3, y + 3, x + 252, y + height - 4)
            paint.rounded_rectangle(p, radius=5, fill=face, outline=tuple(c - 18 for c in face), width=2)
            depth.rounded_rectangle(p, radius=5, fill=160, outline=113, width=2)
            gloss.rectangle(p, fill=rng.randrange(146, 185))
            for dx in (10, 244):
                for dy in (10, height - 11):
                    screw = (x + dx - 2, y + dy - 2, x + dx + 2, y + dy + 2)
                    paint.ellipse(screw, fill=(73, 80, 79))
                    depth.ellipse(screw, fill=101)
                    alloy.ellipse(screw, fill=184)
            if deck:
                for dx in range(35, 215, 16):
                    for dy in (23, 100):
                        paint.line((x + dx, y + dy, x + dx + 8, y + dy - 4), fill=(119, 130, 131), width=2)
                        depth.line((x + dx, y + dy, x + dx + 8, y + dy - 4), fill=178, width=2)
            else:
                for dy in range(158, 216, 9):
                    slot = (x + 160, y + dy, x + 228, y + dy + 3)
                    paint.rounded_rectangle(slot, radius=2, fill=(75, 87, 88))
                    depth.rectangle(slot, fill=70)
                paint.rectangle((x + 18, y + 32, x + 22, y + 96), fill=(110, 121, 119))
    for _ in range(560):
        x, y = rng.randrange(TILE), rng.randrange(TILE)
        length = rng.randrange(2, 12)
        end = (x + length, y + rng.randrange(-3, 1))
        paint.line(((x, y), end), fill=(105, 113, 110) if deck else (136, 140, 131))
        gloss.line(((x, y), end), fill=96)
        alloy.line(((x, y), end), fill=141)
    # Wrap finite differences at tile edges so adjoining modules share normals.
    smooth = relief.filter(ImageFilter.GaussianBlur(0.8))
    nx = ImageChops.subtract(ImageChops.offset(smooth, 1, 0), ImageChops.offset(smooth, -1, 0), 0.8, 128)
    ny = ImageChops.subtract(ImageChops.offset(smooth, 0, -1), ImageChops.offset(smooth, 0, 1), 0.8, 128)
    normal = Image.merge("RGB", (nx, ny, Image.new("L", color.size, 249)))
    mr = Image.merge("RGB", (Image.new("L", color.size, 255), rough, metal))
    return color, normal, mr


def sign_atlas(root: Path):
    width, height = SIGN_SIZE
    atlas = Image.new("RGB", (width, height * len(SIGNS)))
    draw = ImageDraw.Draw(atlas)
    fonts = root / "assets/ui/fonts"
    title = ImageFont.truetype(str(fonts / "SpaceGrotesk-Bold.otf"), 77)
    small = ImageFont.truetype(str(fonts / "SpaceGrotesk-Bold.otf"), 21)
    number = ImageFont.truetype(str(fonts / "SpaceGrotesk-Bold.otf"), 43)
    for row, (name, detail, code, accent) in enumerate(SIGNS):
        y = row * height
        draw.rectangle((0, y, width - 1, y + height - 1), fill=(21, 35, 41))
        draw.rectangle((7, y + 7, 16, y + height - 8), fill=accent)
        draw.text((38, y - 2), name, font=title, fill=(236, 234, 211))
        draw.text((43, y + 88), detail, font=small, fill=accent)
        draw.line((654, y + 16, 654, y + 111), fill=(104, 114, 110), width=2)
        draw.text((683, y + 37), code, font=number, fill=(211, 219, 206))
        for start in (896, 928, 960):
            draw.polygon(((start, y + 28), (start + 17, y + 28), (start + 43, y + 64),
                          (start + 17, y + 100), (start, y + 100), (start + 25, y + 64)), fill=accent)
    return atlas
