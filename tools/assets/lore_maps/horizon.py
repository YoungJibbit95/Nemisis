"""An inward-facing unit sphere. The runtime centers and scales it at the eye."""

from math import sin, cos, pi, tau
from geometry import Mesh
from surfaces import SKY


def dome():
    mesh = Mesh()
    slices, stacks = 64, 32

    def point(u, v):
        lon = (u - 0.5) * tau
        lat = (0.5 - v) * pi
        return (cos(lat) * sin(lon), sin(lat), cos(lat) * cos(lon))

    for j in range(stacks):
        # Sub-pixel polar caps avoid a degenerate UV derivative at either pole.
        v = max(j / stacks, 0.00001)
        V = min((j + 1) / stacks, 0.99999)
        for i in range(slices):
            u, U = i / slices, (i + 1) / slices
            mesh.quad(
                SKY,
                point(u, v),
                point(U, v),
                point(U, V),
                point(u, V),
                ((u, v), (U, v), (U, V), (u, V)),
            )
    return mesh
