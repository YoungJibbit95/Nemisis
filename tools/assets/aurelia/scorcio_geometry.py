"""Scorcio, a compacted lakeside track and two courses of reclaimed stone."""
from itertools import pairwise
from math import hypot, sin, cos
from random import Random

from approdo_geometry import Surface, ledge


ORIGIN = (-119, 0, -45)
# The small spur along the shore meets the existing gravel fan from the east.
WEST = ((-140.45, -45.3), (-138.15, -45.3), (-137.5, -44.98), (-136.37, -43.47),
        (-135.69, -43.06), (-134.47, -42.97), (-133.45, -43.26), (-131.63, -45.08),
        (-130.73, -45.51), (-128.95, -45.49), (-127.95, -44.49), (-127.95, -43.62))
EAST = ((-127.86, -41.7), (-126.1, -41.78), (-125.74, -42.56), (-125.71, -44.46),
        (-125.38, -45.22), (-124.47, -45.8), (-121, -45.65), (-116, -45.65),
        (-113.84, -45.25), (-111.22, -44.32), (-108.95, -44.12), (-105.8, -45.65),
        (-102, -44.86), (-99.33, -44.01), (-98.16, -43.82))
DIRECT = (WEST[1], (-131.63, -45.3))
TRACKS = ((WEST, 1.04), (DIRECT, .76), (EAST, 1.03))


def masks():
    """Oriented footprints in the same frame used by the park grass tiler."""
    for path, radius in TRACKS:
        for (x, z), (u, v) in pairwise(path):
            length = hypot(u-x, v-z)
            yield ((x+u)/2, (z+v)/2, length/2+.24, radius, (u-x)/length, (z-v)/length)


def path():
    # One continuous surface through the forks. Carry it below the park finish
    # beyond the uneven shoulders, and beneath the two thicker promenade slabs.
    earth, stones = Surface(), Surface()
    segments = tuple(masks())

    def height(x, z):
        gap = min(hypot(max(0, abs((x-u)*c-(z-v)*s)-extent+.24), (x-u)*s+(z-v)*c)-r
                  for u, v, extent, r, c, s in segments)
        edge = gap+.082*sin(4*x-3*z)+.045*cos(9*z+x)
        crown = .038+.002*sin(x*3+z)+.001*cos(z*7)
        if -128.85 < x < -126.65 and z > -44.33:
            crown = min(crown, .029)
        return min(crown, .021-.082*edge)

    nodes = {}
    for i in range(225):
        for j in range(41):
            x, z = -141.6+.2*i, -48.6+.2*j
            y = height(x, z)
            if y < -.084:
                continue
            nodes[i, j] = earth.vertex((x-ORIGIN[0], y, z-ORIGIN[2]),
                                       (x/2.54+.054*sin(z*1.6), z/2.54+.07*cos(1.39*x)),
                                       (0, 1, 0), (1, 0, 0), -1)
    for level, step in zip(earth.levels, (1, 2, 4), strict=True):
        for (i, j), a in nodes.items():
            if i % step or j % step:
                continue
            b, c, d = (nodes.get(index) for index in
                       ((i, j+step), (i+step, j+step), (i+step, j)))
            if None not in (b, c, d):
                level.extend(((a, b, d), (d, b, c)))

    rng = Random(50126)
    # Irregular small stones, collected into drifts at the turns and tree roots.
    for x, z in ((-138.3, -44.4), (-136.8, -42.6), (-132.7, -44.9), (-130.4, -46.45),
                 (-126.46, -44.11), (-124.51, -44.88), (-122.2, -46.59), (-117.3, -44.7),
                 (-111.1, -43.39), (-109, -45.01), (-104.24, -46.06), (-100.3, -43.39)):
        for i in range(11):
            u, v = x+rng.uniform(-.57, .57), z+rng.uniform(-.23, .23)
            size = rng.uniform(.026, .116)
            ledge(stones, (u-ORIGIN[0], .012, v-ORIGIN[2]), (size, .021+.37*size, size*.64),
                  rng.randrange(10000), pebble=True, submerged=i == 0)
    return earth, stones


class Course(Surface):
    def band(self, rings, *args):
        begin = len(self.vertices)
        super().band(rings, *args)
        # Restrict the runoff band to the embedded first course.
        wet = .81 if rings[0][0][1] < .05 else .48
        floor = rings[0][0][1]
        for i in range(begin, len(self.vertices)):
            p, n, uv, t = self.vertices[i]
            self.vertices[i] = (p, n, (uv[0], wet-(p[1]-floor)/1.52), t)

    def fan(self, ring, center, offset, scale, strides, bottom=False, dry=False):
        super().fan(ring, center, offset, scale, strides, bottom, dry=True)


def masonry(tall):
    """Stagger joints and cap the wall with broad, continuous vaulting stones."""
    pale, honey, dark = Course(), Course(), Course()
    rng = Random(985 if tall else 802)
    levels = [-.07, .22, .61, .836, 1.24, 1.57, 1.825, 1.956] if tall else [-.07, .27, .47, .775, .906]
    width, length = (.475, .875) if tall else (.45, 1.05)
    for j, (lo, hi) in enumerate(pairwise(levels)):
        cap = hi == levels[-1]
        outset = .072 if cap else .057 if j == 0 else .024
        end = length+outset
        n = 2 if cap and tall else 3 if cap else 4+j % 2
        seams = [-end]+[end*(2*k/n-1)+rng.uniform(-.105, .105) for k in range(1, n)]+[end]
        for k, (a, b) in enumerate(pairwise(seams)):
            layer = pale if cap else (honey, dark, honey, pale, dark)[(j*2+k) % 5]
            depth = width+outset+rng.uniform(.012, .037)
            ledge(layer, (0, lo-.002, (a+b)/2), (depth, hi-lo+.002, (b-a)/2-.002),
                  rng.randrange(1000))
    # Keep the mortar recessed behind the split faces. The solid gameplay
    # box stays completely inside this shell even where two capstones meet.
    h = levels[-1]-.005
    x, z = width+.009, length+.009
    ring = [(-x, -.014, -z), (x, -.014, -z), (x, -.014, z), (-x, -.014, z)]
    top = [(u, h, v) for u, _, v in ring]
    dark.fan(top, (0, h, 0), .41, 1.52, (1, 1, 1))
    for (a, b), (c, d) in zip(pairwise(ring+ring[:1]), pairwise(top+top[:1])):
        tx, tz = b[0]-a[0], b[2]-a[2]
        start = len(dark.vertices)
        for p, u in ((a, 0), (b, .7), (c, 0), (d, .7)):
            dark.vertex(p, (u, .6-p[1]/1.52), (tz, 0, -tx), (tx, 0, tz), 1)
        for level in dark.levels:
            level.extend(((start, start+2, start+1), (start+1, start+2, start+3)))
    for side in (-1, 1):
        for _ in range(16):
            stone = rng.uniform(.056, .155)
            ledge(dark, (rng.uniform(-.49, .49), -.032, side*(length+rng.uniform(.02, .19))),
                  (stone, stone*1.13, stone*.72), rng.randrange(5000), pebble=True)
    return pale, honey, dark
