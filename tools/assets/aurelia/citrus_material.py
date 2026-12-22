"""Procedural 1K material atlas for Aurelia's static citrus props."""

import io

import numpy as np
from PIL import Image

TILE = 256
SIZE = 4 * TILE


def uv_slot(slot, u, v):
    # Tile borders and the inner guard band absorb the first few filtered mips.
    return (
        (slot % 4 * TILE + 13 + 230 * u) / SIZE,
        (slot // 4 * TILE + 13 + 230 * v) / SIZE,
    )


def noise(rng, across, down=None):
    if down is None:
        down = across
    field = rng.integers(0, 256, (down, across), dtype=np.uint8)
    return (
        np.asarray(
            Image.fromarray(field).resize((TILE, TILE), Image.Resampling.BICUBIC)
        )
        / 255.0
        - 0.5
    )


def make_atlas():
    rng = np.random.default_rng(1528)
    y, x = np.indices((TILE, TILE)) / TILE
    base = np.zeros((SIZE, SIZE, 3), dtype=np.uint8)
    normal = base.copy()
    packed = base.copy()
    wood = [(151, 105, 62), (162, 123, 80), (132, 85, 47), (182, 136, 88)]
    fruit = [
        (222, 120, 25),
        (238, 141, 27),
        (208, 93, 21),
        (224, 185, 35),
        (231, 198, 50),
        (205, 167, 28),
    ]
    for slot in range(16):
        fine = noise(rng, 226)
        broad = noise(rng, 17)
        if slot < 4:
            warp = noise(rng, 8, 24)
            knot = rng.uniform(0.25, 0.75, 2)
            dist = np.hypot((x - knot[0]) * 0.21, y - knot[1])
            grain = np.sin(
                (y + 0.023 * warp + 0.047 * np.exp(-dist * 24))
                * (52 + slot * 17)
                * np.pi
            )
            streaks = noise(rng, 10, 170) * 0.35 + grain * 0.04
            cut = -0.29 * np.exp(-dist * 43)
            shade = streaks + 0.11 * broad + 0.035 * fine + cut
            relief = streaks * 0.24 + cut * 0.13
            color = wood[slot]
            rough = 0.75
        elif slot < 6:
            # Fine reed fibres run along U. Real twisted weave rings provide the silhouette.
            fibres = 0.18 * noise(rng, 20, 200) + 0.1 * np.sin(y * 84 * np.pi + broad)
            mottling = noise(rng, 12, 12)
            shade = fibres + 0.15 * mottling
            relief = fibres * 0.26
            color = [(166, 119, 68), (131, 89, 46)][slot - 4]
            rough = 0.78
        elif slot < 12:
            # Oil-gland pits within and between colour variations in the peel.
            mottling = noise(rng, 18)
            freckles = (fine < -0.34).astype(float)
            shade = 0.16 * mottling + 0.045 * broad + 0.034 * fine - freckles * 0.13
            relief = 0.038 * fine - freckles * 0.037
            color = fruit[slot - 6]
            rough = 0.49 + 0.12 * (slot >= 9)
        elif slot < 14:
            # U follows the midrib. V crosses the leaf.
            rib = np.exp(-np.abs(y - 0.5) * 125)
            vein = np.exp(
                -np.abs(np.sin((x + 0.55 * np.abs(y - 0.5)) * 14 * np.pi)) * 8
            )
            shade = 0.06 * rib + 0.14 * vein + 0.22 * broad + 0.03 * fine
            relief = rib * 0.07 + vein * 0.02
            color = [(53, 87, 30), (84, 105, 35)][slot - 12]
            rough = 0.58
        elif slot == 14:
            shade = 0.48 * broad + 0.13 * fine
            relief = 0.05 * fine
            color = (69, 58, 45)
            rough = 0.88
        else:
            weave = np.sin(y * 124 * np.pi) * np.cos(x * 104 * np.pi)
            shade = 0.10 * weave + 0.16 * broad + 0.09 * fine
            relief = weave * 0.035
            color = (139, 68, 51)
            rough = 0.89
        # The normal map uses a +Y tangent-space green channel for glTF.
        dy, dx = np.gradient(relief)
        magnitude = np.sqrt(1 + dx * dx * 22 + dy * dy * 22)
        gltf_normal = (
            np.stack((-dx * 4.69, dy * 4.69, np.ones_like(dx)), axis=2)
            / magnitude[..., None]
        )
        row, col = (slot // 4) * TILE, (slot % 4) * TILE
        slab = np.s_[row : row + TILE, col : col + TILE]
        base[slab] = np.clip(np.asarray(color) * (1 + shade[..., None]), 0, 255)
        normal[slab] = (gltf_normal * 0.5 + 0.5) * 255 + 0.5
        packed[slab][..., 0] = 255
        packed[slab][..., 1] = np.clip(
            (rough + 0.09 * broad + 0.08 * fine) * 255, 0, 255
        )
        packed[slab][..., 2] = 0
    images = []
    for pixels, codec in ((base, "JPEG"), (normal, "PNG"), (packed, "PNG")):
        stream = io.BytesIO()
        options = (
            {"quality": 91, "subsampling": 0}
            if codec == "JPEG"
            else {"compress_level": 6}
        )
        Image.fromarray(pixels).save(stream, format=codec, **options)
        images.append((stream.getvalue(), "image/" + codec.lower()))
    return images
