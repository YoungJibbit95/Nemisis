"""Distant abandoned colony buildings with broken rooflines and natural growth."""

from math import cos, pi, sin, tau
from random import Random

from natural_mesh import leaf
from surfaces import ALLOY, COPPER, FRAME, FROND, LEAF, PANEL, RAIN_CONCRETE


def colony_block(mesh, x, z, width, depth, height, seed, face_x):
    rng = Random(seed)
    mesh.box(RAIN_CONCRETE, x, height / 2, z, width, height, depth)
    # The dark lower recesses, thin slabs and pilasters give a physical facade
    # depth from the playable basin, while retaining batched material groups.
    floors = max(3, int(height / 3.6))
    for floor in range(1, floors):
        y = floor * 3.5
        if face_x:
            face = x - (1 if x > 0 else -1) * (width / 2 + 0.025)
            mesh.box(PANEL, face, y + 1.35, z, 0.08, 1.45, depth * 0.80)
            mesh.box(RAIN_CONCRETE, face, y + 0.42, z, 0.24, 0.30, depth + 0.18)
            for bay in range(4):
                zz = z + (bay / 3 - 0.5) * depth * 0.78
                mesh.box(FRAME, face, y + 1.30, zz, 0.22, 2.35, 0.15)
        else:
            face = z - (1 if z > 0 else -1) * (depth / 2 + 0.025)
            mesh.box(PANEL, x, y + 1.35, face, width * 0.80, 1.45, 0.08)
            mesh.box(RAIN_CONCRETE, x, y + 0.42, face, width + 0.18, 0.30, 0.24)
            for bay in range(4):
                xx = x + (bay / 3 - 0.5) * width * 0.78
                mesh.box(FRAME, xx, y + 1.30, face, 0.15, 2.35, 0.22)

    # Discontinuous parapet and cropped mechanical housings make each silhouette
    # recognisable as a collection of buildings with separate histories.
    mesh.box(FRAME, x - width * .27, height + .25, z - depth * .47,
             width * .42, .50, .20)
    mesh.box(FRAME, x + width * .33, height + .14, z - depth * .47,
             width * .22, .28, .20)
    mesh.box(RAIN_CONCRETE, x, height + 1.05, z + depth * .19,
             width * .42, 2.1, depth * .34)
    mesh.box(PANEL, x, height + 2.15, z + depth * .19,
             width * .44, .12, depth * .36)
    mesh.lathe(ALLOY, x + width * .28, height, z + depth * .25,
               [(0, .55), (.65, .56), (.82, .46)], 10)
    mesh.beam(COPPER, (x - width * .3, height, z + depth * .22),
              (x - width * .27, height + rng.uniform(2.8, 5.0), z + depth * .22),
              .08, .08)

    # Thin irregular stems and small textured leaves grow from the roof and
    # selected window ledges. A stem is offset from the wall towards the basin.
    towards = -1 if (x if face_x else z) > 0 else 1
    for i in range(10):
        along = (i / 9 - .5) * (depth if face_x else width) * .88
        length = rng.uniform(1.5, 5.5)
        if face_x:
            origin = (x + towards * (width / 2 + .12), height, z + along)
            tip = (origin[0] + towards * .18, height - length, origin[2] + rng.uniform(-.35,.35))
            angle = 0 if towards > 0 else pi
        else:
            origin = (x + along, height, z + towards * (depth / 2 + .12))
            tip = (origin[0] + rng.uniform(-.35,.35), height - length, origin[2] + towards * .18)
            angle = pi / 2 if towards > 0 else -pi / 2
        mesh.beam(COPPER, origin, tip, .045, .045)
        for j in range(5):
            t = (j + .5) / 5
            node = tuple(a + (b-a) * t for a,b in zip(origin,tip))
            leaf(mesh, FROND if j % 3 == 0 else LEAF, node,
                 angle + (-1 if j % 2 else 1) * .72,
                 rng.uniform(.38,.75), -.35)


def build(w):
    """Eleven building groups sit outside the full 156 × 124 m play reserve."""
    mesh = w.core
    for k in range(11):
        angle = tau * k / 11
        x, z = 125 * cos(angle), 99 * sin(angle)
        rng = Random(807 + k)
        face_x = abs(x) > abs(z)
        for j in range(3):
            xx = x + (j - 1) * 12.5
            zz = z + (j % 2) * 8.0 - 4.0
            width = rng.uniform(8.0, 11.0)
            depth = rng.uniform(8.5, 11.5)
            height = rng.uniform(13.0, 27.0) + (j == 1) * 5.0
            colony_block(mesh, xx, zz, width, depth, height, (k,j).__repr__(), face_x)
