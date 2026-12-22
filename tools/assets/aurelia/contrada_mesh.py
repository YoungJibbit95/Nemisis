"""Indexed mesh helpers for Contrada. Units are metres, Y up."""

from math import cos, sin, tau

import numpy as np
from citrus_shapes import Mesh
from contrada_material import layout

X, Y, Z = np.eye(3)


def unit(p):
    return p / np.linalg.norm(p, axis=-1, keepdims=True)


class Model(Mesh):
    def __init__(self, style):
        super().__init__()
        self.slots = layout(style)

    def vertex(self, point, normal, slot, u, v):
        x, y, w, h = self.slots[slot]
        self.positions.append(point)
        self.normals.append(normal)
        self.uv.append(((x + 6 + u * (w - 12)) / 512, (y + 6 + v * (h - 12)) / 512))
        return len(self.positions) - 1

    def arrays(self):
        if len(self.positions) >= 65536:
            raise ValueError("Exceeded the 16-bit authoring budget")
        return (
            np.column_stack((self.positions, self.normals, self.uv)).astype("<f4"),
            np.asarray(self.indices, dtype="<u2").reshape(-1, 3),
        )

    def patch(self, points, slot, *, reverse=False, closed=False, u0=0, u1=1):
        points = np.asarray(points)
        dv, du = np.gradient(points, axis=(0, 1))
        if closed:
            du[:, 0] = du[:, -1] = points[:, 1] - points[:, -2]
        normals = unit(np.cross(du, dv))
        if reverse:
            normals *= -1
        ny, nx = points.shape[:2]
        self.skin(
            [
                [
                    self.vertex(
                        p,
                        normals[j, i],
                        slot,
                        u0 + (u1 - u0) * i / (nx - 1),
                        j / (ny - 1),
                    )
                    for i, p in enumerate(row)
                ]
                for j, row in enumerate(points)
            ]
        )

    def cloth(self, point, slot, w, h):
        # A continuous shell, including the cut edges. Back faces have their own normals.
        face = np.array(
            [[point(i / w, j / h) for i in range(w + 1)] for j in range(h + 1)]
        )
        back = face + 0.007 * Z
        self.patch(face, slot)
        self.patch(back, slot, reverse=True)
        for edge in (face[0], face[:, -1], face[-1, ::-1], face[::-1, 0]):
            self.patch([edge, edge + 0.007 * Z], slot, reverse=True)

    def cap(self, points, normal, slot):
        # Points are in perimeter order with last == first.
        count = len(points) - 1
        mid = self.vertex(np.mean(points[:-1], axis=0), normal, slot, 0.5, 0.5)
        ids = [
            self.vertex(
                p,
                normal,
                slot,
                0.5 + 0.5 * cos(i * tau / count),
                0.5 + 0.5 * sin(i * tau / count),
            )
            for i, p in enumerate(points[:-1])
        ]
        for a, b in zip(ids, ids[1:] + ids[:1]):
            self.tri(mid, a, b)

    def turn(self, center, axis, profile, slot, n=18, caps=True):
        """Turn a series of (distance, radius) pairs around a unit axis."""
        a = unit(np.cross(axis, Z if abs(axis[2]) < 0.9 else X))
        b = np.cross(axis, a)
        ring = np.array(
            [cos(tau * i / n) * a + sin(tau * i / n) * b for i in range(n + 1)]
        )
        rows = [center + t * axis + r * ring for t, r in profile]
        self.patch(rows, slot, closed=True)
        if caps:
            self.cap(rows[0], -axis, slot)
            self.cap(rows[-1], axis, slot)

    def cable(self, points, r, slot, n=6, ref=Z, caps=True):
        tangents = unit(np.gradient(points, axis=0))
        a = unit(np.cross(tangents, ref))
        b = np.cross(tangents, a)
        rows = [
            points + r * (cos(i * tau / n) * a + sin(i * tau / n) * b)
            for i in range(n + 1)
        ]
        rows = np.stack(rows, axis=1)
        self.patch(rows, slot, closed=True)
        if caps:
            self.cap(rows[0], -tangents[0], slot)
            self.cap(rows[-1], tangents[-1], slot)

    def beam(self, p, q, h, d, slot):
        """Bevelled timber with longitudinal grain."""
        direction = unit(q - p)
        z = unit(np.cross(direction, Y if abs(direction[1]) < 0.95 else -X))
        y = np.cross(z, direction)
        start = len(self.positions)
        self.board((0, 0, 0), (np.linalg.norm(q - p), h, d), slot)
        basis = np.array([direction, y, z])
        self.positions[start:] = (
            np.asarray(self.positions[start:]) @ basis + (p + q) / 2
        )
        self.normals[start:] = np.asarray(self.normals[start:]) @ basis
