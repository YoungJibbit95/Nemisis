"""Nysa rain-forest floor, placed around the traversable routes in metres.

The five vegetation bands follow drainage or water edges and avoid the two
new research outposts. Individual stones are intentionally below knee height.
The forest field-kit supplies larger tree islands with 22 m near/far LOD.
"""

from math import cos, sin, tau
from random import Random

from field_kit import fern, nysa_leaf
from natural_mesh import ridge
from nysa_understory import build as add_understory
from surfaces import ALLOY, BARK, FRAME, FROND, GRAVEL, LEAF, PUDDLE, WET_MUD


# Bands are outside the elevated corridor and the yard at the northeast wreck.
BANDS = (
    ((-19, 30), (22, 30), 46),
    ((-57, -30.5), (-29, -30.5), 34),
    ((52, -22), (52, 12), 38),
    ((-72, -27), (-72, 33), 58),
    ((36, 48), (63, 51), 32),
)


def puddle(mesh, x, z, rx, rz, seed):
    """Irregular planar pools sit above, and never replace, traversable ground."""
    rng = Random(seed)
    ring = []
    for i in range(14):
        a = tau * i / 14
        scale = rng.uniform(0.84, 1.15)
        ring.append((x + rx * scale * cos(a), 0.028, z + rz * scale * sin(a)))
    center = (x, 0.028, z)
    for a, b in zip(ring, ring[1:] + ring[:1]):
        mesh.triangle(PUDDLE, center, b, a)


def tuft(mesh, x, z, seed):
    rng = Random(seed)
    kind = seed % 4
    phase = rng.uniform(0, tau)
    length = rng.uniform(0.25, 0.48) if kind < 3 else rng.uniform(0.48, 0.8)
    for i in range(5 if kind < 3 else 7):
        a = phase + i * 2.399
        nysa_leaf(mesh, (x, 0.027, z), a, length * rng.uniform(.7, 1.2),
                  length * (0.09 if kind < 2 else 0.15), rng.uniform(0.42, 0.93),
                  seed + i, FROND if i % 3 == 0 else LEAF, False)


def fragments(mesh, x, z, seed):
    """Exposed buckled sheet with flange and fasteners, half-sunk into the soil."""
    rng = Random(seed)
    angle = rng.uniform(0, tau)
    dx, dz = cos(angle), sin(angle)
    px, pz = -dz, dx
    length, width = rng.uniform(0.50, 1.05), rng.uniform(0.25, 0.50)
    points = [
        (x - dx * length, 0.045, z - dz * length),
        (x - px * width - dx * 0.35 * length, 0.08, z - pz * width - dz * 0.35 * length),
        (x + dx * length, 0.22, z + dz * length),
        (x + px * width, 0.10, z + pz * width),
    ]
    mesh.quad(FRAME, *points)
    mesh.beam(ALLOY, points[0], points[2], 0.035, 0.035)
    for t in (0.25, 0.65):
        q = tuple(points[0][i] + (points[2][i] - points[0][i]) * t for i in range(3))
        mesh.lathe(ALLOY, q[0], q[1] + 0.015, q[2], [(0, 0.026), (0.015, 0.026)], 6)


def build(w):
    """Place repeatable low vegetation, rubble and puddles in Nysa's basin."""
    ground = w.core
    detail = w.detail
    rng = Random("nysa-basin-understory-2026-11-22")
    for band_index, (start, end, count) in enumerate(BANDS):
        for i in range(count):
            t = (i + rng.uniform(0.05, 0.95)) / count
            x = start[0] + (end[0] - start[0]) * t + rng.uniform(-0.9, 0.9)
            z = start[1] + (end[1] - start[1]) * t + rng.uniform(-0.9, 0.9)
            tuft(detail, x, z, band_index * 100 + i)
            if i % 6 == 0:
                fern(detail, x + 0.24, 0.025, z - 0.2, rng.uniform(.36, .62), rng, False)
            if i % 4 == 0:
                # A geometric pebble remains distinguishable at grazing angles.
                radius = rng.uniform(0.08, 0.20)
                ridge(detail, rng, "nysa", x + 0.25, 0.055, z + 0.3,
                      radius, radius * 0.55, GRAVEL)

    for i, (x, z, rx, rz) in enumerate((
        (-18, 28.4, 1.25, .52), (-8, 29.4, .72, .44),
        (5, 29.0, 1.12, .48), (17, 30.5, .84, .35),
        (-55, -28.9, 1.3, .53), (-42, -29.2, .9, .45),
        (50.7, -7, .65, 1.22), (-70.5, -10, .72, 1.15),
    )):
        # A slightly larger matte patch softens the transition into water.
        ground.box(WET_MUD, x, 0.006, z, rx * 2.4, 0.012, rz * 2.4)
        puddle(ground, x, z, rx, rz, i + 11)

    for i, (x, z) in enumerate(((-61, -29), (-34, -30), (-69, 12), (52, 10))):
        fragments(detail, x, z, 109 + i)
    add_understory(detail)
