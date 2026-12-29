"""Hand-authored surface recipes for Aurelia's three houses. UVs run top to bottom."""

import io

import numpy as np
from PIL import Image, ImageDraw

# Coordinates include eight pixels of bleed on each edge. All regions are
# aligned to the half-resolution normal and metallic/roughness maps.
ATLAS = {
    "lime": (0, 0, 640, 640),
    "stone": (0, 640, 640, 800),
    "coppi": (0, 800, 640, 1024),
    "slats": (640, 0, 768, 384),
    "sky": (768, 0, 896, 384),
    "dark": (896, 0, 1024, 384),
    "door": (640, 384, 896, 768),
    "oak": (896, 384, 1024, 576),
    "iron": (896, 576, 1024, 704),
    "brass": (896, 704, 1024, 768),
    "ashlar": (640, 768, 1024, 928),
    "vinous": (640, 928, 1024, 1024),
}
COLORS = {
    "sienna": (526, (205, 127, 91), (55, 87, 76)),
    "ochre": (664, (230, 173, 95), (69, 94, 105)),
    "vino": (971, (167, 83, 73), (80, 95, 66)),
}


def uv(material, u, v):
    if material in ("fregio", "maiolica", "cantina"):
        x, y, x1, y1 = {
            "fregio": (640, 928, 896, 992),
            "maiolica": (896, 928, 960, 992),
            "cantina": (640, 992, 1024, 1024),
        }[material]
    else:
        x, y, x1, y1 = ATLAS[material]
    return (x + 8 + u * (x1 - x - 16)) / 1024, (y + 8 + v * (y1 - y - 16)) / 1024


def sign():
    # Original block capitals, no dependency on a workstation font.
    img = Image.new("L", (384, 96))
    pen = ImageDraw.Draw(img)
    pen.rectangle((14, 13, 369, 82), outline=255, width=2)
    pen.line([(59, 25), (80, 70), (101, 25)], fill=255, width=8)
    pen.line([(146, 25), (146, 70)], fill=255, width=9)
    pen.line([(201, 72), (201, 26), (236, 69), (236, 23)], fill=255, width=8)
    pen.ellipse((278, 22, 326, 73), outline=255, width=8)
    for x in (34, 348):
        pen.polygon([(x - 7, 48), (x, 38), (x + 7, 48), (x, 58)], fill=255)
    return np.asarray(img) / 255


def texture(style, *, corte=False):
    seed, plaster, paint = COLORS[style]
    rng = np.random.default_rng(seed)
    color = np.zeros((1024, 1024, 3), np.float32)
    relief = np.zeros((1024, 1024), np.float32)
    mr = np.zeros_like(color)
    mr[:, :, 0] = 255

    def noise(w, h):
        field = rng.standard_normal((h, w), dtype=np.float32)
        return np.asarray(
            Image.fromarray(field).resize((width, height), Image.Resampling.BICUBIC)
        )

    def put(rgb, shade, bump, rough=206, metal=0):
        color[region] = np.multiply(rgb, np.asarray(shade)[..., None])
        relief[region] = bump
        mr[region][:, :, 1] = rough
        mr[region][:, :, 2] = metal

    for key, (x0, y0, x1, y1) in ATLAS.items():
        width, height = x1 - x0, y1 - y0
        region = np.s_[y0:y1, x0:x1]
        y, x = np.indices((height, width), dtype=np.float32) + 0.5
        u, v = (x - 8) / (width - 16), (y - 8) / (height - 16)
        grain = noise(width, height)
        flecks = noise(width // 3, height // 3)
        age = noise(16, 12)
        streaks = noise(width // 2, 5)
        weather = 0.96 + 0.041 * age + 0.031 * flecks + 0.027 * grain
        if key == "lime":
            # Water follows the cornice and darkens the rising damp band.
            # Successive losses of colour coat, base coat and lime mortar
            # expose a running bond, with different bricks in every course.
            damp = np.exp(-np.maximum(0, 1 - v) * 10)
            water = damp + 0.65 * np.exp(-np.maximum(0, v) * 25)
            stress = (
                0.43 * noise(8, 7)
                + 0.21 * age
                + 0.14 * noise(50, 45)
                + 0.10 * flecks
                + 0.07 * grain
            )
            stress += water * 0.74
            for px, py, r in (
                (0.21, 0.56, 0.14),
                (0.72, 0.81, 0.11),
                (0.89, 0.27, 0.078),
            ):
                px, py = np.array([px, py]) + rng.uniform(-0.08, 0.08, 2)
                stress += 2.6 * np.maximum(0, 1 - np.hypot(u - px, v - py) / r)
            worn = stress > 1.08
            bare = stress > 1.42
            row = (y + 0.29 * flecks) / 5.5
            col = (x + 0.28 * flecks) / 15 + 0.5 * (row.astype(int) % 2)
            joints = (row % 1 < 0.22) | (col % 1 < 0.081)
            brick = rng.uniform(0.68, 1.18, (120, 45))[row.astype(int), col.astype(int)]
            base = np.where(worn[..., None], (184, 155, 122), plaster)
            exposed = np.where(
                joints[..., None], (180, 153, 129), brick[..., None] * (156, 87, 55)
            )
            rgb = np.where(bare[..., None], exposed, base)
            shade = weather + 0.025 * streaks - water * (0.20 - 0.06 * streaks)
            grooves = 0
            if corte:
                # The ground storey is ruled while the render is still wet.
                # A continuous projection lets the grooves meet at the corners.
                stories = {"sienna": 5, "ochre": 4, "vino": 3}[style]
                height_m = (1 - v) * (stories * 3.05)
                basecoat = {
                    "sienna": (190, 143, 107),
                    "ochre": (207, 159, 97),
                    "vino": (159, 103, 78),
                }[style]
                ground = (height_m < 3.05) & ~bare
                rgb = np.where(ground[..., None], basecoat, rgb)
                course = (height_m / 0.435 + 0.007 * flecks) % 1
                grooves = np.clip((0.082 - abs(course - 0.5)) * 27, 0, 1) * ground
                stain = np.exp(-abs(height_m - 2.98) * 5.3) * ground
                shade -= grooves * 0.31 + stain * (0.28 + 0.042 * streaks)
                shade += 0.075 * ground * (course > 0.58) * (course < 0.65)
                shade -= 0.19 * np.exp(-np.abs(height_m - (stories - 1) * 3.05) * 6)
            put(
                rgb,
                shade,
                0.13 * grain
                + 0.18 * flecks
                - 0.52 * worn
                - 0.72 * bare
                - 0.38 * (bare & joints)
                - 0.52 * grooves,
                213 + 12 * age,
            )
        elif key == "coppi":
            course = v * 13
            channel = u * 52 + 0.07 * (course % 1)
            roll = np.cos(np.pi * 2 * channel)
            tile = rng.uniform(0.74, 1.18, (16, 56))[
                np.floor(course).astype(int) + 1,
                np.floor(channel + 0.5).astype(int) + 1,
            ]
            shade = weather * tile * (0.90 + 0.17 * roll - 0.29 * (course % 1 < 0.12))
            put((181, 91, 55), shade, 0.68 * roll + 0.68 * (course % 1) + 0.09 * grain)
        elif key in ("stone", "ashlar"):
            joints = 0
            if key == "ashlar":
                row = 3 * v
                joints = ((row % 1) < 0.038) | (
                    (u * 4 + 0.5 * (row.astype(int) % 2)) % 1 < 0.016
                )
            put(
                (225, 206, 173) if key == "stone" else (196, 171, 140),
                weather - 0.22 * joints,
                0.2 * flecks + 0.12 * grain - 0.53 * joints,
            )
        elif key in ("dark", "sky"):
            # Reflection gradient, shadows at the head and leaded divisions.
            edge = np.minimum(u, 1 - u)
            bar = np.minimum(np.abs(v - 0.34), np.abs(v - 0.67))
            frame = (edge < 0.055) | (v < 0.04) | (v > 0.96) | (bar < 0.013)
            glass = (57, 83, 95) if key == "sky" else (35, 46, 49)
            pane = np.where(frame[..., None], (156, 132, 103), glass)
            shade = (
                0.97
                + 0.045 * age
                - 0.42 * (v - 0.28)
                - 0.26 * (edge < 0.15)
                - 0.22 * (v < 0.15)
            )
            put(pane, shade, 0.3 * frame, np.where(frame, 169, 63))
        elif key == "slats":
            panel = (
                (np.abs(v - 0.5) > 0.033)
                & (np.abs(v - 0.5) < 0.44)
                & (np.abs(u - 0.5) < 0.4)
            )
            slat = (v * 23) % 1
            patina = np.where(
                (streaks + 0.27 * grain > 2.05)[..., None], (143, 125, 94), paint
            )
            put(
                patina,
                weather + 0.06 * streaks + panel * (0.58 * slat - 0.39),
                0.12 * streaks + panel * (0.88 * slat - 0.73),
                172 + 15 * flecks,
            )
        elif key in ("oak", "door"):
            panel = 0
            if key == "door":
                inset = np.minimum(
                    0.188 - np.abs(u % 0.5 - 0.25), 0.121 - np.abs(v % (1 / 3) - 1 / 6)
                )
                panel = np.clip(inset * 90, 0, 1) - 1.5 * np.clip(
                    (inset - 0.024) * 90, 0, 1
                )
                panel -= 0.92 * (np.abs(u - 0.5) < 0.009)
            put(
                (119, 69, 41),
                weather + 0.085 * streaks + 0.34 * panel,
                0.18 * streaks + 0.57 * panel,
                170 + 15 * age,
            )
        elif key == "vinous":
            foil = sign()
            put(
                np.where(foil[..., None] > 0, (255, 213, 122), (103, 38, 34)),
                weather,
                foil * 0.3,
                161,
                foil * 123,
            )
            if corte:
                # The original sign and all five hand-painted ceramics share
                # its atlas cell. The open Casa houses keep their original UVs.
                for field in (color[region], relief[region], mr[region]):
                    field[64:] = field[1::3].copy()
                fy, fx = np.indices((64, 384), dtype=np.float32) + 0.5
                a = np.where(fx >= 256, (fx - 264) / 48, 4 * (fx - 8) / 240) % 1 - 0.5
                b = (fy - 8) / 48 - 0.5
                r = np.hypot(a, b)
                theta = np.arctan2(b, a)
                petals = {"sienna": 4, "ochre": 3, "vino": 6}[style]
                leaf = r < 0.233 + 0.124 * np.cos(petals * theta)
                diamond = np.abs(a) + np.abs(b)
                ivory = (diamond < 0.462) | (diamond > 0.829) | (np.abs(b) > 0.421)
                base = np.where(ivory[..., None], (244, 216, 159), paint)
                glaze = np.where(leaf[..., None], paint, base)
                ochre = (r < 0.093) | (np.abs(diamond - 0.613) < 0.063) | (np.abs(b) > 0.465)
                glaze = np.where(ochre[..., None], (221, 143, 49), glaze)
                seam = np.abs(a) > 0.476
                color[region][:64] = glaze * (weather[:64] - seam * 0.27)[..., None]
                relief[region][:64] = 0.09 * leaf - 0.52 * seam + 0.05 * flecks[:64]
                mr[region][:64, :, 1] = 114 + 12 * age[:64] + 68 * seam
                mr[region][:64, :, 2] = 0
        else:
            put(
                (49, 53, 51) if key == "iron" else (221, 163, 70),
                weather,
                0.08 * flecks,
                115 + 18 * age,
                191,
            )

    def half(field):
        return field.reshape(512, 2, 512, 2, -1).mean(axis=(1, 3))

    dy, dx = np.gradient(half(relief)[:, :, 0])
    slope = np.stack((-dx, -dy, np.ones_like(dy)), axis=2)
    normal = 127.5 + 127.5 * slope / np.linalg.norm(slope, axis=2, keepdims=True)

    def encode(pixels, fmt, **kwargs):
        buf = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(pixels + 0.5, 0, 255))).save(
            buf, fmt, **kwargs
        )
        return buf.getvalue()

    return {
        "color.jpg": encode(color, "JPEG", quality=92, subsampling=0),
        "surface.png": encode(half(mr), "PNG"),
        "normal.png": encode(normal, "PNG"),
    }
