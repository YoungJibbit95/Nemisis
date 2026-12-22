"""Foliage, petals and matching atlas details for the two flowering shrubs."""

import numpy as np
from arboreto_crowns import UP, unit


def _blade_batch(plant, base, tip, face, width, shoulder, crease, twist, rows):
    """Fold two triangles about their common rib, keeping the crown LOD markers."""
    axis = tip - base
    across = unit(np.cross(axis, face))
    plane = unit(np.cross(across, axis))
    centre = base + axis * shoulder[:, None] + plane * (width * crease)[:, None]
    wing = width[:, None] * across
    skew = (width * twist)[:, None] * unit(axis)
    points = np.stack((base, centre + wing + skew, tip, centre - wing - skew), axis=1)
    # Retain soft outward normals on narrow leaves while the shoulders
    # follow the local curvature. Fold direction may be concave or convex.
    middle = unit(0.65 * face + 0.35 * plane)
    lean = across * (0.74 * crease[:, None])
    normals = unit(np.stack((face, middle - lean, middle, middle + lean), axis=1))
    count = len(base)
    uv = np.broadcast_to(
        [[0.875, 0.09], [0.777, 0.52], [0.875, 0.91], [0.973, 0.52]],
        (count, 4, 2),
    ).copy()
    uv[:, :, 1] = (uv[:, :, 1] + rows[:, None]) / 8
    indices = 4 * np.arange(count)[:, None] + [0, 1, 2, 0, 2, 3]
    plant.append(points, normals, uv, indices)
    plant.leaves += count


def foliage(plant, path, count, length, angle, along):
    """Triplets of lanceolate oleander leaves or alternate narrow broom leaves."""
    rng = plant.rng
    pink = plant.species == "oleandro"
    index = np.arange(count)
    if pink:
        node = index // 3
        t = 0.055 + 0.90 * node / node[-1]
        t += rng.uniform(-0.027, 0.027, node[-1] + 1)[node]
        yaw = angle + node * 1.14 + (index % 3) * (2 * np.pi / 3)
    else:
        t = np.linspace(0.04, 0.98, count)
        yaw = angle + index * np.pi * (3 - np.sqrt(5))
    root = along(path, t)
    tangent = unit(along(path, t + 0.01) - along(path, t - 0.01))
    yaw += rng.uniform(-0.15, 0.15, count)
    out = np.stack((np.cos(yaw), np.zeros(count), np.sin(yaw)), axis=1)
    sideways = unit(np.cross(out, tangent))
    # Older leaves hang farther from the stem. Younger tips follow its axis.
    elevation = (0.27 if pink else 0.38) + 0.76 * t + rng.uniform(-0.31, 0.46, count)
    axis = unit(out + elevation[:, None] * tangent)
    taper = 1 - 0.28 * t**3 if pink else 1 - 0.68 * t**2
    reach = length * rng.uniform(0.74, 1.17, count) * taper
    tip = root + axis * reach[:, None]
    span = (0.107, 0.149) if pink else (0.11, 0.148)
    width = reach * rng.uniform(*span, count)
    face = unit(UP + 0.60 * out + sideways * rng.uniform(-0.68, 0.68, (count, 1)))
    row = np.clip(np.rint(t * 3.8 + rng.uniform(-1.0, 1.9, count)), 0, 5)
    _blade_batch(
        plant, root, tip, face, width, rng.uniform(0.40, 0.59, count),
        rng.uniform(-0.42, -0.15, count), rng.uniform(-0.31, 0.31, count), row,
    )


def blossom(plant, center, yaw, radius):
    """Five pinwheel lobes or one upright banner, two wings and a paired keel."""
    rng = plant.rng
    front = unit([np.cos(yaw), rng.uniform(0.34, 1.15), np.sin(yaw)])
    right = unit(np.cross(UP, front))
    up = np.cross(front, right)
    if plant.species == "oleandro":
        theta = (yaw + np.arange(5) * (2 * np.pi / 5))[:, None]
        spoke = np.cos(theta) * right + np.sin(theta) * up
        tangent = np.cross(front, spoke)
        axis = spoke + 0.44 * front + 0.17 * tangent
        face = unit(front - 0.32 * spoke + 0.26 * tangent)
        width = rng.uniform(0.54, 0.64, 5)
        shoulder = rng.uniform(0.61, 0.71, 5)
        crease = rng.uniform(0.15, 0.29, 5)
        twist = rng.uniform(0.21, 0.32, 5)
        rows = np.full(5, rng.integers(6, 8))
    else:
        # Broom is bilaterally symmetric, with the two lower petals
        # meeting at the projecting keel rather than a radial star.
        frame = np.array([right, up, front])
        axis = np.array([
            [0, 1.26, 0.24], [-0.84, 0.13, 0.78], [0.84, 0.13, 0.78],
            [-0.13, -0.52, 1.16], [0.13, -0.52, 1.16],
        ]) @ frame
        face = unit(np.array([
            [0, -0.05, 1], [-0.60, 0.66, 0.64], [0.60, 0.66, 0.64],
            [-0.79, 0.38, 0.26], [0.79, 0.38, 0.26],
        ]) @ frame)
        width = np.array([0.75, 0.36, 0.36, 0.23, 0.23])
        shoulder = np.array([0.64, 0.55, 0.55, 0.58, 0.58])
        crease = np.array([0.32, -0.26, -0.26, 0.41, 0.41])
        twist = np.array([0.0, 0.24, -0.24, 0.12, -0.12])
        rows = np.array([7, 7, 7, 6, 6])
    _blade_batch(
        plant, np.tile(center, (5, 1)), center + radius * axis, face,
        width * radius, shoulder, crease, twist, rows,
    )


def scan_coordinates(species):
    """Trace the rib in the pinned 1024x512 LeafSet018 scan, root to tip."""
    if species == "oleandro":
        guide = [(31, 493), (158, 499), (262, 501), (380, 506), (449, 505)]
        width = 274
    else:
        guide = [(15, 155), (130, 160), (245, 167), (362, 171), (470, 167)]
        width = 296
    y, x = np.mgrid[guide[-1][0] : guide[0][0] - 1 : -1, 0:width]
    rows, centres = zip(*guide)
    x = np.interp(y, rows, centres) + 0.5 * (width - 1) - x
    return x.astype("f4"), y.astype("f4")


def _stems(tree, channel, pink):
    """Keep the original bark relief low on old wood, flatten it on new canes."""
    x = (np.arange(tree.shape[1]) + 0.5) / tree.shape[1]
    shoot = np.clip((x - 0.42) / 0.12, 0, 1)[None, :]
    y = (np.arange(tree.shape[0]) + 0.5)[:, None] / tree.shape[0]
    phase = 2 * np.pi * (17 * x + 0.11 * np.sin(2 * np.pi * (y + x)))
    phase += 0.53 * np.sin(29 * x)
    flute = np.cos(phase)
    if channel == 0:
        base = np.array([100, 79, 53] if pink else [87, 82, 44])
        cane = np.array([108, 116, 55] if pink else [104, 132, 47])
        value = tree.mean(axis=2)
        tone = 1 + (0.74 - 0.42 * shoot) * (value / value.mean() - 1)
        tone += (0.018 + 0.036 * shoot) * flute
        tree[:] = (base + shoot[..., None] * (cane - base)) * tone[..., None]
    elif channel == 1:
        tree[:, :, :2] = 127.5 + (tree[:, :, :2] - 127.5) * (1 - 0.6 * shoot[..., None])
        tree[:, :, 0] += 10 * np.sin(phase)
        tree[:, :, 2] = np.maximum(tree[:, :, 2], 210)
    else:
        tree[:, :, 1] = 181 + 0.4 * (tree[:, :, 1] - 165) - 27 * shoot + 6 * flute


def _petal(tile, channel, x, y, color, pink):
    # The converging fan is shared by albedo, local curvature and roughness.
    # Root and shoulder UVs leave a gutter on each side of the atlas cell.
    s = x / (0.22 + y) + (0.14 * y if pink else 0.0)
    angle = np.arctan(2.4 * s)
    ribs = np.exp(-((np.sin(8.0 * angle) / 0.37) ** 2))
    vein = ribs * np.clip(1.13 - y, 0, 1)
    throat = np.exp(-((y - 0.09) / 0.17) ** 2)
    eye = np.exp(-(((y - 0.26) / 0.125) ** 2 + (x / 0.152) ** 2))
    edge = np.clip(y * y + x * x * 2, 0, 1)
    if channel == 0:
        warm = [255, 190, 68] if pink else [174, 76, 8]
        lip = [255, 193, 205] if pink else [255, 231, 74]
        pigment = color + (lip - color) * (0.69 * edge[..., None])
        pigment *= (1 - 0.16 * vein - 0.10 * eye)[..., None]
        pigment[:, :, 1] -= (39 if pink else 55) * eye
        tile[:] = pigment + (warm - pigment) * throat[..., None]
    elif channel == 1:
        # Petals have soft radiating pleats, not the underlying leaf midrib.
        dy, dx = np.gradient(0.58 * vein - 0.76 * eye + 0.21 * np.cos(13 * angle))
        tile[:, :, 0] = 127.5 + 127.5 * (-0.66 * dx - 0.32 * x)
        tile[:, :, 1] = 127.5 + 127.5 * (0.66 * dy + 0.20 * (y - 0.54))
        tile[:, :, 2] = 255
    else:
        tile[:, :, 0] = 255 - 39 * throat - 14 * eye
        tile[:, :, 1] = (174 if pink else 165) + 22 * vein + 17 * eye - 13 * edge


def shrub_surface(tree, strip, channel, species, colors):
    """Rework the eight atlas rows in place without any new textures."""
    pink = species == "oleandro"
    _stems(tree, channel, pink)
    h, w = strip.shape[0] // 8, strip.shape[1]
    y, x = np.mgrid[0:h, 0:w]
    x, y = (x + 0.5) / w - 0.5, (y + 0.5) / h
    for row in range(8):
        tile = strip[row * h : (row + 1) * h]
        if row >= 6:
            _petal(tile, channel, x, y, colors[row - 4], pink)
            continue
        # The scan supplies the small irregularities. Keep the primary rib
        # at the mesh fold and use narrower secondary veins on oleander.
        d = np.abs(x)
        rib = np.exp(-((x / 0.023) ** 2)) * (1 - 0.53 * y)
        fan = (8 if pink else 5) * (y - 0.49 * d - 0.38 * d**2) + row * 0.21
        vein = np.exp(-((np.sin(np.pi * fan) / 0.31) ** 2)) * np.exp(-3.2 * d)
        relief = rib + 0.49 * vein
        root = np.exp(-((y / 0.23) ** 2))
        if channel == 0:
            # Mature oleander is dark evergreen, broom a paler olive.
            tint = np.array([0.85, 1.0, 1.2] if pink else [1.01, 1.03, 0.95])
            mature = tint + row * np.array([0.019, 0.006, -0.024])
            tile *= mature * (0.92 + 0.12 * y)[..., None]
            tile += relief[..., None] * [26, 29, 13]
        elif channel == 1:
            v = tile / 127.5 - 1
            dy, dx = np.gradient(relief)
            v[:, :, 0] = 0.57 * v[:, :, 0] - 0.35 * dx + 0.14 * x
            v[:, :, 1] = 0.57 * v[:, :, 1] + 0.35 * dy
            v[:, :, 2] = np.maximum(0.79, v[:, :, 2])
            tile[:] = (unit(v) + 1) * 127.5
        else:
            tile[:, :, 0] = 255 - 24 * root - 6 * vein
            rough = 148 if pink else 178
            tile[:, :, 1] = np.clip(
                rough + 0.25 * (tile[:, :, 1] - 160) + 16 * relief + 12 * d - 1.6 * row,
                115, 218,
            )
