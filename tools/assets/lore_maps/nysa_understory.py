"""Understorey colonies along Nysa's basalt shoulders, root beds and wetland margins."""

from math import cos, pi, sin, tau
from random import Random

from field_kit import nysa_leaf
from natural_mesh import face, tube
from nysa_terrain import SHELVES, TRACKS, surface_height
from surfaces import FROND, LEAF

# Each colony is a curved, elongated patch, in metres. The same species recur
# across the basin, but moisture pockets change the coverage and plant heights.
# x, z, long radius, short radius, heading (radians), tuft count
WETLAND = (
    (35.8, 24.2, 3.8, 1.4, 0.70, 64),
    (39.4, 21.6, 4.4, 1.8, 0.36, 70),
    (40.0, 25.0, 3.6, 1.45, 0.20, 45),
    (36.1, 28.7, 4.2, 1.8, 1.1, 43),
    (48.5, 26.5, 4.8, 2.3, 0.57, 56),
    (44.7, 33.8, 3.8, 1.45, -0.22, 34),
    (38.8, 32.3, 3.3, 1.2, 0.15, 25),
    (44.3, 17.3, 3.9, 1.8, -0.66, 34),
    (-10.8, 29.0, 5.1, 1.48, 0.08, 40),
    (3.7, 28.9, 5.8, 1.25, -0.04, 42),
    (17.8, 29.2, 4.2, 1.45, 0.22, 43),
    (24.8, 25.3, 3.4, 2.4, 0.69, 32),
    (-15.1, 16.8, 3.5, 0.9, 0.13, 23),
    (13.8, 16.6, 3.3, 1.25, -0.16, 26),
    (-35.8, -32.9, 5.2, 1.6, 0.15, 46),
    (-21.8, -32.0, 4.4, 1.5, -0.26, 37),
    (-54.5, 28.0, 3.7, 1.9, -0.52, 27),
    (-60.2, 38.2, 3.4, 1.6, 0.74, 25),
    (53.4, -52.6, 3.7, 1.4, 0.87, 23),
    (54.4, -19.0, 3.7, 1.7, 0.94, 26),
    (58.7, 47.2, 4.2, 1.9, -0.46, 33),
)


def banks():
    # Lay these along the actual turning shoulders, independent of the terrain treads.
    north, basalt, east = SHELVES
    for ridge, stations in (
        (
            basalt,
            (
                (-46, 1, 31),
                (-37, 1, 41),
                (-30, 1, 64),
                (-24, 1, 62),
                (-17, 1, 52),
                (-10, 1, 39),
                (-30, -1, 37),
                (-18, -1, 29),
            ),
        ),
        (north, ((-16, 1, 30), (-4, -1, 32), (7, -1, 29), (17, 1, 24))),
        (east, ((-16, -1, 25), (-2, -1, 27), (9, 1, 24))),
    ):
        for along, side, count in stations:
            center, half_width, _ = ridge.section(along)
            x, _, z = ridge.xyz(along, 0, center + side * (half_width - 1.15))
            yield x, z, 4.2, 0.95, pi / 2 if ridge.across_z else 0, count


def corridor_distance_squared(x, z, a, b):
    dx, dz = b[0] - a[0], b[1] - a[1]
    t = min(1, max(0, ((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz)))
    return (x - a[0] - t * dx) ** 2 + (z - a[1] - t * dz) ** 2


def plantable(x, z, clearance):
    # Keep the through-doors unobstructed on both sides, including the central
    # spawn exits, the upper laboratory stair and the surface of the water court.
    protected = (
        (-30, 30, -24, 15),
        (-55, -33, 34, 50),
        (36, 56, -48, -32),
        (-47, -41, 31, 53),
        (43, 49, -51, -29),
        (-20.5, 20.5, 18.35, 27.65),
        (39.4, 46.8, 26.8, 31.1),
    )
    for x0, x1, z0, z1 in protected:
        if x0 - clearance < x < x1 + clearance and z0 - clearance < z < z1 + clearance:
            return False
    for _, width, _, route in TRACKS:
        if any(
            corridor_distance_squared(x, z, a, b) < (width * 0.5 + clearance) ** 2
            for a, b in zip(route, route[1:])
        ):
            return False
    if corridor_distance_squared(x, z, (34.0, 20.0), (43.0, 29.0)) < (0.97 + clearance) ** 2:
        return False
    for ridge in SHELVES:
        along, offset = (z, x) if ridge.across_z else (x, z)
        if ridge.start <= along <= ridge.end:
            center, width, _ = ridge.section(along)
            distance = abs(offset - center)
            if distance < 1.65 + clearance or width - 0.25 < distance < width + 1.2:
                return False
    return True


def grass(mesh, root, heading, height, spread, width, material):
    """A bent, tapered sedge blade. Longitudinal UVs follow the leaf midrib."""
    x, y, z = root
    dx, dz = cos(heading), sin(heading)
    sx, sz = -dz, dx

    def point(along, elevation, side):
        return x + dx * along + sx * side, y + elevation, z + dz * along + sz * side

    a = point(0, 0, -width * 0.47)
    b = point(0, 0, width * 0.47)
    c = point(spread * 0.27, height * 0.74, width * 0.35)
    d = point(spread * 0.27, height * 0.78, -width * 0.39)
    tip = point(spread, height, width * 0.11)
    mesh.quad(material, a, b, c, d, ((0.31, 1), (0.69, 1), (0.64, 0.40), (0.36, 0.40)))
    face(mesh, material, (d, c, tip), ((0.36, 0.40), (0.64, 0.40), (0.51, 0.02)))


def tuft(mesh, root, size, heading, rng, variation):
    for i in range(7):
        angle = heading + i * 2.39996 + rng.uniform(-0.20, 0.20)
        h = size * rng.uniform(0.56, 1.25)
        grass(
            mesh,
            root,
            angle,
            h,
            h * rng.uniform(0.36, 1.12),
            size * rng.uniform(0.10, 0.20),
            LEAF if (variation + i) % 4 else FROND,
        )
    # Creeping perennials below the sedges close the brown gaps between tussocks.
    for side in (-1, 1):
        length = size * rng.uniform(0.75, 1.38)
        nysa_leaf(
            mesh,
            root,
            heading + side * 1.36,
            length,
            length * 0.17,
            0.20,
            variation,
            LEAF if side < 0 else FROND,
            False,
        )


def fern(mesh, root, radius, heading):
    # Pinnate rosettes carry individual pointed leaflets instead of textured cards.
    x, y, z = root
    for frond in range(5):
        angle = heading + tau * frond / 5
        dx, dz = cos(angle), sin(angle)
        grass(mesh, root, angle, radius * 0.38, radius, radius * 0.055, FROND)
        for pair in range(4):
            t = 0.22 + pair * 0.16
            node = x + dx * radius * t, y + radius * (0.55 * t - 0.18 * t * t), z + dz * radius * t
            for side in (-1, 1):
                length = radius * (0.37 - 0.23 * t)
                nysa_leaf(
                    mesh,
                    node,
                    angle + side * (1.02 - 0.28 * t),
                    length,
                    length * 0.14,
                    0.19 - 0.22 * t,
                    pair,
                    LEAF if pair % 2 else FROND,
                    False,
                )


def sapling(mesh, root, height, heading, rng):
    x, y, z = root
    middle = (x + 0.07 * cos(heading), y + height * 0.53, z + 0.07 * sin(heading))
    tip = (x + 0.19 * cos(heading), y + height, z + 0.19 * sin(heading))
    tube(mesh, (root, middle, tip), (height * 0.032, height * 0.019, height * 0.004), 5)
    for i in range(8):
        t = 0.30 + i * 0.085
        angle = heading + i * 2.39996
        length = height * (0.61 - 0.30 * t)
        node = x + 0.16 * t * cos(heading), y + height * t, z + 0.16 * t * sin(heading)
        nysa_leaf(
            mesh,
            node,
            angle,
            length,
            length * rng.uniform(0.15, 0.22),
            0.22 + 0.19 * t,
            i,
            LEAF if i % 3 else FROND,
            True,
        )


def build(mesh):
    for k, (cx, cz, major, minor, heading, count) in enumerate((*WETLAND, *banks())):
        rng = Random(913037 + k)
        dx, dz = cos(heading), sin(heading)
        phase = rng.uniform(0, tau)
        shrubs = 0
        drawn = 0
        for _ in range(count * 20):
            if drawn == count:
                break
            angle = rng.uniform(0, tau)
            radius = rng.random() ** 0.60
            u, v = radius * cos(angle), radius * sin(angle)
            # A bent spine and scalloped margins keep adjoining colonies distinct.
            along = u * major
            cross = minor * (
                v * (0.84 + 0.20 * cos(3 * pi * u + phase)) + 0.31 * sin(pi * u + phase)
            )
            x, z = cx + dx * along - dz * cross, cz + dz * along + dx * cross
            size = rng.uniform(0.27, 0.51) * (1.12 - 0.24 * radius)
            if not plantable(x, z, size * 1.45):
                continue
            root = (x, surface_height(x, z) + 0.034, z)
            tuft(mesh, root, size, phase + rng.uniform(-1.2, 1.2), rng, drawn)
            if k % 2 == 0 and drawn == count // 2 and plantable(x, z, 1.02):
                fern(mesh, root, rng.uniform(0.66, 0.96), phase)
            if not shrubs and k % 3 == 0 and drawn > count // 3 and plantable(x, z, 1.20):
                sapling(mesh, root, rng.uniform(0.84, 1.38), phase, rng)
                shrubs = 1
            drawn += 1
