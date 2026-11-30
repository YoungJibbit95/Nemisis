"""Forested slopes tie the distant colony blocks to the floor of the basin."""

from math import cos, sin, tau
from random import Random

from nysa_leaf_sprays import spray
from surfaces import CANOPY, FOREST_STAND


def rim(angle):
    return 1 / max(abs(cos(angle)) / 79.5, abs(sin(angle)) / 64)


def elevation(angle, offset):
    swell = 1.5 * sin(3 * angle + 0.4) + 1.1 * cos(5 * angle)
    stations = (
        (0, -3.5),
        (7, 0.4),
        (16, 2.2 + swell * 0.55),
        (25, 4.6 + swell),
        (39, 7.2 + swell),
        (55, 8 + swell),
    )
    for (a, y0), (b, y1) in zip(stations, stations[1:]):
        if offset <= b:
            return y0 + (y1 - y0) * (offset - a) / (b - a)
    return stations[-1][1]


def build(mesh):
    rings = []
    segments = 128
    for offset in (0, 7, 16, 25, 39, 55):
        ring = []
        for i in range(segments):
            angle = tau * i / segments
            distance = rim(angle) + offset
            ring.append(
                (distance * cos(angle), elevation(angle, offset), distance * sin(angle))
            )
        rings.append(ring)
    for inner, outer in zip(rings, rings[1:]):
        for i in range(segments):
            j = (i + 1) % segments
            face = (inner[i], inner[j], outer[j], outer[i])
            mesh.quad(
                CANOPY,
                *face,
                [(p[0] / 7 + p[1] / 18, p[2] / 7 - p[1] / 18) for p in face]
            )
    rng = Random(96621)
    # Foliage extends down into the slope at each placement. Front and back
    # ranks have different headings and scales, giving parallax from the rim.
    for belt, count in enumerate((63, 79)):
        for i in range(count):
            angle = tau * (i + rng.uniform(-0.34, 0.34)) / count
            offset = rng.uniform(8, 14) + belt * 17
            distance = rim(angle) + offset
            height = rng.uniform(6.2, 11.3) + belt * 2.4
            width = height * rng.uniform(0.81, 1.23) * (-1 if i % 3 == 0 else 1)
            base = (
                distance * cos(angle),
                elevation(angle, offset) - 0.45,
                distance * sin(angle),
            )
            spray(
                mesh,
                base,
                angle + rng.uniform(-0.44, 0.44),
                width,
                height,
                rng.uniform(0.18, 1.02),
                18,
                FOREST_STAND,
            )
