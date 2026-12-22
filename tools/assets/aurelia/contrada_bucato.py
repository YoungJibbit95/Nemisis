"""Two separate street lines with forged iron eyes, laundry and festival pennants."""

from math import cos, pi, sin, tau

import numpy as np
from contrada_mesh import Model, X, Y, Z


def bucato():
    mesh = Model("bucato")
    for flags in (False, True):

        def wire(x, flags=flags):
            slack = 1 - (x / 3.78) ** 2
            y, z = (
                (0.24 - 0.49 * slack, 0.48 + 0.065 * slack)
                if flags
                else (-0.94 * slack, -0.48 + 0.034 * slack)
            )
            return np.array([x, y, z])

        mesh.cable(
            [wire(x) for x in np.linspace(-3.78, 3.78, 41)],
            0.014 if flags else 0.019,
            "iron" if flags else "oak",
            8,
        )
        for side in (-1, 1):
            p = wire(side * 3.78)
            plate = p + side * 0.225 * X
            mesh.board(plate, (0.102, 0.325, 0.182), "iron")
            for h in (-0.115, 0.115):
                mesh.turn(
                    plate + h * Y, -side * X, [(0.05, 0.029), (0.07, 0.021)], "brass", 6
                )
            mesh.turn(
                plate,
                -side * X,
                [(0.04, 0.061), (0.075, 0.048), (0.17, 0.023)],
                "iron",
                8,
            )
            mesh.cable(
                [
                    p + side * 0.065 * X + 0.078 * (cos(t) * X + sin(t) * Y)
                    for t in np.linspace(0, tau, 15)
                ],
                0.016,
                "iron",
                caps=False,
            )
            # Tight binding followed by a loose bow with hanging ends.
            mesh.cable(
                [
                    wire(side * (3.74 - 0.13 * t))
                    + 0.021 * (sin(10 * pi * t) * Y + cos(10 * pi * t) * Z)
                    for t in np.linspace(0, 1, 27)
                ],
                0.009,
                "ochre",
                4,
                ref=X,
            )
            knot = wire(3.63 * side)
            mesh.cable(
                [
                    knot
                    + 0.135 * sin(t) * X
                    + 0.065 * sin(2 * t) * Y
                    + 0.025 * cos(t) * Z
                    for t in np.linspace(0, tau, 23)
                ],
                0.011,
                "cotto",
                5,
                caps=False,
            )
            for s in (-1, 1):
                mesh.cable(
                    [
                        knot,
                        knot + 0.045 * s * X - 0.09 * Y,
                        knot + s * 0.034 * X - (0.2 + 0.034 * s) * Y + 0.045 * Z,
                    ],
                    0.012,
                    "cotto",
                    5,
                )

        if flags:
            for i in range(14):
                middle = -3.19 + i * 0.49

                def flag(u, v, middle=middle, i=i):
                    x = middle + 0.41 * (u - 0.5) * (1 - 0.961 * v)
                    return (
                        wire(x)
                        + (0.048 * v + 0.05 * v * sin(i)) * X
                        - v * (0.48 + 0.056 * cos(i)) * Y
                        + (0.15 * v + 0.051 * v * sin(5 * u + i + 3 * v)) * Z
                    )

                mesh.cloth(
                    flag, ("azure", "ochre", "damask", "linen", "damask")[i % 5], 4, 4
                )
            continue

        pieces = [
            (-2.87, 0.91, 0.92, "azure"),
            (-1.61, 1.31, 1.32, "linen"),
            (-0.34, 0.93, 1.4, "damask"),
            (0.94, 1.24, 1.22, "linen"),
            (2.12, 0.62, 0.94, "azure"),
            (2.94, 0.65, 0.68, "linen"),
        ]
        for i, (middle, width, length, dye) in enumerate(pieces):

            def sheet(u, v, middle=middle, i=i, width=width, length=length):
                x = middle + width * (u - 0.5)
                fold = sin(21 * u + i + 2 * v) + 0.51 * sin(32 * u - i + v)
                wave = sin(7 * u + v * 5 + i)
                hem = 1 - 0.075 * wave - 0.019 * fold
                # A rent running up from a hem and a deep missing corner.
                if i == 3:
                    hem -= 0.39 * max(0, 1 - abs(u - 0.73) * 11) + 0.34 * max(
                        0, 1 - u * 5
                    )
                if i == 2:
                    hem -= 0.33 * max(0, 1 - abs(u - 0.5) * 5)
                height = v * length * (1 + (hem - 1) * v * v)
                billow = (
                    0.16 * sin(pi * v)
                    + 0.18 * v
                    + 0.079 * fold * sin(v * 1.78)
                    + 0.095 * v * wave
                )
                return wire(x) + 0.128 * v * v * X - height * Y + billow * Z

            mesh.cloth(sheet, dye, 20, 8)
            for offset in (-0.425, 0.425):
                peg = wire(middle + offset * width)
                for side in (-1, 1):
                    mesh.beam(
                        peg + 0.057 * Y + 0.04 * side * Z,
                        peg - 0.106 * Y + 0.011 * side * Z,
                        0.034,
                        0.022,
                        "ochre",
                    )
                mesh.turn(
                    peg - 0.013 * Y, X, [(-0.026, 0.018), (0.026, 0.018)], "iron", 7
                )
    return mesh
