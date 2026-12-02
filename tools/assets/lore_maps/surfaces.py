"""Bake seamless, metre-scaled PBR materials and map-specific wayfinding plates."""

import io
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path

SIZE = 1024
ROOT = Path(__file__).resolve().parents[3]
NATURAL_SOURCE = ROOT / "assets/source/textures/lore_surfaces"
TERRAIN_ROUGHNESS = {"nysa": 0.79, "khepra": 0.87, "boreas": 0.49, "kairon": 0.88}
(
    HULL,
    GROUND,
    FRAME,
    STRIP,
    SIGNAL,
    GLASS,
    STONE,
    LEAF,
    FROND,
    ALLOY,
    PANEL,
    WHITE,
    SIGN,
    COPPER,
    DECK,
    SKY,
    BARK,
    WARM_LENS,
    COOL_LENS,
    EQUIPMENT_PLATE,
    WET_MUD,
    GRAVEL,
    PUDDLE,
    RAIN_CONCRETE,
    RAIN_SPRAY,
    CANOPY,
    FOREST_STAND,
    END_GRAIN,
) = range(28)


def octave(rng, frequency):
    field = rng.uniform(-1, 1, (frequency, frequency)).astype("float32")
    field = np.pad(field, ((1, 1), (1, 1)), mode="wrap")
    pixel = SIZE // frequency
    image = Image.fromarray(field).resize(
        (SIZE + 2 * pixel, SIZE + 2 * pixel), Image.Resampling.BICUBIC
    )
    return np.asarray(image)[pixel : pixel + SIZE, pixel : pixel + SIZE]


def source_color(source, repeat):
    with Image.open(NATURAL_SOURCE / f"{source}.jpg") as image:
        image = image.convert("RGB").resize((SIZE, SIZE), Image.Resampling.LANCZOS)
        rgb = np.asarray(image, dtype=np.float32) / 255
    # Work in linear light when blending the interior across each source cut.
    rgb = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    if not repeat:
        return rgb
    window = np.sin(np.pi * np.arange(SIZE, dtype=np.float32) / SIZE) ** 2
    blend = window[None, :, None]
    rgb = rgb * blend + np.roll(rgb, SIZE // 2, axis=1) * (1 - blend)
    blend = window[:, None, None]
    return rgb * blend + np.roll(rgb, SIZE // 2, axis=0) * (1 - blend)


def natural_material(source, roughness, normal_strength, repeat=True):
    linear_color = source_color(source, repeat)
    luminance = linear_color @ np.float32([0.2126, 0.7152, 0.0722])
    low, high = np.percentile(luminance, (5, 95))
    height = np.clip((luminance - low) / max(high - low, 0.05), 0, 1)
    # Weathering drives smaller roughness changes than it does pigment.
    rough = np.clip(roughness + (height - 0.5) * 0.24, 0.22, 0.97)
    dx = (np.roll(height, 1, 1) - np.roll(height, -1, 1)) * normal_strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * normal_strength
    normal = np.stack((dx, dy, np.ones_like(dx)), axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    srgb = np.where(
        linear_color <= 0.0031308,
        12.92 * linear_color,
        1.055 * linear_color ** (1 / 2.4) - 0.055,
    )
    packed = np.stack((np.ones_like(rough), rough, np.zeros_like(rough)), axis=2)
    return [
        Image.fromarray(np.uint8(np.clip(array, 0, 1) * 255 + 0.5))
        for array in (srgb, normal * 0.5 + 0.5, packed)
    ]


def surface(slug, base, metal, terrain):
    if terrain and slug in TERRAIN_ROUGHNESS:
        return natural_material(slug, TERRAIN_ROUGHNESS[slug], 1.25)
    rng = np.random.default_rng(sum(slug.encode()) + int(terrain))
    y, x = np.mgrid[:SIZE, :SIZE]
    noise = sum(
        octave(rng, f) * a for f, a in ((4, 0.48), (16, 0.28), (64, 0.16), (256, 0.08))
    )
    grit = rng.normal(0, 0.025, (SIZE, SIZE))
    if terrain:
        step = np.minimum(x % 256, y % 128)
        relief = noise * 0.25 - 0.5 * (step < 3) + 0.15 * ((x + y) % 32 < 3)
    else:
        px, py = (x + 256 * ((y // 256) % 2)) % 512, y % 256
        edge = np.minimum.reduce([px, 511 - px, py, 255 - py])
        bevel = np.clip(edge / 5, 0, 1)
        bolt = (np.minimum(px, 511 - px) - 15) ** 2 + (
            np.minimum(py, 255 - py) - 14
        ) ** 2
        relief = (
            0.45 * bevel
            + noise * 0.2
            - 0.23 * (bolt < 18)
            - 0.2 * ((px > 378) & (px < 472) & (py > 174) & (py < 222) & (py % 9 < 3))
        )
    relief = relief + grit
    scale = (0.84 + 0.38 * relief)[..., None]
    color = np.clip(np.asarray(base)[None, None, :] * scale * 255, 0, 255).astype(
        "uint8"
    )
    dx = (np.roll(relief, 1, axis=1) - np.roll(relief, -1, axis=1)) * 0.85
    dy = (np.roll(relief, -1, axis=0) - np.roll(relief, 1, axis=0)) * 0.85
    n = np.stack([dx, dy, np.ones_like(dx)], axis=2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    normal = ((n * 0.5 + 0.5) * 255).astype("uint8")
    mr = np.stack(
        [
            np.ones_like(noise),
            np.clip(0.65 - metal * 0.33 + noise * 0.21, 0.12, 0.95),
            np.full_like(noise, metal),
        ],
        axis=2,
    )
    return [Image.fromarray(a) for a in (color, normal, (mr * 255).astype("uint8"))]


def rainwater():
    # A periodic height field of shallow rain rings perturbs the reflected sky.
    # Pigment is the silty bottom. The water is dielectric throughout.
    size = 512
    z,x = np.mgrid[:size,:size] / size
    rng = np.random.default_rng(22073)
    ripple = .003*np.sin(2*np.pi*(x*3+z*4))
    for _ in range(17):
        cx,cz = rng.random(2)
        dx,dz = (x-cx+.5)%1-.5,(z-cz+.5)%1-.5
        r = np.sqrt(dx*dx+dz*dz)
        peak = rng.uniform(.027,.102)
        ripple += .006*np.cos((r-peak)*335)*np.exp(-((r-peak)/.021)**2)
    dx = (np.roll(ripple,1,1)-np.roll(ripple,-1,1))*27
    dy = (np.roll(ripple,-1,0)-np.roll(ripple,1,0))*27
    n = np.stack((dx,dy,np.ones_like(dx)),axis=-1)
    n /= np.linalg.norm(n,axis=-1,keepdims=True)
    silt = np.sin(2*np.pi*(x+z))*np.cos(2*np.pi*(4*x-2*z))
    rgb = np.array([52,61,47]) + silt[...,None]*np.array([7,6,4])
    rough = .125+.021*silt
    orm = np.stack((np.ones_like(rough),rough,np.zeros_like(rough)),axis=-1)
    return [Image.fromarray(np.uint8(a)) for a in (rgb,(n*.5+.5)*255,orm*255)]


def organic_surface(wood):
    if wood:
        return natural_material("bark", 0.82, 1.6)
    return natural_material("foliage", 0.52, 0.55, repeat=False)


def nysa_ground_surfaces():
    """Two wet forest-floor variations from the same photographic soil source.

    Height and roughness remain independent of the albedo color space. The
    gravel field is quieter and brighter, while wet soil retains pigment and
    has a broad roughness range from recently damp to near-dry patches.
    """
    source = source_color("nysa", True)
    luminance = source @ np.float32([0.2126, 0.7152, 0.0722])
    low, high = np.percentile(luminance, (5, 95))
    height = np.clip((luminance - low) / max(high - low, 0.05), 0, 1)
    dx = (np.roll(height, 1, 1) - np.roll(height, -1, 1)) * 1.4
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 1.4
    normal = np.stack((dx, dy, np.ones_like(dx)), axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    normal = Image.fromarray(np.uint8(np.clip(normal * 0.5 + 0.5, 0, 1) * 255 + 0.5))

    def channels(linear, rough):
        srgb = np.where(linear <= 0.0031308, 12.92 * linear,
                        1.055 * np.maximum(linear, 0) ** (1 / 2.4) - 0.055)
        orm = np.stack((np.ones_like(rough), rough, np.zeros_like(rough)), axis=2)
        return [
            Image.fromarray(np.uint8(np.clip(srgb, 0, 1) * 255 + 0.5)),
            normal.copy(),
            Image.fromarray(np.uint8(np.clip(orm, 0, 1) * 255 + 0.5)),
        ]

    mud = source * np.float32([0.54, 0.63, 0.61])
    stone = (source * 0.38 + luminance[..., None] * 0.62) * 0.93
    return {
        WET_MUD: channels(mud, np.clip(0.37 + height * 0.32, 0.22, 0.82)),
        GRAVEL: channels(stone, np.clip(0.72 + height * 0.20, 0.65, 0.94)),
    }


def signage(labels, accent):
    im = Image.new("RGB", (1024, 512), (19, 30, 35))
    d = ImageDraw.Draw(im)
    font_file = ROOT / "assets/ui/fonts/SpaceGrotesk-Bold.otf"
    small = ImageFont.truetype(str(font_file), 22)
    big = ImageFont.truetype(str(font_file), 58)
    rgb = tuple(int(c * 255) for c in accent)
    for i, label in enumerate(labels):
        y = i * 128
        d.rectangle((0, y + 3, 12, y + 124), fill=rgb)
        d.text(
            (34, y + 8),
            f"SECTOR  /  {i + 1:02}      //      {labels[0]}      •      2220",
            font=small,
            fill=rgb,
        )
        d.text((30, y + 38), label, font=big, fill=(227, 232, 222))
        for k in range(14):
            d.rectangle((930 + 4 * k, y + 22, 931 + k * 4 + (k % 2), y + 104), fill=rgb)
    return im


def encode(im, jpeg=False):
    out = io.BytesIO()
    if jpeg:
        im.save(out, "JPEG", quality=88, subsampling=0, optimize=True)
    else:
        im.save(out, "PNG", compress_level=3)
    return out.getvalue()
