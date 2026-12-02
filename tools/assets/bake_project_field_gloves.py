"""Bake the Helion field glove on the Project hand's original UVs.

Run with a cooked arms_runtime.glb. Pillow and NumPy are authoring dependencies.
The game cook embeds the finished textures and preserves every skin influence.
"""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image

from cook_project_fps_candidate import values
from cook_project_rifle_ready import read


def unit(vector):
    return vector / np.maximum(np.linalg.norm(vector, axis=-1, keepdims=True), 1e-10)


def covered_texels(positions, normals, uv, indices, size):
    """Interpolate surface landmarks at texel centers, including UV seam duplicates."""
    filled = np.zeros((size, size), dtype=bool)
    xyz = np.zeros((size, size, 3), dtype=np.float32)
    facing = np.zeros_like(xyz)
    pixels = uv * size - 0.5
    for ids in indices:
        a, b, c = pixels[ids]
        lo = np.maximum(0, np.ceil(np.min(pixels[ids], axis=0)).astype(int))
        hi = np.minimum(size - 1, np.floor(np.max(pixels[ids], axis=0)).astype(int))
        if (hi < lo).any():
            continue
        dx, dy = b - a, c - a
        det = dx[0] * dy[1] - dx[1] * dy[0]
        if abs(det) < 1e-7:
            continue
        yy, xx = np.mgrid[lo[1] : hi[1] + 1, lo[0] : hi[0] + 1]
        x, y = xx - a[0], yy - a[1]
        s = (x * dy[1] - y * dy[0]) / det
        t = (y * dx[0] - x * dx[1]) / det
        mask = (s >= 0) & (t >= 0) & (s + t <= 1)
        yy, xx = yy[mask], xx[mask]
        blend = np.stack((1 - s[mask] - t[mask], s[mask], t[mask]), axis=1)
        xyz[yy, xx] = blend @ positions[ids]
        facing[yy, xx] = blend @ normals[ids]
        filled[yy, xx] = True
    return filled, xyz[filled], unit(facing[filled])


def rounded_box(x, y, length, width, radius):
    ax = np.abs(x) - (length - radius)
    ay = np.abs(y) - (width - radius)
    return (
        np.hypot(np.maximum(ax, 0), np.maximum(ay, 0))
        + np.minimum(np.maximum(ax, ay), 0)
        - radius
    )


def color_glove(points, normal, joints, side):
    def joint(name):
        return joints["DEF-" + name + "." + side]

    wrist = joint("hand")
    forward = unit(joint("f_middle.01") - wrist)
    lateral = joint("f_pinky.01") - joint("f_index.01")
    lateral = unit(lateral - forward * (lateral @ forward))
    up = unit(np.cross(forward, lateral))
    if up[1] < 0:
        up = -up
    p = points - wrist
    x, y, top = p @ forward, p @ lateral, normal @ up
    back = np.clip((top + 0.2) / 0.45, 0, 1)
    # A continuous woven base covers the web spaces and flexion creases.
    color = np.tile([76.0, 91.0, 88.0], (len(points), 1))
    relief = np.zeros(len(x))
    phase = x * 3700 + y * 1350
    warp = 1.8 * np.sin(phase) + 2.3 * np.sin(y * 4200 - x * 700)

    def finish(mask, swatch, height=0.0):
        nonlocal color, relief
        mask = np.clip(mask, 0, 1)
        color = color * (1 - mask[:, None]) + np.asarray(swatch) * mask[:, None]
        relief = relief * (1 - mask) + height * mask

    # Taper the dorsal plate towards the carpal crease. The slotted margin
    # follows the thumb saddle, leaving a separate hinge for each knuckle.
    plate = rounded_box(
        x - 0.058, y + 0.0015, 0.039, 0.0155 + 0.13 * np.clip(x, 0, 0.1), 0.009
    )

    def panel(edge, direction, shell):
        finish(np.clip((0.0018 - edge) / 0.0007, 0, 1) * direction, [30, 39, 42], 0.15)
        finish(np.clip(-edge / 0.0015, 0, 1) * direction, shell, 0.85)

    panel(plate, back, [161, 172, 161])
    # Small amber pull-tab with two raised woven ribs at the cuff.
    tab = rounded_box(x - 0.030, y - 0.014, 0.009, 0.004, 0.002)
    finish(np.clip(-tab / 0.0008, 0, 1) * back, [195, 143, 77], 0.60)
    finish((np.abs(x - 0.029) < 0.0008) * (tab < 0) * back, [72, 71, 58], 0.35)
    panel(rounded_box(x - 0.012, y + 0.004, 0.0055, 0.033, 0.004), back, [87, 108, 105])
    # The palm is a flexible synthetic suede. Its diagonal grip ridges
    # stop before the seams and do not bridge the spaces between fingers.
    palm_patch = rounded_box(x - 0.065, y, 0.046, 0.035, 0.013)
    palm = np.clip((-top - 0.07) / 0.43, 0, 1) * np.clip(-palm_patch / 0.0015, 0, 1)
    finish(palm, [108, 119, 107], 0.2)
    ribs = (np.cos(x * 850 + y * 350) > 0.54) * palm
    finish(ribs * 0.70, [124, 132, 117], 0.6)
    for digit in ("thumb", "f_index", "f_middle", "f_ring", "f_pinky"):
        centers = [joint(digit + "." + str(i).zfill(2)) for i in (1, 2, 3)]
        centers.append(centers[-1] + 0.73 * (centers[-1] - centers[-2]))
        for i, (start, end) in enumerate(zip(centers, centers[1:])):
            axis = unit(end - start)
            across = unit(lateral - axis * (lateral @ axis))
            finger_up = unit(np.cross(axis, across))
            if finger_up @ up < 0:
                finger_up = -finger_up
            q = points - start
            length = np.linalg.norm(end - start)
            along, wide = q @ axis, q @ across
            crown = np.clip(((normal @ finger_up) + 0.12) / 0.5, 0, 1) * (
                np.abs(q @ finger_up) < 0.024
            )
            width = (0.0092 if digit not in ("f_pinky", "thumb") else 0.0074) * (
                1 - 0.11 * i
            )
            pad = rounded_box(
                along - length * 0.43, wide, length * 0.39, width, width * 0.52
            )
            panel(pad, crown, ([159, 166, 153], [125, 140, 132], [94, 112, 107])[i])
    # Twin inset strakes break the broad plane of the hand. All pattern
    # widths and spacings are in the metre-space deform skeleton.
    for offset in (-0.009, -0.004):
        channel = rounded_box(
            x - 0.062, y - offset - 0.13 * (x - 0.06), 0.020, 0.0009, 0.0008
        )
        finish((channel < 0) * (plate < -0.002) * back, [72, 91, 88], 0.52)
    return np.clip(color + warp[:, None], 0, 255).astype("uint8"), relief


def bake(source, output):
    doc, binary = read(source)
    skin = doc["skins"][0]
    matrices = (
        np.array(values(doc, binary, skin["inverseBindMatrices"]))
        .reshape(-1, 4, 4)
        .transpose(0, 2, 1)
    )
    rest = np.linalg.inv(matrices)[:, :3, 3]
    joints = {doc["nodes"][n]["name"]: p for n, p in zip(skin["joints"], rest)}
    prim = next(
        p
        for p in doc["meshes"][0]["primitives"]
        if doc["materials"][p["material"]]["name"] == "Body"
    )
    a = prim["attributes"]
    coords, normals, uv = [
        np.array(values(doc, binary, a[k]))
        for k in ("POSITION", "NORMAL", "TEXCOORD_0")
    ]
    indices = np.array(values(doc, binary, prim["indices"])).reshape(-1, 3)
    size = 2048
    covered, xyz, facing = covered_texels(coords, normals, uv, indices, size)
    colors = np.empty((len(xyz), 3), dtype="uint8")
    height = np.empty(len(xyz), dtype=np.float32)
    left = np.linalg.norm(xyz - joints["DEF-hand.L"], axis=1) < np.linalg.norm(
        xyz - joints["DEF-hand.R"], axis=1
    )
    for mask, side in ((left, "L"), (~left, "R")):
        colors[mask], height[mask] = color_glove(xyz[mask], facing[mask], joints, side)
    rgb = np.full((size, size, 3), [76, 91, 88], dtype="uint8")
    relief = np.zeros((size, size), dtype=np.float32)
    rgb[covered], relief[covered] = colors, height
    # Extrude into empty UV space to preserve chart edges under mipmapping.
    for _ in range(8):
        prior = covered.copy()
        for direction in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            fill = np.roll(prior, direction, (0, 1)) & ~covered
            rgb[fill] = np.roll(rgb, direction, (0, 1))[fill]
            relief[fill] = np.roll(relief, direction, (0, 1))[fill]
            covered |= fill
    dy, dx = np.gradient(relief)
    n = unit(np.stack((-dx * 1.6, -dy * 1.6, np.ones_like(dx)), axis=-1))
    output.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgb).save(
        output / "field_gloves.jpg", quality=94, subsampling=0, optimize=True
    )
    Image.fromarray(np.round((n * 0.5 + 0.5) * 255).astype("uint8")).save(
        output / "field_gloves_normal.png", optimize=True
    )
    # Preserve the source pattern, stitching and equipment markings. The field
    # jacket uses dyed twill with a cloth reflectance floor at grazing angles.
    jacket = next(m for m in doc["materials"] if m["name"] == "Jacket")
    texture = doc["textures"][
        jacket["pbrMetallicRoughness"]["baseColorTexture"]["index"]
    ]
    original = doc["images"][texture["source"]]["uri"]
    fabric = np.asarray(Image.open(source.parent / original).convert("RGB")).astype(
        np.float32
    )
    luminance = fabric @ np.array([0.213, 0.715, 0.072], dtype=np.float32)
    twill = np.stack(
        (0.64 * luminance + 54, 0.65 * luminance + 63, 0.61 * luminance + 62), axis=-1
    )
    red = np.clip((fabric[:, :, 0] - fabric[:, :, 1] - 9) / 48, 0, 1)
    amber = np.stack(
        (
            0.63 * fabric[:, :, 0] + 59,
            0.42 * fabric[:, :, 0] + 45,
            0.20 * fabric[:, :, 0] + 29,
        ),
        axis=-1,
    )
    twill = twill * (1 - red[:, :, None]) + amber * red[:, :, None]
    Image.fromarray(np.clip(twill, 0, 255).astype("uint8")).save(
        output / "field_sleeves.jpg", quality=92, optimize=True
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    bake(args.source, args.output)
