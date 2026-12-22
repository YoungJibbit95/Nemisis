"""Original trim-sheet recipes for the Aurelia park landmarks."""

import io

import numpy as np
from PIL import Image


# Four-by-four padded cells. Roughness and metalness occupy G and B.
SWATCHES = {
    "oak":       ((147, 109, 77), 206, 0, "wood"),
    "silvered":  ((139, 125, 107), 225, 0, "wood"),
    "endgrain":  ((103, 76, 57), 216, 0, "wood"),
    "stone":     ((175, 158, 127), 224, 0, "stone"),
    "damp":      ((124, 129, 102), 232, 0, "stone"),
    "verde":     ((54, 91, 83), 163, 65, "paint"),
    "verdigris": ((88, 125, 105), 179, 75, "paint"),
    "iron":      ((57, 57, 52), 154, 155, "metal"),
    "bronze":    ((162, 119, 62), 153, 170, "metal"),
    "glass":     ((241, 172, 81), 104, 0, "glass"),
    "bark":      ((91, 78, 60), 230, 0, "wood"),
    "leaf":      ((82, 121, 55), 174, 0, "leaf"),
    "leaf_gold": ((129, 150, 66), 195, 0, "leaf"),
    "leaf_dark": ((48, 86, 51), 194, 0, "leaf"),
    "violet":    ((144, 106, 170), 188, 0, "petal"),
    "lilac":     ((204, 159, 206), 200, 0, "petal"),
}
CELL = 128
ATLAS = 4 * CELL
PADDING = 12


def uv(material, u, v):
    index = list(SWATCHES).index(material)
    span = CELL - PADDING * 2
    return (
        (index % 4 * CELL + PADDING + u * span) / ATLAS,
        (index // 4 * CELL + PADDING + v * span) / ATLAS,
    )


def texture(seed):
    rng = np.random.default_rng(seed)
    color = np.empty((ATLAS, ATLAS, 3), dtype=np.uint8)
    material = np.empty_like(color)
    normal = np.empty_like(color)
    y, x = np.indices((CELL, CELL), dtype=np.float32) / CELL

    def field(w, h):
        samples = rng.standard_normal((h, w), dtype=np.float32)
        return np.asarray(
            Image.fromarray(samples).resize((CELL, CELL), Image.Resampling.BICUBIC)
        )

    def to_bytes(pixels):
        return np.uint8(np.rint(np.clip(pixels, 0, 255)))

    for i, (rgb, rough, metallic, style) in enumerate(SWATCHES.values()):
        col, row = i % 4, i // 4
        tile = np.s_[row * CELL : (row + 1) * CELL, col * CELL : (col + 1) * CELL]
        grain = field(CELL, CELL)
        cloud = field(9, 8)
        scale = np.zeros_like(cloud)
        rgb = np.asarray(rgb, dtype=np.float32)
        shade = 0.97 + 0.045 * cloud + 0.028 * grain
        depth = 0.09 * grain
        if style == "wood":
            # Growth rings stretch along U. Cross-cut faces use a separate tile.
            fiber = field(10, CELL)
            knot = np.sqrt((x * 0.56 - 0.44) ** 2 + (y - 0.36) ** 2)
            ring = np.sin(82 * y + 3.2 * field(6, 9) + 1.8 * np.cos(48 * knot))
            weather = np.minimum(0.13, np.maximum(0, field(26, 5) * 0.055))
            shade -= weather + 0.075 * ring + 0.048 * fiber
            depth -= 0.17 * ring + 0.22 * fiber
        elif style == "stone":
            sediment = np.sin(49 * y + 2.4 * field(8, 8))
            pores = np.maximum(0, field(64, 60) - 0.72)
            moss = np.minimum(1, np.maximum(0, cloud * 0.45 + y - 0.9))
            shade -= 0.06 * sediment + 0.1 * pores + 0.2 * moss
            depth -= 0.23 * pores + 0.1 * sediment
            rgb = rgb - moss[..., None] * np.array([43, 24, 30])
        elif style in {"paint", "metal"}:
            chips = np.clip(2 * (0.36 * grain + field(25, 30) - 0.98), 0, 1)
            patina = np.clip(0.25 * field(17, 15) + 0.2 * cloud, 0, 0.54)
            scale = chips * 35 - patina * 21
            rgb = (1 - 0.64 * chips[..., None]) * rgb + chips[..., None] * [53, 38, 30]
            depth -= 0.27 * chips
            shade += 0.12 * patina
        elif style == "glass":
            shade += 0.17 * np.exp(-13 * ((x - 0.52) ** 2 + (y - 0.58) ** 2)) - 0.105 * y
        elif style == "leaf":
            midrib = np.exp(-51 * np.abs(y - 0.5))
            veins = np.maximum(0, np.cos(45 * x - 40 * np.abs(y - 0.5))) ** 17
            shade += 0.23 * midrib + 0.073 * veins - 0.10 * x
            depth += 0.25 * midrib + 0.1 * veins
        else:
            shade += 0.15 * x - 0.15 * np.exp(-8 * x) + 0.037 * field(7, 24)

        color[tile] = to_bytes(rgb * shade[..., None])
        material[tile] = to_bytes(
            np.stack((np.full_like(y, 255), rough + 11 * grain + scale, np.full_like(y, metallic)), axis=-1)
        )
        dy, dx = np.gradient(depth)
        frame = np.stack((-dx, -dy, np.ones_like(dx)), axis=-1)
        frame /= np.linalg.norm(frame, axis=-1)[..., None]
        normal[tile] = to_bytes((frame + 1) * 127.5)

    result = {}
    for name, pixels in (("color", color), ("orm", material), ("normal", normal)):
        image = Image.fromarray(pixels)
        if name != "color":
            image = image.resize((256, 256), Image.Resampling.BOX)
        output = io.BytesIO()
        image.save(output, format="PNG", compress_level=9)
        result[f"{name}.png"] = output.getvalue()
    return result
