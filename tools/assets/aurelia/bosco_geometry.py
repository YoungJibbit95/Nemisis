"""Deterministic branch paths and leaf geometry for six Aurelia planting forms."""

import numpy as np
from arboreto_crowns import UP, unit

TURN = np.pi * (3 - np.sqrt(5))


def radial(angle):
    return np.stack((np.cos(angle), np.zeros_like(angle), np.sin(angle)), axis=-1)


def along(path, t):
    """Sample exact points along emitted wood, including segment endpoints."""
    u = np.asarray(t) * (len(path) - 1)
    i = np.minimum(u.astype(int), len(path) - 2)
    return path[i] + (path[i + 1] - path[i]) * (u - i)[..., None]


class Plant:
    def __init__(self, plant):
        self.species = plant["species"]
        self.rng = np.random.default_rng(plant["seed"])
        self.blocks = []
        self.hedge_blades = []
        self.indices = []
        self.count = 0
        self.leaves = 0

    def append(self, p, n, uv, t):
        self.blocks.append(np.concatenate((p, n, uv), axis=-1).reshape(-1, 8))
        self.indices.append(self.count + np.asarray(t).reshape(-1, 3))
        self.count += len(self.blocks[-1])

    def wood(self, path, radius, tip, sides=5, flute=0.0):
        """Tapered sweep with a shared seam and a continuous frame along bends."""
        path = np.asarray(path)
        l = len(path)
        axis = unit(np.gradient(path, axis=0))
        left = unit(np.cross(axis[0], [0.655, 0.12, 0.87]))
        angles = np.linspace(0, 2 * np.pi, sides + 1)
        rings = []
        for d in axis:
            right = unit(np.cross(d, left))
            left = np.cross(right, d)
            rings.append(
                np.cos(angles[:, None]) * left + np.sin(angles[:, None]) * right
            )
        n = np.stack(rings)
        t = np.linspace(0, 1, l)
        radii = tip + (radius - tip) * (1 - t) ** 1.15
        profile = 1 + flute * np.cos(angles * 5 + 0.42) * (
            0.1 + np.exp(-7 * t[:, None])
        )
        p = path[:, None, :] + n * (radii[:, None] * profile)[:, :, None]
        # Roots sit on the ground, even for leaning stems and exposed buttresses.
        if path[0, 1] == 0:
            p[0, :, 1] = 0
        p[:, :, 1] = np.maximum(p[:, :, 1], 0)
        length = np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))
        v = np.r_[0.0, length] / np.clip(radius * 13, 0.68, 2.4)
        width = np.clip(2.4 * radius, 0.08, 0.68)
        uv = np.stack(
            np.meshgrid(np.linspace(0.03, 0.03 + width, sides + 1), v), axis=-1
        )
        i = (np.arange(l - 1)[:, None] * (sides + 1) + np.arange(sides)).ravel()
        j = i + sides + 1
        if self.species in ("oleandro", "ginestra"):
            # Standalone strips for mature bark and green lateral shoots.
            u = 0.05 if path[0, 1] == 0 else 0.43
            uv[:, :, 0] = np.linspace(u, u + 0.22, sides + 1)
        self.append(p, n, uv, np.column_stack((i, i + 1, j, j, i + 1, j + 1)))
        return path

    def blades(self, start, end, across, width, normal, swatch):
        # Four-vertex leaves share the established arboretum diamond UV layout.
        k = len(start)
        pos = 0.53 * start + 0.47 * end
        w = across * np.asarray(width)[..., None]
        points = np.stack((start, pos + w, end, pos - w), axis=1)
        normals = unit(
            normal[:, None, :]
            + np.array([-0.12, 0.31, 0.15, -0.31])[None, :, None] * across[:, None, :]
        )
        uv = np.broadcast_to(
            [[0.875, 0.1], [0.777, 0.43], [0.875, 0.88], [0.973, 0.47]], (k, 4, 2)
        ).copy()
        uv[:, :, 1] = (uv[:, :, 1] + swatch[:, None]) / 8
        self.append(
            points,
            normals,
            uv,
            np.arange(k)[:, None] * 4 + np.array([[0, 1, 2, 0, 2, 3]]),
        )
        self.leaves += k

    def spray(self, center, size, count, shape, lean, wide=0.2):
        """Recessed irregular inner foliage and outward-growing leaf clusters."""
        random = self.rng
        radii = size * np.array(shape)
        a = np.arange(6) * np.pi / 3
        ring = radial(a)
        ring[:, 1] = random.uniform(-0.17, 0.17, 6)
        inner = np.vstack((ring, UP, -UP))
        i = np.arange(6)
        j = (i + 1) % 6
        uv = np.column_stack(
            (0.875 + 0.087 * inner[:, 0], (0.55 + 0.3 * inner[:, 1]) / 8)
        )
        self.append(
            center + inner * radii * 0.46,
            unit(inner + 0.51 * UP),
            uv,
            np.column_stack((i, np.full(6, 6), j, j, np.full(6, 7), i)),
        )
        direction = unit(random.standard_normal((count, 3)) + lean)
        start = center + direction * radii * random.uniform(0.075, 0.21, (count, 1))
        end = center + direction * radii * random.uniform(0.69, 1.14, (count, 1))
        across = unit(np.cross(end - start, random.standard_normal((count, 3))))
        shading = unit(direction + 0.83 * UP + 0.23 * across)
        swatch = (random.integers(0, 5, count) + (direction[:, 1] > 0)).clip(0, 5)
        widths = size * wide * random.uniform(0.54, 1.15, count)
        if self.species in ("lauro", "biancospino"):
            from bosco_hedge import hedge_leaves

            hedge_leaves(self, start, end, across, widths, shading, swatch)
            return
        self.blades(
            start,
            end,
            across,
            widths,
            shading,
            swatch,
        )

    def fronds(self, path, count, length, width, rise, angle):
        rng = self.rng
        t = np.linspace(0.03, 0.995, count)
        root = along(path, t)
        direction = radial(np.arange(count) * TURN + angle)
        tangent = unit(np.cross(direction, UP))
        out = unit(direction + UP * (rise + rng.uniform(-0.29, 0.29, (count, 1))))
        reach = length * rng.uniform(0.68, 1.15, count) * (1 - 0.32 * t)
        tip = root + out * reach[:, None]
        side = unit(
            tangent + rng.uniform(-0.48, 0.48, (count, 1)) * np.cross(out, tangent)
        )
        self.blades(
            root,
            tip,
            side,
            reach * width,
            unit(direction + UP * 0.84),
            rng.integers(1, 6, count),
        )

    def flower(self, center, radius, angle):
        d = unit(radial(angle) + UP * self.rng.uniform(0.31, 1.38))
        a = unit(np.cross(d, UP))
        b = np.cross(d, a)
        f = np.arange(5)[:, None] * (2 * np.pi / 5) + angle
        petals = a * np.cos(f) + b * np.sin(f)
        end = center + (petals + d * 0.54) * radius
        self.blades(
            np.tile(center, (5, 1)),
            end,
            np.cross(d, petals),
            radius * 0.49,
            unit(d - 0.39 * petals),
            self.rng.integers(6, 8, 5),
        )

    def finish(self, size):
        v = np.vstack(self.blocks)
        p = v[:, :3]
        if np.min(p[:, 1]) < -0.00001:
            raise ValueError(f"{self.species} extends below grade: {p[:, 1].min()}")
        # Keep the trunk axis at the footprint center while balancing crown asymmetry.
        if self.species in ("salice", "pioppo"):
            for axis in (0, 2):
                off = 0.5 * (p[:, axis].min() + p[:, axis].max())
                p[:, axis] -= off * np.clip(p[:, 1] / 1.8, 0, 1)
        scale = np.array(size) / np.ptp(p, axis=0)
        p *= scale
        v[:, 3:6] = unit(v[:, 3:6] / scale)
        if self.hedge_blades:
            from bosco_hedge import dress_hedge

            dress_hedge(v, self.hedge_blades, self.rng)
        return v, np.vstack(self.indices), self.leaves


def salice(m):
    """A pollarded, fluted trunk with radiating arms and tapered, trailing sprays."""
    rng = m.rng
    trunk = m.wood(
        [
            [0, 0, 0],
            [0.02, 0.16, 0],
            [0.04, 0.47, 0.02],
            [0.13, 0.91, 0.05],
            [0.16, 1.28, 0.10],
            [0.07, 1.65, 0.14],
            [-0.07, 2.04, 0.12],
            [-0.11, 2.43, 0.04],
            [-0.08, 2.89, 0],
        ],
        0.60,
        0.31,
        19,
        0.32,
    )
    for i in range(8):
        d = radial(TURN * i)
        m.wood(
            [d * rng.uniform(0.72, 0.99), d * 0.48 + 0.20 * UP, along(trunk, 0.43)],
            0.13,
            0.19,
            7,
        )
    for i in range(9):
        a = TURN * i
        d = radial(a)
        side = np.cross(d, UP)
        root = along(trunk, 0.74 + 0.26 * i / 8)
        reach = rng.uniform(1.38, 1.9)
        elbow = d * reach + UP * rng.uniform(4.03, 4.78)
        arm = m.wood(
            [
                root,
                root + d * 0.58 + UP * 0.31,
                elbow - 0.57 * d - 0.79 * UP + side * 0.30,
                elbow,
                elbow + d * 0.42 + UP * 0.61,
            ],
            0.24,
            0.046,
            8,
        )
        for j in range(4):
            start = along(arm, 0.59 + 0.41 * j / 3)
            out = radial(a + rng.uniform(-0.31, 0.31))
            head = out * rng.uniform(2.69, 3.39) + UP * rng.uniform(5.05, 5.86)
            if j == 3:
                head = out * rng.uniform(0.63, 1.64) + UP * rng.uniform(6.11, 6.83)
            arc = m.wood(
                [
                    start,
                    0.6 * start + 0.4 * head + UP * 0.47 + side * 0.12,
                    head + UP * 0.19 - d * 0.24,
                    head,
                ],
                0.065,
                0.017,
                5,
            )
            m.spray(arc[-2], 0.80, 76, [1, 0.72, 0.92], 0.26 * UP, 0.18)
            for k in range(3):
                origin = along(arc, 0.63 + 0.37 * k / 2)
                drop = rng.uniform(2.23, 4.42) if j != 3 else rng.uniform(1.0, 2.36)
                t = np.linspace(0, 1, 6)[:, None]
                # Gravity bends each young twig down after an initial outward sweep.
                path = (
                    origin
                    + d * (1 - np.exp(-6 * t)) * 0.34
                    + side * (k - 1) * 0.54 * t**0.68
                    - UP * drop * t**1.43
                )
                path += side * np.sin(8 * t + i) * t * 0.11
                m.wood(path, 0.017, 0.003, 3)
                m.fronds(path, 48, 0.46, 0.119, -1.69, a + k)


def pioppo(m):
    rng = m.rng
    t = np.linspace(0, 1, 24)
    p = np.column_stack((np.sin(t * 7) * 0.09, t * 9.58, np.sin(t * 6) * 0.073))
    trunk = m.wood(p, 0.36, 0.027, 14, 0.32)
    for i in range(43):
        f = 0.16 + 0.82 * i / 42
        start = along(trunk, f)
        d = radial(i * TURN)
        extent = (0.91 + 0.29 * np.sin(f * 3.1)) * (1 - 0.83 * f**5)
        top = (
            start
            + d * extent * rng.uniform(0.72, 1.05)
            + UP * rng.uniform(1.31, 1.99) * (1 - 0.89 * f**6)
        )
        arm = m.wood(
            [
                start,
                start + d * 0.36 * extent + UP * 0.23,
                0.5 * (top + start) + d * 0.24 * extent,
                top,
            ],
            0.071 * (1 - 0.62 * f),
            0.009,
            5,
        )
        for j in range(3):
            root = along(arm, 0.53 + 0.47 * j / 2)
            v = radial(i * TURN + (j - 1) * 0.81)
            end = root + v * 0.28 * extent + UP * rng.uniform(0.28, 0.62)
            m.wood([root, end], 0.019, 0.005, 3)
            m.spray(
                end,
                rng.uniform(0.36, 0.54),
                67,
                [1, 1.66, 1],
                0.68 * UP + 0.28 * d,
                0.268,
            )


def flowers(m):
    """Arching primary stems and rising laterals with attached blooms."""
    from bosco_shrubs import blossom, foliage

    pink = m.species == "oleandro"
    rng = m.rng
    for i in range(23 if pink else 25):
        a = i * TURN + rng.uniform(-0.15, 0.15)
        d = radial(a)
        side = np.cross(d, UP)
        width = rng.uniform(0.08, 0.72)
        start = d * width * 0.2
        height = ((1.30 if pink else 0.96) - width**2 * 0.65) * rng.uniform(0.86, 1.1)
        # Oleander branches carry the broad outer sprays. Keep broom
        # canes closer together at the foot before they fan out.
        t = np.linspace(0, 1, 5)[:, None]
        bend = np.sin(np.pi * t)
        sway = rng.uniform(-0.10, 0.10)
        spread = t + (0.038 if pink else -0.070) * bend
        rise = t + (0.10 if pink else 0.03) * bend
        path = start + d * width * 0.8 * spread + UP * height * rise
        path += side * (sway * bend + 0.029 * np.sin(2 * np.pi * t + a) * t)
        stem = m.wood(path, 0.018 if pink else 0.013, 0.004, 4)
        foliage(m, stem, 24 if pink else 29, 0.225 if pink else 0.114, a, along)
        for j in range(4):
            base = along(stem, 0.32 + 0.62 * j / 3)
            angle = a + j * TURN + rng.uniform(-0.21, 0.21)
            direction = radial(angle)
            length = rng.uniform(0.116, 0.235) if pink else rng.uniform(0.084, 0.207)
            end = base + direction * length + UP * rng.uniform(0.145, 0.268)
            lateral = side * rng.uniform(-0.023, 0.023)
            segments = [base, end]
            if pink or j == 0:
                bow = direction * (0.018 if pink else 0.044)
                segments.insert(1, (base + end) * 0.5 + bow + lateral)
            branch = m.wood(segments, 0.008 if pink else 0.005, 0.002, 3)
            foliage(
                m, branch, 39 if pink else 18, 0.213 if pink else 0.120, angle, along
            )
            if pink and j < 2:
                continue
            for k in range(3):
                yaw = angle + TURN * k
                if pink:
                    center = end + radial(yaw) * 0.059 + UP * rng.uniform(0.097, 0.156)
                    m.wood([end, center], 0.003, 0.0015, 3)
                else:
                    center = along(branch, 0.50 + 0.25 * k)
                radius = (0.059 if pink else 0.037) * rng.uniform(0.83, 1.15)
                blossom(m, center, yaw, radius)


def hedge(m):
    rng = m.rng
    white = m.species == "biancospino"
    for i, x in enumerate(np.linspace(-1.41, 1.41, 9)):
        for side in (-1, 1):
            root = np.array([x + 0.081 * np.sin(i * 1.52 + side), 0.0, 0.086 * side])
            height = 1.56 + 0.105 * np.cos(i * 1.27) + rng.uniform(-0.075, 0.075)
            leading = root + UP * height + [rng.uniform(-0.11, 0.11), 0.0, side * 0.082]
            stem = m.wood(
                [
                    root,
                    root + UP * 0.41 + [0.075, 0, 0.023 * side],
                    (root + leading) * 0.61 - [x * 0.22, 0, 0],
                    leading,
                ],
                0.029,
                0.009,
                5,
            )
            # Low spurs screen the paired stems and soften joints between sections.
            basal = np.array(
                [x + 0.072 * side, 0.233 + 0.019 * np.sin(i * 2), side * 0.216]
            )
            m.wood([along(stem, 0.115), basal], 0.014, 0.005, 4)
            m.spray(
                basal,
                0.254,
                51,
                [1, 0.71, 0.83],
                UP * 0.23 + [0, 0, side * 0.26],
                0.215,
            )
            for j in range(6):
                origin = along(stem, j / 5 * 0.94)
                end = np.array(
                    [
                        x + rng.uniform(-0.084, 0.084),
                        0.432 + (height - 0.342) * j / 5,
                        side * rng.uniform(0.18, 0.29),
                    ]
                )
                m.wood([origin, end], 0.014, 0.005, 4)
                size = rng.uniform(0.349, 0.405)
                m.spray(
                    end,
                    size,
                    68,
                    [1, 0.93, 0.89],
                    UP * 0.34 + [0, 0, side * 0.37],
                    0.223,
                )
                if white and rng.random() < 0.66:
                    center = end + [0.06, 0.105, side * 0.306]
                    m.wood([end, center], 0.006, 0.002, 3)
                    for k in range(4):
                        tip = center + radial(TURN * k) * 0.038 + UP * 0.02 * k
                        m.wood([center, tip], 0.002, 0.001, 3)
                        m.flower(tip, 0.036, side * np.pi * 0.5 + TURN * k * 0.5)


def geometry(plant):
    m = Plant(plant)
    {
        "salice": salice,
        "pioppo": pioppo,
        "oleandro": flowers,
        "ginestra": flowers,
        "lauro": hedge,
        "biancospino": hedge,
    }[m.species](m)
    return m.finish(plant["dimensions_m"])
