"""Recovered orbital engine at the east end of the Nysa rain garden, in metres."""

from math import cos, sin, tau
from dressing import pipe
from surfaces import ALLOY, COPPER, FRAME, HULL, SIGNAL, WARM_LENS


def wreck(w):
    mesh = w.core

    # The axis sinks into the mud toward the rear. Omitted sectors expose the
    # stator and intentionally leave a broken edge around the hot front.
    def point(z, r, spoke):
        a = tau * spoke / 20
        return (43 + r * cos(a), 1.02 - 0.11 * z + r * sin(a), 29 + z)

    for i in range(20):
        if i not in (3, 4, 5, 6):
            lip = -1.76 + 0.2 * sin(i * 1.7)
            for a, b, ra, rb in (
                (lip, -0.9, 1.03, 1.23),
                (-0.9, 0.78, 1.23, 1.12),
                (0.78, 1.52, 1.12, 0.78),
            ):
                mesh.quad(
                    HULL if i % 5 else SIGNAL,
                    point(a, ra, i),
                    point(b, rb, i),
                    point(b, rb, i + 1),
                    point(a, ra, i + 1),
                )
        for z in (-1.12, 0.16, 1.04):
            if i in (4, 5) and z < 0:
                continue
            pipe(
                mesh,
                ALLOY,
                point(z, 1.24 if z < 1 else 1.05, i),
                point(z, 1.24 if z < 1 else 1.05, i + 1),
                0.053,
                7,
            )
        mesh.quad(
            ALLOY,
            point(-1.14, 0.24, i),
            point(-1.08, 0.85, i + 0.62),
            point(-0.97, 0.87, i + 1.25),
            point(-1.07, 0.24, i + 0.84),
        )
        if i % 3 == 0:
            pipe(
                mesh, COPPER, point(-0.85, 0.86, i), point(1.22, 0.64, i + 1), 0.072, 8
            )
            pipe(
                mesh,
                WARM_LENS,
                point(-1.23, 0.59, i),
                point(-1.23, 0.59, i + 0.66),
                0.038,
                8,
            )
    pipe(mesh, FRAME, point(-1.28, 0, 0), point(0.92, 0, 0), 0.26, 16)
    w.collider("rain_garden_nacelle", HULL, 43, 0.96, 29, 2.18, 1.92, 3.14, "cover")
    return (43.05, 1.32, 27.55, 5.8, 1.0, 0.30, 0.063, 20.0)
