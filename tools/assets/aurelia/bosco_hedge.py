"""Two-triangle folded hedge leaves with coordinated PBR veins and wax."""

import numpy as np
from arboreto_crowns import UP, unit


def hedge_leaves(plant, start, end, across, width, normal, swatch):
    plant.hedge_blades.append(plant.count + 4 * np.arange(len(start)))
    points, normals, uv = _folded(start, end, across, width, normal, swatch)
    plant.append(
        points, normals, uv,
        np.arange(len(points))[:, None] * 4 + np.array([[0, 1, 2, 0, 2, 3]]),
    )
    plant.leaves += len(start)


def _folded(start, end, across, width, normal, swatch):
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
    central = unit(0.53 * normal + 0.47 * face + UP * 0.06)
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
    # Match the winding to the face used for shading. Swap the shoulders
    # together, leaving the two-triangle topology and LOD marker untouched.
    reverse = np.sum(cross * face, axis=1) < 0
    for data in (points, normals):
        data[reverse] = data[reverse][:, [0, 3, 2, 1]]
    return points, normals, uv


_SHOOT_GRIDS = {0: (6, 12), 2: (14, 5)}
# Each shoot has long outer blades, a shorter leader and a recessed lower leaf.
_FAN_ANGLES = (-2.36, -1.05, 0.0, 1.05, 2.36)
_FAN_REACH = (0.59, 1.0, 0.78, 1.0, 0.96)


def _shoots(rng, extent, axis, sign):
    """Stagger five-blade fans round the corners and between the longer boughs."""
    height = extent[1]
    cap = axis == 0
    cols, levels = _SHOOT_GRIDS[axis]
    normal = np.eye(3)[axis] * sign
    tangent = np.cross(UP, normal)
    col, level = np.indices((cols, levels)).reshape(2, -1)
    count = len(col)
    # Jitter groups as a unit, giving each bough a distinct angle and flush.
    u = (col + rng.uniform(0.10, 0.90, count)) / cols
    v = (level + rng.uniform(0.11, 0.89, count)) / levels
    offset = (u - 0.5) * (0.65 if cap else 2.98)
    # Spread the last tier towards the crown and curl a few lower tips
    # towards the foot. The established middle sprays already overlap.
    if cap:
        y = (0.055 + 0.85 * v) * height
    else:
        y = np.interp(
            v,
            [0, 0.1, 0.3, 0.5, 0.7, 0.9, 1],
            [0.066, 0.098, 0.29, 0.48, 0.71, 0.884, 0.918],
        ) * height
    outward = 1.49 if cap else 0.255
    anchor = offset[:, None] * tangent + y[:, None] * UP + normal * outward
    anchor = np.repeat(anchor, len(_FAN_ANGLES), axis=0)
    # Roll the outer shoots around the arris instead of meeting at a seam.
    splay = np.clip(offset / (0.36 if cap else 1.48), -1, 1)
    aim = splay**3 * 0.86 + rng.uniform(-0.88, 0.88, count)
    angle = np.repeat(aim, len(_FAN_ANGLES)) + np.tile(_FAN_ANGLES, count)
    n = len(angle)
    angle += rng.uniform(-0.32, 0.32, n)
    radius = rng.uniform(0.195, 0.275, n)
    lift = radius * np.cos(angle) + 0.025
    # Bend the lowest and highest shoots back into the existing envelope.
    lift = np.clip(lift, 0.104 - anchor[:, 1], height - 0.103 - anchor[:, 1])
    forward = rng.uniform(0.174, 0.269, n) if cap else rng.uniform(0.204, 0.311, n)
    delta = (radius * np.sin(angle))[:, None] * tangent + lift[:, None] * UP
    delta += forward[:, None] * normal
    # The width axis stays transverse to the midrib. Vary roll without
    # turning the broad side of the leaf away from the face being screened.
    across = unit(np.cross(delta, normal))
    roll = rng.uniform(-0.66, 0.66, n)[:, None]
    across = across * np.cos(roll) + unit(np.cross(delta, across)) * np.sin(roll)
    reach = np.tile(_FAN_REACH, count)
    delta *= reach[:, None]
    width = rng.uniform(0.054, 0.089, n) * reach
    shade = unit(normal + 0.51 * UP + 0.38 * unit(delta))
    swatch = np.repeat(rng.integers(0, 6, count), len(_FAN_ANGLES))
    return _folded(anchor, anchor + delta, across, width, shade, swatch)


def dress_hedge(vertices, leaf_bases, rng):
    """Replant buried foliage after scaling. Leave woody stems and blossoms intact."""
    pos = vertices[:, :3]
    lo, hi = pos.min(0), pos.max(0)
    origin = (lo + hi) * 0.5
    origin[1] = lo[1]
    leaves = np.concatenate(leaf_bases)[:, None] + np.arange(4)
    points = pos[leaves] - origin
    # Only use leaves completely inside the dense heart of the hedge.
    depth = np.abs(points).max(axis=1)
    buried = np.flatnonzero((depth < [1.50, 1.57, 0.26]).all(axis=1))
    # Trade the largest hidden blades first, preserving the smaller filler.
    q = points[buried]
    span = np.cross(q[:, 2] - q[:, 0], q[:, 3] - q[:, 1])
    buried = buried[np.argsort(-np.linalg.norm(span, axis=1), kind="stable")]
    groups = sum(cols * levels for cols, levels in _SHOOT_GRIDS.values())
    buried = buried[:2 * groups * len(_FAN_ANGLES)]
    rng.shuffle(buried)
    # Break up the long ranks with cool and warm patches on existing swatches.
    x, y, z = points[:, 0].T
    flush = np.sin(4.3 * x + 3.9 * y + 2.1 * np.sin(5.4 * y + z * 6.7))
    rows = np.floor(vertices[leaves[:, 0], 7] * 8)
    shift = np.clip(rows + np.rint(1.38 * flush), 0, 5) - rows
    vertices[leaves, 7] += shift[:, None] / 8
    for axis in _SHOOT_GRIDS:
        for sign in (-1, 1):
            p, normals, uv = _shoots(rng, hi - lo, axis, sign)
            if len(buried) < len(p):
                raise ValueError("Not enough interior leaves for hedge shoots")
            group, buried = buried[:len(p)], buried[len(p):]
            vertices[leaves[group]] = np.concatenate((p + origin, normals, uv), axis=-1)
    if not (np.array_equal(pos.min(0), lo) and np.array_equal(pos.max(0), hi)):
        raise ValueError("Hedge shoots changed the original bounds")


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
