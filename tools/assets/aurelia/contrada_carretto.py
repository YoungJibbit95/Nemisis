"""An abandoned citrus seller's handcart with turned hubs and a broken side."""

import random
from math import cos, pi, sin, tau

import numpy as np
from contrada_mesh import Model, X, Y, Z


def wheel(mesh, center, side):
    axis = Z * side

    def rim(radius, width, depth, slot, offset=0):
        a, b = offset - depth / 2, offset + depth / 2
        r = radius - width
        mesh.turn(
            center,
            axis,
            [(a, r), (a, radius), (b, radius), (b, r), (a, r)],
            slot,
            40,
            False,
        )

    rim(0.482, 0.058, 0.068, "cotto")
    rim(0.495, 0.014, 0.078, "iron")
    rim(0.464, 0.011, 0.006, "ochre", 0.034)
    rim(0.431, 0.012, 0.055, "oak")
    mesh.turn(
        center,
        axis,
        [
            (-0.095, 0.084),
            (-0.07, 0.102),
            (-0.055, 0.107),
            (0.046, 0.107),
            (0.074, 0.094),
            (0.088, 0.064),
        ],
        "pine",
    )
    mesh.turn(center, axis, [(0.046, 0.108), (0.064, 0.108), (0.076, 0.097)], "iron")
    mesh.turn(
        center, axis, [(0.074, 0.074), (0.094, 0.071), (0.107, 0.047)], "brass", 10
    )
    mesh.turn(center, axis, [(0.104, 0.036), (0.121, 0.034)], "iron", 6)
    for i in range(12):
        t = tau * i / 12
        spoke = cos(t) * X + sin(t) * Y
        mesh.turn(
            center,
            spoke,
            [
                (0.084, 0.028),
                (0.156, 0.021),
                (0.19, 0.012),
                (0.225, 0.018),
                (0.36, 0.014),
                (0.427, 0.026),
            ],
            "verde",
            7,
        )
        mesh.turn(
            center, spoke, [(0.142, 0.022), (0.16, 0.024), (0.169, 0.019)], "ochre", 7
        )
        mesh.turn(
            center + 0.449 * spoke, axis, [(0.031, 0.011), (0.044, 0.009)], "brass", 6
        )
        # Iron braces form an open scalloped star just inside the rim.
        mesh.cable(
            [
                center
                + (0.306 + 0.08 * sin(pi * u))
                * (cos(t + u * tau / 12) * X + sin(t + u * tau / 12) * Y)
                for u in np.linspace(0, 1, 7)
            ],
            0.009,
            "iron",
            4,
            caps=False,
        )


def shattered(mesh, z, y, x0, x1):
    """Split end follows the grain. Cut faces expose bare pine."""
    dz = 0.019
    ys = np.linspace(-0.063, 0.063, 10)
    cuts = [-0.016, 0.104, 0.012, 0.068, -0.044, -0.08, 0.106, -0.027, 0.007, 0.13]
    base = np.array([x0, y, z])
    tip = np.array([x1, y, z])
    left = [base + h * Y for h in ys]
    right = [tip + h * Y + dx * X for h, dx in zip(ys, cuts)]
    forward = x1 > x0
    for side in (-1, 1):
        mesh.patch(
            np.stack([left, right], axis=1) + side * dz * Z,
            "verde",
            reverse=forward != (side > 0),
        )
    mesh.quad(
        [left[-1] + dz * Z, right[-1] + dz * Z, right[-1] - dz * Z, left[-1] - dz * Z][
            :: 1 if forward else -1
        ],
        "pine",
    )
    mesh.quad(
        [left[0] - dz * Z, right[0] - dz * Z, right[0] + dz * Z, left[0] + dz * Z][
            :: 1 if forward else -1
        ],
        "oak",
    )
    mesh.patch(
        np.stack([right, right], axis=1) + np.array([-dz * Z, dz * Z]),
        "pine",
        reverse=forward,
    )


def jug(mesh, p, scale, handles=X):
    def profile(rows, slot):
        mesh.turn(p, Y, [(h * scale, r * scale) for h, r in rows], slot, 20)

    profile(
        [
            (0, 0.118),
            (0.042, 0.134),
            (0.086, 0.126),
            (0.263, 0.203),
            (0.428, 0.218),
            (0.5, 0.2),
            (0.568, 0.139),
            (0.6, 0.089),
            (0.697, 0.078),
            (0.701, 0.098),
            (0.729, 0.097),
        ],
        "cotto",
    )
    profile([(0.73, 0.071), (0.733, 0.07)], "coal")
    for h, r in ((0.365, 0.218), (0.425, 0.222), (0.522, 0.19), (0.708, 0.10)):
        profile([(h, r), (h + 0.017, r - 0.004)], "ochre")
    for side in (-1, 1):
        mesh.cable(
            [
                p
                + scale
                * (
                    side * (0.064 + 0.19 * sin(t) * 0.77 + 0.124 * t / pi) * handles
                    + (0.581 + 0.081 * cos(t)) * Y
                )
                for t in np.linspace(0, pi, 13)
            ],
            0.023 * scale,
            "cotto",
            ref=np.cross(handles, Y),
        )


def carretto():
    mesh = Model("carretto")
    rng = random.Random(301)
    axle = np.array([-0.14, 0.495, 0])
    mesh.turn(axle, Z, [(-0.64, 0.052), (0.64, 0.052)], "iron", 10)
    for side in (-1, 1):
        wheel(mesh, axle + 0.634 * side * Z, side)
        z = side * 0.355
        mesh.beam(
            np.array([-0.99, 0.577, z]), np.array([0.97, 0.577, z]), 0.139, 0.093, "oak"
        )
        mesh.beam(
            np.array([0.67, 0.565, z]), np.array([1.98, 0.844, z]), 0.082, 0.071, "pine"
        )
        mesh.turn(
            np.array([1.76, 0.797, z]),
            np.array([cos(0.21), sin(0.21), 0]),
            [
                (0, 0.052),
                (0.031, 0.057),
                (0.06, 0.046),
                (0.247, 0.043),
                (0.277, 0.055),
                (0.293, 0.043),
            ],
            "oak",
            9,
        )
        mesh.board((0.761, 0.261, z), (0.096, 0.522, 0.086), "verde")
        mesh.board((0.761, 0.043, z), (0.103, 0.086, 0.093), "iron")
        mesh.beam(
            np.array([0.446, 0.545, z]), np.array([0.741, 0.199, z]), 0.046, 0.05, "oak"
        )

        z = side * 0.497
        for row in range(3):
            y = 0.761 + 0.149 * row
            if row and side > 0:
                shattered(mesh, z, y, -0.985, 0.49 - 0.21 * row)
                shattered(mesh, z, y, 0.985, 0.651 + 0.058 * row)
            else:
                mesh.board(
                    (0, y, z), (1.98, 0.126, 0.039), ("pine", "verde", "verde")[row]
                )
            mesh.board(
                (0.947 * side, y, 0),
                (0.911, 0.126, 0.042),
                "verde" if row else "pine",
                True,
            )
        mesh.board((-0.947 * side, 1.128, 0), (1.025, 0.024, 0.06), "ochre", True)
        for x in (-0.908, -0.39, 0.908):
            mesh.board((x, 0.869, side * 0.463), (0.061, 0.55, 0.055), "oak")
            mesh.board((x, 0.877, side * 0.522), (0.044, 0.524, 0.014), "iron")
            for y in (0.726, 0.915, 1.06):
                mesh.turn(
                    np.array([x, y, 0.527 * side]),
                    side * Z,
                    [(0, 0.018), (0.013, 0.015)],
                    "brass",
                    6,
                )
    for i in range(8):
        mesh.board(
            (0, 0.667, (i - 3.5) * 0.123), (2, 0.048, 0.12), "pine" if i % 2 else "oak"
        )

    # Cloth spills over the rear rail and trails just clear of the wheel.
    def cloth(u, v):
        x = -0.69 + 0.452 * (u - 0.5) + 0.019 * sin(6 * v + u)
        y = (
            1.157
            - 0.62 * v * v
            + 0.053 * sin(14 * u + 2 * v) * v
            - 0.246 * max(0, 1 - v * 6) ** 2
        )
        z = 0.29 + 0.404 * (1 - (1 - v) ** 6) + 0.026 * v * sin(18 * u + v) + 0.02 * v
        return np.array([x, y, z])

    mesh.cloth(cloth, "sail", 18, 12)
    jug(mesh, np.array([-0.68, 0.691, -0.19]), 1.13)
    jug(mesh, np.array([-0.215, 0.691, -0.131]), 0.91, Z)
    jug(mesh, np.array([-0.064, 0.691, 0.247]), 0.75)
    for x in (0.184, 0.84):
        mesh.board((x, 0.786, 0.01), (0.743, 0.19, 0.031), "pine", True)
    for z in (-0.354, 0.374):
        for y in (0.741, 0.842):
            mesh.board((0.51, y, z), (0.656, 0.079, 0.031), "oak")

    def orange(x, y, z):
        size = rng.uniform(0.069, 0.082)
        first = len(mesh.positions)
        mesh.fruit(
            (x, y, z),
            (size, size * 0.955, size),
            "orange",
            rng.random(),
            rng.random(),
            8,
            5,
        )
        if rng.random() < 0.31:
            mesh.leaf((x, y + 0.86 * size, z), 0.102, rng.random() * tau, "leaf")
        if y == 0:
            low = min(p[1] for p in mesh.positions[first:])
            mesh.positions[first:] = np.asarray(mesh.positions[first:]) - low * Y

    for k in range(3):
        for j in range(4 - k):
            for i in range(4 - k):
                orange(
                    0.273 + 0.151 * i + 0.077 * k,
                    0.767 + 0.125 * k,
                    -0.243 + 0.153 * j + 0.077 * k,
                )
    for x, z in (
        (0.54, 0.687),
        (0.704, 0.696),
        (0.69, 0.876),
        (0.93, 0.73),
        (0.557, 1.104),
        (0.947, 0.968),
        (1.365, 0.788),
        (1.074, 0.64),
        (0.296, 1.024),
    ):
        orange(x, 0, z)
    for x, z, angle in (
        (0.206, 1.18, 0.18),
        (1.12, 1.069, -0.46),
        (0.734, 0.458, -0.39),
    ):
        mesh.beam(
            np.array([x, 0.022, z]),
            np.array([x + 0.38 * cos(angle), 0.022, z + 0.38 * sin(angle)]),
            0.039,
            0.077,
            "verde" if x > 0.4 else "pine",
        )
    return mesh
