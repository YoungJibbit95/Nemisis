"""Metric UVs and low-cost silhouettes for rocks, trees, and understory."""

from math import cos, sin, tau, dist
from random import Random

from cook_outer_facility_trim import axis, cross, minus
from surfaces import BARK, FROND, LEAF


def face(mesh, material, points, uv):
    vertices, normals, texcoords, indices = mesh.batches[material]
    start = len(vertices)
    normal = axis(cross(minus(points[1], points[0]), minus(points[2], points[0])))
    vertices.extend(points)
    normals.extend([normal] * 3)
    texcoords.extend(uv)
    indices.extend(range(start, start + 3))


def stone_face(mesh, material, a, b, c):
    n = cross(minus(b, a), minus(c, a))
    dominant = max(range(3), key=lambda i: abs(n[i]))
    u, v = ((2, 1), (0, 2), (0, 1))[dominant]
    face(mesh, material, (a, b, c), [(p[u] / 4, -p[v] / 4) for p in (a, b, c)])


def ridge(mesh, rng, slug, x, y, z, radius, height, material):
    # Retain the original world random draws and keep the base silhouette in its envelope.
    size = [rng.uniform(0.84, 1.15) for _ in range(13)]
    level = [rng.uniform(0.35, 0.63) for _ in range(13)]
    cap = [rng.uniform(0.78, 1.02) for _ in range(13)]
    shape = {
        "kairon": (
            (0, 1),
            (0.18, 0.95),
            (0.23, 0.77),
            (0.48, 0.73),
            (0.59, 0.55),
            (0.88, 0.36),
            (1, 0.16),
        ),
        "khepra": (
            (0, 1),
            (0.12, 0.94),
            (0.31, 0.78),
            (0.37, 0.73),
            (0.62, 0.58),
            (0.80, 0.38),
            (0.94, 0.24),
        ),
        "boreas": (
            (0, 1),
            (0.20, 0.92),
            (0.43, 0.82),
            (0.67, 0.58),
            (0.88, 0.42),
            (1.03, 0.18),
        ),
    }.get(slug, ((0, 1), (0.25, 0.85), (0.48, 0.72), (0.79, 0.48), (1.0, 0.20)))
    rings = []
    for fraction, width in shape:
        band = []
        for i in range(13):
            angle = tau * i / 13
            sweep = fraction * radius * (0.18 if slug == "boreas" else 0.11)
            edge = 1 + sin(angle * 3 + fraction * 2) * 0.085 * fraction
            variation = 1 + (level[i] + cap[i] - 1.38) * 0.8
            r = radius * width * size[i] * edge
            band.append(
                (
                    x + r * cos(angle) + sweep,
                    y - 0.3 + height * min(1.075, fraction * variation),
                    z + r * sin(angle) * 0.7,
                )
            )
        rings.append(band)
    for lower, upper in zip(rings, rings[1:]):
        for i in range(13):
            j = (i + 1) % 13
            stone_face(mesh, material, lower[i], upper[i], upper[j])
            stone_face(mesh, material, lower[i], upper[j], lower[j])
    peak = (x + radius * 0.11, y + height * 1.09, z)
    for i in range(13):
        stone_face(mesh, material, rings[-1][i], peak, rings[-1][(i + 1) % 13])


def tube(mesh, route, radii, sides):
    rings = []
    v = 0.0
    for i, point in enumerate(route):
        tangent = axis(minus(route[min(i + 1, len(route) - 1)], route[max(0, i - 1)]))
        guide = (0, 0, 1) if abs(tangent[2]) < 0.9 else (1, 0, 0)
        width = axis(cross(tangent, guide))
        depth = cross(tangent, width)
        radius = radii[i]
        rings.append(
            [
                tuple(
                    point[k]
                    + radius
                    * (
                        cos(tau * j / sides) * width[k]
                        + sin(tau * j / sides) * depth[k]
                    )
                    for k in range(3)
                )
                for j in range(sides)
            ]
        )
        if i == 0:
            continue
        new_v = v - dist(route[i - 1], point) / 2.0
        for j in range(sides):
            k = (j + 1) % sides
            lo, hi = j / sides, (j + 1) / sides
            mesh.quad(
                BARK,
                rings[i - 1][j],
                rings[i - 1][k],
                rings[i][k],
                rings[i][j],
                ((lo, v), (hi, v), (hi, new_v), (lo, new_v)),
            )
        v = new_v
    return rings[0], rings[-1]


def leaf(mesh, material, origin, angle, size, tilt):
    x, y, z = origin
    dx, dz = cos(angle), sin(angle)
    middle = (
        x + dx * size * 0.46,
        y + size * (0.13 + tilt * 0.46),
        z + dz * size * 0.46,
    )
    tip = (x + dx * size, y + size * tilt, z + dz * size)
    wing = size * 0.24
    left = (middle[0] - dz * wing, middle[1] - size * 0.12, middle[2] + dx * wing)
    right = (middle[0] + dz * wing, middle[1] - size * 0.12, middle[2] - dx * wing)
    for points, uv in (
        ((origin, middle, left), ((0.5, 1), (0.5, 0.48), (0.02, 0.48))),
        ((left, middle, tip), ((0.02, 0.48), (0.5, 0.48), (0.5, 0))),
        ((middle, right, tip), ((0.5, 0.48), (0.98, 0.48), (0.5, 0))),
        ((origin, right, middle), ((0.5, 1), (0.98, 0.48), (0.5, 0.48))),
    ):
        face(mesh, material, points[::-1], uv[::-1])


def habitat(mesh, world_rng, x, z, height, radius, *, near=True):
    # Do not change the random sequence used for subsequent gameplay placements.
    for _ in range(7 * (2 + 17 * 2)):
        world_rng.random()
    rng = Random(repr((x, z, height, radius)))
    trunk = [
        (x, 0, z),
        (x - height * 0.035, height * 0.28, z),
        (x + height * 0.07, height * 0.69, z - height * 0.025),
        (x + height * 0.035, height * 0.96, z),
    ]
    tube(
        mesh,
        trunk,
        [height * s for s in (0.13, 0.084, 0.040, 0.012)],
        11 if near else 6,
    )
    phase = rng.uniform(0, tau)
    branches = 7 if near else 5
    for i in range(branches):
        angle = phase + tau * i / branches + rng.uniform(-0.25, 0.25)
        dx, dz = cos(angle), sin(angle)
        root = (
            x + dx * height * rng.uniform(0.15, 0.27),
            0.025,
            z + dz * height * 0.26,
        )
        flare = (x + dx * height * 0.13, height * 0.065, z + dz * height * 0.13)
        tube(
            mesh,
            [(x, height * 0.24, z), flare, root],
            [height * 0.045, height * 0.028, 0.014],
            5 if near else 3,
        )
        start = (x + height * 0.024, height * rng.uniform(0.49, 0.74), z)
        shoulder = (
            x + dx * radius * 0.27,
            height * rng.uniform(0.72, 0.87),
            z + dz * radius * 0.27,
        )
        crown = (
            x + dx * radius * 0.67,
            height * rng.uniform(0.81, 1.01),
            z + dz * radius * 0.67,
        )
        tube(
            mesh,
            [start, shoulder, crown],
            [height * 0.033, height * 0.020, 0.019],
            6 if near else 4,
        )
        for tier in range(3 if near else 1):
            fraction = 0.47 + tier * 0.24
            origin = tuple(a + (b - a) * fraction for a, b in zip(shoulder, crown))
            for side in (-1, 1):
                branch_angle = angle + side * rng.uniform(0.49, 1.25)
                reach = radius * rng.uniform(0.28, 0.52)
                direction = cos(branch_angle), sin(branch_angle)
                tip = (
                    origin[0] + direction[0] * reach,
                    origin[1] + reach * 0.22,
                    origin[2] + direction[1] * reach,
                )
                tube(mesh, [origin, tip], [0.028, 0.006], 4 if near else 3)
                leaves = 5 if near else 3
                for j in range(leaves):
                    t = (j + 1) / leaves
                    node = tuple(a + (b - a) * t for a, b in zip(origin, tip))
                    leaf(
                        mesh,
                        FROND if rng.random() < 0.32 else LEAF,
                        node,
                        branch_angle + (-1 if j % 2 else 1) * rng.uniform(0.67, 1.24),
                        reach * rng.uniform(0.32, 0.66),
                        rng.uniform(-0.33, 0.27),
                    )
