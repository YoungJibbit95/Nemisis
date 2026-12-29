"""Fiera in metres, Y up. One material and three shared-vertex LODs per kit part."""
from math import cos, sin, pi, tau
from random import Random

from approdo_geometry import Surface, cross, sub, unit


def atlas_uv(tile, u, v):
    span = 3 if tile == 12 else 1
    return ((tile % 4+.018+u*(span-.036))*.25, (tile//4+.018+v*.964)*.25)


class Craft(Surface):
    def patch(self, tile, cols, rows, place, *, levels=3, flip=False, repeat=False):
        begin = len(self.vertices)
        stride = cols+1
        grid = [[place(i/cols, j/rows) for i in range(cols+1)] for j in range(rows+1)]
        for j, line in enumerate(grid):
            for i, p in enumerate(line):
                a = line[i-1] if i else line[-2] if repeat else line[0]
                b = line[i+1] if i < cols else line[1] if repeat else line[-1]
                tangent = sub(b, a)
                rise = sub(grid[min(rows, j+1)][i], grid[max(0, j-1)][i])
                n = cross(rise, tangent) if flip else cross(tangent, rise)
                self.vertex(p, atlas_uv(tile, i/cols, j/rows), n, tangent, -1 if flip else 1)
        for level in range(levels):
            du, dv = (max(1, step) for step in (min(1 << level, cols), min(1 << level, rows)))
            if repeat:
                du = min(du, cols//4)
            for j in range(0, rows, dv):
                for i in range(0, cols, du):
                    a = begin+j*stride+i
                    b = a+min(cols-i, du)
                    c = a+min(rows-j, dv)*stride
                    d = c+(b-a)
                    self.levels[level].extend(((a, c, b), (b, c, d)) if flip else ((a, b, c), (b, d, c)))

    def box(self, tile, pos, size, levels=3):
        for axis in range(3):
            a, b = (axis+1) % 3, (axis+2) % 3
            swap = size[a] < size[b]
            if swap:
                a, b = b, a
            for side in (-1, 1):
                def face(u, v):
                    p = list(pos)
                    p[axis] += side*.5*size[axis]
                    p[a] += (u-.5)*size[a]
                    p[b] += (v-.5)*size[b]
                    return tuple(p)
                self.patch(tile, 1, 1, face, levels=levels, flip=(side < 0) != swap)

    def cord(self, tile, a, b, radius, levels=3):
        axis = unit(sub(b, a))
        along = unit(cross(axis, (0, 0, 1) if abs(axis[2]) < .91 else (0, 1, 0)))
        up = cross(axis, along)
        def place(u, v):
            return tuple(x+v*(y-x)+radius*(t*cos(u*tau)+s*sin(u*tau))
                         for x, y, t, s in zip(a, b, along, up))
        self.patch(tile, 8, 1, place, levels=levels, repeat=True)

    def fruit(self, tile, pos, radii, *, tilt=0, levels=2, lobes=0):
        x, y, z = pos
        w, h, d = radii
        def place(u, v):
            a = (v-.5)*(pi-.04)
            t = u*tau
            r = cos(a)*(1+.065*cos(lobes*t)) if lobes else cos(a)
            dx = tilt*(1-v)**2
            return x+w*r*cos(t)+dx, y+h*sin(a), z-d*r*sin(t)
        self.patch(tile, 8, 6, place, levels=levels, repeat=True)

    def leaf(self, root, direction, width, tint=10, levels=2):
        x, y, z = root
        dx, dy, dz = direction
        ax, _, az = unit((-dz, 0, dx))
        def place(u, v):
            w = (u-.5)*width*(.12+sin(pi*v))
            return (x+dx*v+w*ax, y+dy*v+.043*sin(pi*v)+abs(w)*.36, z+dz*v+w*az)
        self.patch(tint, 2, 4, place, levels=levels)


def oil_jar(m, x, y, z, s):
    # Dark green glazed oil bottle with a cork and two clay bands.
    for tile, rings in (
        (15, ((0, .079), (.025, .095), (.20, .098), (.258, .09), (.32, .04),
              (.38, .034), (.391, .044), (.414, .044), (.421, .028))),
        (6, ((.40, .029), (.446, .031))),
        (11, ((.09, .101), (.166, .101))),
    ):
        def place(u, v):
            h, r = rings[round(v*(len(rings)-1))]
            return x+r*s*cos(tau*u), y+h*s, z-r*s*sin(tau*u)
        m.patch(tile, 12, len(rings)-1, place, levels=2, repeat=True)


def bunch(m, x, y, z, garlic, seed):
    rng = Random(seed)
    m.cord(6, (x, y+.016, z), (x, y-.67, z), .012, levels=2)
    for i in range(10):
        t = i*2.39
        a = x+.059*cos(t)
        b = z+.048*sin(t)
        h = y-.13-i*.059
        m.cord(10, (x, h+.062, z), (a, h-.026, b), .009, levels=1)
        if garlic:
            m.fruit(11, (a, h-.052, b), (.068, .059, .067), lobes=6)
            m.fruit(6, (a, h-.111, b), (.023, .017, .024), levels=1)
        else:
            m.fruit(8 if i % 4 else 9, (a, h-.104, b), (.039, rng.uniform(.115, .142), .04),
                    tilt=.085*cos(t))


def stall(w, d, counter, post, post_radius, top, rx, rz, color):
    m = Craft()
    for side in (-1, 1):
        x = post*side
        # Thin worn sleeves encase the original posts, which remain solid.
        width = 2*post_radius+.019
        m.box(5, (x, (top+counter)/2, 0), (width, top-counter+.006, width))
        for y in (counter+.079, top-.22, top-.146):
            m.box(7, (x, y, 0), (width+.017, .055, width+.017), levels=2)
        for sign in (-1, 1):
            m.cord(4, (x, top-.44, 0), (x, top+.19, sign*.66*rz), .039, levels=2)
        # The end facing the park was open below the ridge. A laced windbreak
        # follows each rafter and leaves a wide unobstructed view below.
        m.cord(5, (x, top+.12, -rz*.93), (x, top+.12, rz*.93), .042)
        def end(u, v):
            z = (u-.5)*.81
            return (x+side*(width*.52+.055+.035*sin(6*pi*u+v)*sin(v*pi)),
                    top+.102-v*(.57+.09*sin(pi*u)**2), z)
        m.patch(color, 24, 8, end, flip=side < 0)
        m.cord(4, (x, top+.12, 0), (x+side*(width*.52+.069), top+.12, 0), .033)
        m.cord(6, (x+side*(width*.52+.055), top+.12, -.407),
               (x+side*(width*.52+.055), top+.12, .407), .024)
        # Linen pelmet, restrained at the eaves. Kept above the player head.
        def valance(u, v):
            ripple = sin(18*pi*u)
            return ((u-.5)*1.965*rx, top+.195-v*(.405+.061*ripple**2),
                    side*(rz-.075+.019*v*cos(tau*9*u)))
        m.patch(2+color, 36, 4, valance, flip=side > 0)
        m.cord(4, (-rx*.986, top+.182, side*(rz-.075)),
               (rx*.986, top+.182, side*(rz-.075)), .033)
        # Woven front runner with a rolled edge over the existing trim.
        edge = d*1.124
        def apron(u, v):
            return ((u-.5)*.82, counter+.007-v*(.64+.041*cos(4*pi*u)),
                    side*(edge+.018+.023*cos(10*pi*u+.3*v)*v))
        m.patch(color, 20, 8, apron, flip=side > 0)
        m.patch(2+color, 12, 1, lambda u, v: ((u-.5)*.82, counter+.007,
                                               side*(edge+.018-.28*v)), flip=side < 0)
        for i in range(13):
            a, b, c = apron((i+.5)/13, 1)
            m.cord(11, (a, b+.004, c), (a+.008, b-.046, c), .006, 1)
        # Split grain at both feet and iron studs at the joints.
        m.box(5, (side*w*.99, .067, 0), (.135, .141, d*2.05))
        for j in (-1, 1):
            m.fruit(7, (side*w*.99, .084, j*d*1.03), (.022, .022, .015), levels=1)
    for sign in (-1, 1):
        m.cord(5, (sign*post, top+.09, sign*rz*.51),
               (sign*(post-.34), top+.09, sign*rz*.51), .025, 2)
        bunch(m, sign*(post-.24), top+.086, sign*rz*.51, (sign > 0) != bool(color), round(w*81)+sign)
    if w >= 1.59:
        for j in range(3):
            oil_jar(m, -.235+j*.225, counter, -.365 if w > 1.8 else -.405, (.86, 1.13, .94)[j])
    return m


def cases():
    m = Craft()
    rng = Random(774)
    for i in range(3):
        x = (i-1)*.745
        for side in (-1, 1):
            for j in range(6):
                m.box(4 if (i+j) % 3 else 5, (x, .092+.17*j, side*.661), (.738, .163, .045))
            for s in (-1, 1):
                p = x+s*.294
                m.box(6, (p, .526, side*.699), (.066, 1.05, .047))
                for h in (.081, .51, .97):
                    m.fruit(7, (p, h, side*.724), (.014, .014, .009), levels=1)
            m.box(7, (x, .829, side*.701), (.188, .054, .05), levels=2)
            m.patch(1 if i != 1 else 0, 4, 4, lambda u, v: (
                x+(u-.5)*.406, .63-.363*v+.019*u, side*.689), flip=side > 0)
        for j in range(6):
            m.box(4, (x, 1.049, (j-2.5)*.222), (.732, .023, .215))
    for side in (-1, 1):
        for j in range(6):
            m.box(4 if j % 3 else 5, (side*1.113, .092+.17*j, 0), (.05, .16, 1.34))
        for j in (-1, 1):
            m.box(6, (side*1.143, .526, .54*j), (.042, 1.05, .087))
        m.patch(0, 4, 4, lambda u, v: (side*1.141, .77-.51*v, (u-.5)*.68), flip=side < 0)
    # A loose coil of rope on one lid. No fruit silhouettes above the line of fire.
    for i in range(4):
        r = .108+.034*i
        m.patch(6, 24, 6, lambda u, v: (
            .66+(r+.017*cos(tau*v))*cos(tau*u), 1.078+.016*sin(tau*v),
            .11+(r+.017*cos(tau*v))*sin(tau*u)), levels=2, repeat=True)
    for i in range(12):
        x, z = rng.uniform(-.91, .21), rng.uniform(-.5, .5)
        m.leaf((x, 1.063, z), (.118, -.001, .071), .07, levels=1)
    return m


def herbs():
    m = Craft()
    rng = Random(8888)
    for side in (-1, 1):
        for h in (.08, .83):
            m.box(5, (0, h, side*.714), (4.064, .115, .047))
            m.box(5, (side*2.014, h, 0), (.047, .115, 1.414))
        m.box(4, (0, .942, side*.662), (4.044, .053, .12))
        m.box(4, (side*1.955, .942, 0), (.117, .053, 1.27))
        for i in range(7):
            x = (i-3)*.645
            m.box(4, (x, .466, side*.727), (.067, .706, .057), 2)
            m.box(7, (x, .837, side*.742), (.098, .113, .03), 2)
    m.box(5, (0, .94, 0), (3.918, .018, 1.245))
    for i in range(25):
        x, z = rng.uniform(-1.81, 1.81), rng.uniform(-.48, .48)
        h = rng.uniform(.106, .28)
        for k in range(6):
            t = k*tau/6+rng.random()*.42
            m.leaf((x, .947, z), (.159*cos(t), h*rng.uniform(.39, 1.03), .159*sin(t)),
                   rng.uniform(.076, .143), 10 if k % 3 else 15, levels=3 if k % 2 else 2)
        if i % 3 == 0:
            m.cord(10, (x, .94, z), (x, .95+h, z), .005, 2)
            for j in range(4):
                m.fruit(11 if i % 2 else 9, (x+.029*cos(j*1.57), .95+h, z+.029*sin(j*1.57)),
                        (.029, .026, .029), levels=1)
    return m


def portal():
    """Fibre ties embedded in both opposing masonry walls. Local span 6.6 m."""
    m = Craft()
    def line(t):
        return 5.57-.42*sin(pi*t)
    for side in (-1, 1):
        for z in (-3.265, 3.265):
            m.box(5, (side*.908, 5.536, z), (.137, .46, .259))
            m.box(7, (side*.908, 5.563, z), (.228, .128, .289))
        for i in range(16):
            def at(t):
                return side*.908, line(t), (t-.5)*6.54
            m.cord(6, at(i/16), at((i+1)/16), .027)
    # Sunshade sags from the anchors. Each textile is stitched to a separate seam.
    for i in range(7):
        a = i/7
        b = (i+1)/7
        def place(u, v):
            t = a+(b-a)*u
            y = line(t)-sin(pi*v)*(.12+.026*sin(2*tau*u))
            return (v-.5)*1.816, y, (t-.5)*6.43
        m.patch(2 if i % 2 else 3, 12, 8, place, flip=True)
    # One two-faced banner at the park end. Both prints share the same curved
    # backing with separate UV orientation and a sewn 8 mm hem.
    for side in (-1, 1):
        def hanging(u, v):
            t = .25+.5*u if side < 0 else .75-.5*u
            return (-.911+side*.004+.018*sin(t*tau*10+.4*v)*v, line(t)-v*.826, (t-.5)*6.54)
        m.patch(12, 44, 8, hanging, flip=True)
        for j in (-1, 1):
            m.cord(7, (side*.91, 5.5, j*3.25), (side*.91, 5.012, j*2.995), .034)
            if side > 0:
                continue
            def badge(u, v):
                t = .5+j*.347+(u-.5)*.136
                return (side*(.911+.033*sin(tau*u+v)*v), line(t)-v*(1.16+.135*sin(pi*u)),
                        (t-.5)*6.54)
            m.patch(1, 12, 8, badge, flip=side < 0)
            for i in range(9):
                a, b, c = badge((i+.5)/9, 1)
                m.cord(6, (a, b+.004, c), (a, b-.085, c), .012, 2)
    return m


def shade():
    """Connect the existing pairs of four-metre counters at their ridge ends."""
    m = Craft()
    for side in (-1, 1):
        m.cord(4, (side*2.88, 4.00, -1.106), (side*2.88, 4.00, 1.106), .042)
        for z in (-1, 1):
            m.cord(6, (side*2.88, 4, z*1.065), (side*3.22, 3.67, z*1.07), .021, 2)
            m.box(7, (side*2.88, 4.01, z*1.06), (.096, .095, .132))
    for i in range(6):
        def shade_point(u, v):
            t = (i+u)/6
            x = (t-.5)*5.76
            y = 4.-sin(pi*t)*(.605+.091*sin(v*pi)+.031*sin(tau*u))
            z = (v-.5)*2.12
            return x, y, z
        m.patch(2 if i % 2 else 3, 12, 8, shade_point, flip=True)
        for side in (-1, 1):
            def edge(u, v):
                x, y, z = shade_point(u, int(side > 0))
                return x, y-v*(.27+.1*sin(pi*u)), z+.027*sin(v*pi)*side
            m.patch(i % 2, 12, 4, edge, flip=side > 0)
    return m
