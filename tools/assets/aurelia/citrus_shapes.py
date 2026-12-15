"""Static market models, authored in metres with Y up."""

import itertools
import math
import random

from citrus_material import uv_slot


def cross(u, v):
    return (
        u[1] * v[2] - u[2] * v[1],
        u[2] * v[0] - u[0] * v[2],
        u[0] * v[1] - u[1] * v[0],
    )


def unit(v):
    length = math.hypot(*v)
    return tuple(a / length for a in v)


def delta(u, v):
    return tuple(a - b for a, b in zip(u, v))


class Mesh:
    def __init__(self):
        self.positions = []
        self.normals = []
        self.uv = []
        self.indices = []

    def vertex(self, point, normal, slot, u, v):
        self.positions.append(point)
        self.normals.append(normal)
        self.uv.append(uv_slot(slot, u, v))
        return len(self.positions) - 1

    def tri(self, a, b, c):
        p, q, r = (self.positions[i] for i in (a, b, c))
        plane = cross(delta(q, p), delta(r, p))
        if math.hypot(*plane) < 1e-10:
            return
        normal = tuple(sum(self.normals[i][k] for i in (a, b, c)) for k in range(3))
        if sum(u * v for u, v in zip(plane, normal)) < 0:
            b, c = c, b
        self.indices.extend((a, b, c))

    def quad(self, points, slot):
        normal = unit(cross(delta(points[1], points[0]), delta(points[2], points[0])))
        q = [
            self.vertex(p, normal, slot, u, v)
            for p, (u, v) in zip(points, ((0, 0), (1, 0), (1, 1), (0, 1)))
        ]
        self.tri(*q[:3])
        self.tri(q[0], q[2], q[3])

    def skin(self, rows):
        for first, second in itertools.pairwise(rows):
            for a, b, c, d in zip(first, first[1:], second, second[1:]):
                self.tri(a, b, c)
                self.tri(c, b, d)

    def board(self, centre, scale, slot, along_z=False):
        # A small bevel softens the crate edges. Grain follows each slat.
        length, height, depth = [v / 2 for v in scale]
        b = min(0.0035, depth * 0.21, height * 0.21)
        face = (
            (-height + b, -depth),
            (height - b, -depth),
            (height, -depth + b),
            (height, depth - b),
            (height - b, depth),
            (-height + b, depth),
            (-height, depth - b),
            (-height, -depth + b),
        )
        x, y, z = centre

        def end(u, v, w):
            return (x + w, y + v, z - u) if along_z else (x + u, y + v, z + w)

        for i in range(len(face)):
            v0, w0 = face[i]
            v1, w1 = face[(i + 1) % len(face)]
            self.quad(
                (
                    end(-length, v1, w1),
                    end(length, v1, w1),
                    end(length, v0, w0),
                    end(-length, v0, w0),
                ),
                slot,
            )
        for side in (-1, 1):
            order = range(len(face)) if side > 0 else range(len(face) - 1, -1, -1)
            points = [end(side * length, *face[i]) for i in order]
            normal = unit(
                cross(delta(points[1], points[0]), delta(points[2], points[0]))
            )
            indices = [
                self.vertex(
                    p, normal, slot, v / height * 0.5 + 0.5, w / depth * 0.5 + 0.5
                )
                for p, (v, w) in zip(points, (face[i] for i in order))
            ]
            for i in range(1, len(indices) - 1):
                self.tri(indices[0], indices[i], indices[i + 1])

    def fruit(self, centre, size, slot, twist, tilt, sides=12, rings=7):
        x, y, z = centre
        a, b, c = size
        turn_s, turn_c = math.sin(twist), math.cos(twist)
        tilt_s, tilt_c = math.sin(tilt), math.cos(tilt)

        def orient(u, v, w):
            u, v = u * tilt_c - v * tilt_s, u * tilt_s + v * tilt_c
            return (u * turn_c + w * turn_s, v, w * turn_c - u * turn_s)

        rows = []
        for j in range(rings + 1):
            phi = math.pi * j / rings
            radial, yy = math.sin(phi), math.cos(phi)
            row = []
            for i in range(sides + 1):
                az = math.tau * i / sides
                sx, sz = radial * math.cos(az), radial * math.sin(az)
                warp = 1 + 0.05 * radial * math.sin(5 * az + twist + 3 * phi)
                u, v, w = orient(a * sx * warp, b * yy * warp, c * sz * warp)
                normal = unit(orient(sx / a, yy / b, sz / c))
                row.append(
                    self.vertex(
                        (x + u, y + v, z + w), normal, slot, i / sides, j / rings
                    )
                )
            rows.append(row)
        self.skin(rows)

    def leaf(self, centre, length, theta, slot):
        x, y, z = centre
        axis = math.cos(theta), math.sin(theta)
        for side in (-1, 1):
            rows = []
            for j in range(6):
                t = j / 5
                curl = length * 0.2 * math.sin(t * math.pi) - length * 0.12 * t
                spread = length * 0.24 * math.sin(math.pi * t) ** 0.86
                row = []
                for i in (-1, 0, 1):
                    d = i * spread
                    point = (
                        x + t * length * axis[0] - d * axis[1],
                        y + curl - abs(d) * 0.39,
                        z + t * length * axis[1] + d * axis[0],
                    )
                    normal = unit(
                        (
                            -0.15 * axis[0] - i * 0.3 * axis[1],
                            1,
                            i * 0.3 * axis[0] - 0.15 * axis[1],
                        )
                    )
                    row.append(
                        self.vertex(
                            point, tuple(a * side for a in normal), slot, t, (i + 1) / 2
                        )
                    )
                rows.append(row)
            self.skin(rows)

    def reed(self, rx, rz, y, thickness, slot, phase=0):
        rows = []
        for i in range(41):
            theta = math.tau * i / 40
            cs, sn = math.cos(theta), math.sin(theta)
            warp = math.cos(theta * 16 + phase)
            row = []
            for j in range(5):
                phi = math.tau * j / 4
                dy, dr = thickness * math.sin(phi), thickness * math.cos(phi)
                radial = dr + warp * 0.002
                point = ((rx + radial) * cs, y + dy, (rz + radial) * sn)
                normal = unit((cs * math.cos(phi), math.sin(phi), sn * math.cos(phi)))
                row.append(self.vertex(point, normal, slot, i / 40, j / 4))
            rows.append(row)
        self.skin(rows)


def wooden_crate(mesh):
    for i in range(5):
        mesh.board((0, 0.0105, (i - 2) * 0.091), (0.564, 0.021, 0.086), i % 4)
    for i in range(3):
        y = 0.049 + i * 0.058
        for sign in (-1, 1):
            mesh.board((0, y, sign * 0.23), (0.598, 0.051, 0.025), (i + sign) % 4)
            mesh.board(
                (sign * 0.287, y, 0),
                (0.437, 0.051, 0.025),
                (i - sign) % 4,
                along_z=True,
            )
    for x in (-0.261, 0.261):
        for z in (-0.203, 0.203):
            mesh.board((x, 0.100, z), (0.037, 0.20, 0.038), 2)
            sign = 1 if z > 0 else -1
            for y in (0.049, 0.165):
                mesh.fruit(
                    (x, y, z + sign * 0.040), (0.0043, 0.0043, 0.0016), 14, 0, 0, 6, 3
                )


def wicker_basket(mesh):
    rows = []
    # Dark inner liner and rim hide holes between the round reeds until their
    # silhouette is visible. The top stays open between the fruit.
    profiles = (
        (0, 0, 0.031),
        (0.222, 0.152, 0.034),
        (0.251, 0.182, 0.092),
        (0.282, 0.214, 0.152),
        (0.289, 0.218, 0.178),
    )
    for j, (rx, rz, y) in enumerate(profiles):
        row = []
        for i in range(41):
            theta = math.tau * i / 40
            cs, sn = math.cos(theta), math.sin(theta)
            row.append(
                mesh.vertex(
                    (rx * cs, y, rz * sn),
                    unit((-0.6 * cs, 1, -0.6 * sn)),
                    15,
                    i / 40,
                    j / 4,
                )
            )
        rows.append(row)
    mesh.skin(rows)
    for i in range(9):
        t = i / 8
        thickness = 0.008 if i == 0 else 0.0076 + (0.003 if i == 8 else 0)
        mesh.reed(
            0.217 + t * 0.076,
            0.15 + t * 0.072,
            (0.008 if i == 0 else 0.018 + t * 0.163),
            thickness,
            4 + i % 2,
            i * math.pi,
        )
    # Vertical willow uprights bend over alternating strands.
    for i in range(28):
        theta = math.tau * i / 28
        cs, sn = math.cos(theta), math.sin(theta)
        rows = []
        for j in range(8):
            t = j / 7
            warp = 0.004 * math.cos((j + i) * math.pi)
            row = []
            for k in range(5):
                phi = math.tau * k / 4
                r = 0.0040 * math.cos(phi) + warp
                offset = 0.006 * math.sin(phi)
                position = (
                    (0.219 + t * 0.073 + r) * cs - offset * sn,
                    0.013 + t * 0.166,
                    (0.15 + t * 0.073 + r) * sn + offset * cs,
                )
                row.append(
                    mesh.vertex(
                        position,
                        (
                            cs * math.cos(phi) - sn * math.sin(phi),
                            0,
                            sn * math.cos(phi) + cs * math.sin(phi),
                        ),
                        4 + i % 2,
                        j / 7,
                        k / 4,
                    )
                )
            rows.append(row)
        mesh.skin(rows)


def produce(mesh, lemons):
    rng = random.Random(1593 if lemons else 1596)
    points = []
    contact = []
    for layer, (count, width, depth) in enumerate(
        (
            (10, 0.179, 0.109),
            (7, 0.147, 0.095),
            (3, 0.070, 0.046),
        )
    ):
        for i in range(count):
            theta = math.tau * (i + layer * 0.58) / count
            x = width * math.cos(theta) + rng.uniform(-0.013, 0.013)
            z = depth * math.sin(theta) + rng.uniform(-0.008, 0.008)
            radius = rng.uniform(0.044, 0.057)
            size = (
                (radius * 0.84, radius * 1.27, radius * 0.81)
                if lemons
                else (radius, radius * 0.96, radius)
            )
            slot = (9 if lemons else 6) + rng.randrange(3)
            tilt = rng.uniform(0.6, 1.57) if lemons else rng.uniform(-0.30, 0.30)
            vertical = math.hypot(size[0] * math.sin(tilt), size[1] * math.cos(tilt))
            y = vertical + (0.034 if lemons else 0.021)
            for px, py, pz, pr, support_layer in contact:
                # Drop the top fruit onto the layer below. A slight overlap
                # allows for the imperfect spheroid bounds of real citrus.
                reach = (radius + pr) * 0.89
                distance_sq = (px - x) ** 2 + (pz - z) ** 2
                if support_layer < layer and distance_sq < reach**2:
                    y = max(y, py + math.sqrt(reach**2 - distance_sq))
            contact.append((x, y, z, radius, layer))
            mesh.fruit(
                (x, y, z),
                size,
                slot,
                rng.uniform(-math.pi, math.pi),
                tilt,
                11 if layer else 9,
                7 if layer else 5,
            )
            if layer > 0:
                points.append((x, y + radius * 0.91, z))
    for i in range(6):
        x, y, z = points[i * 2 % len(points)]
        mesh.leaf(
            (x, y - 0.012, z),
            rng.uniform(0.068, 0.108),
            math.atan2(z, x) + rng.uniform(-1.3, 1.3),
            12 + i % 2,
        )


def crate_mesh():
    mesh = Mesh()
    wooden_crate(mesh)
    produce(mesh, False)
    return mesh


def basket_mesh():
    mesh = Mesh()
    wicker_basket(mesh)
    produce(mesh, True)
    return mesh
