"""Two-triangle folded hedge leaves with coordinated PBR veins and wax."""

import numpy as np
from arboreto_crowns import UP, unit


def hedge_leaves(plant, start, end, across, width, normal, swatch):
    """Keep the original tip envelope, leaf count and index-LOD convention."""
    axis = end - start
    length = np.linalg.norm(axis, axis=1, keepdims=True)
    # Spatially coherent flushes rather than independent per-leaf confetti.
    x, y, z = end.T
    flush = np.sin(x * 6.7 + y * 4.2 + np.sin(z * 7.1))
    phase = np.sin(x * 62.0 - z * 47.0 + y * 31.0)
    # The bend is a crease about the midrib.
    cross = unit(np.cross(across, axis))
    face = np.where(np.sum(cross * normal, axis=1, keepdims=True) < 0, -cross, cross)
    fold = 0.036 + 0.023 * phase[:, None]
    shoulder = start + (0.50 + 0.088 * phase[:, None]) * axis - face * length * fold
    spread = width[:, None] * across
    skew = phase[:, None] * 0.115
    points = np.stack(
        (start, shoulder + spread * (1 + skew), end, shoulder - spread * (1 - skew)),
        axis=1,
    )
    # Retain broad canopy normals at the roots and local curvature at edges.
    central = unit(0.61 * normal + 0.39 * face + UP * 0.06)
    normals = unit(
        np.stack(
            (normal, central + 0.26 * across, central - 0.13 * axis / length,
             central - 0.26 * across),
            axis=1,
        )
    )
    # Reserve rows 6 and 7 for blossoms. One UV is a marker for crown_lods.
    tint = 0.50 * swatch + 1.15 + 1.17 * flush + 0.42 * (y - 0.7)
    rows = np.clip(np.rint(tint), 0, 5)
    uv = np.broadcast_to(
        [[0.875, 0.08], [0.777, 0.49], [0.875, 0.91], [0.973, 0.49]],
        (len(start), 4, 2),
    ).copy()
    uv[:, :, 1] = (uv[:, :, 1] + rows[:, None]) / 8
    plant.append(
        points, normals, uv,
        np.arange(len(points))[:, None] * 4 + np.array([[0, 1, 2, 0, 2, 3]]),
    )
    plant.leaves += len(start)


def leaf_detail(strip, channel, species):
    """Match vein position, normal and roughness in atlas coordinates."""
    h, w = strip.shape[0] // 8, strip.shape[1]
    y, x = np.mgrid[0:h, 0:w]
    x, y = (x + 0.5) / w - 0.5, (y + 0.5) / h
    rows = 6 if species == "biancospino" else 8
    for row in range(rows):
        tile = strip[h * row : h * (row + 1)]
        offset = x - 0.021 * np.sin(y * np.pi) * np.sin(2.4 * row)
        d = np.abs(offset)
        rib = np.exp(-((offset / 0.022) ** 2)) * (1.0 - 0.48 * y)
        fan = 6.0 * (y - 0.44 * d - 0.31 * d**2) + 0.19 * row
        veins = np.exp(-((np.sin(np.pi * fan) / 0.33) ** 2)) * np.exp(-3.5 * d)
        field = rib + 0.52 * veins
        if channel == 0:
            # Mature laurel is cooler and darker than new shoots.
            cool = np.array([0.89, 0.99, 1.12]) + row * np.array([0.017, 0.0, -0.015])
            tile *= cool * (0.87 + 0.14 * y + 0.07 * d)[..., None]
            tile += field[..., None] * [20.0, 19.0, 6.0]
        elif channel == 1:
            v = tile / 127.5 - 1
            dy, dx = np.gradient(field)
            v[:, :, 0] = 0.68 * v[:, :, 0] - 0.32 * dx + 0.095 * offset
            v[:, :, 1] = 0.68 * v[:, :, 1] + 0.32 * dy
            v[:, :, 2] = np.maximum(0.75, v[:, :, 2])
            tile[:] = (unit(v) + 1.0) * 127.5
        else:
            base = 152 if species == "lauro" else 178
            tile[:, :, 1] = np.clip(
                base + 0.27 * (tile[:, :, 1] - 165) + 14 * field + 12 * d - 2 * row,
                114, 222,
            )
