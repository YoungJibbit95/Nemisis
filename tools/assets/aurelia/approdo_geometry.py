"""Weathered banks, landing courses and the raised survey mark. Coordinates in metres."""
import math
from random import Random


def sub(a, b):
    return tuple(i-j for i, j in zip(a, b))


def dot(a, b):
    return sum(i*j for i, j in zip(a, b))


def unit(a):
    length = math.hypot(*a)
    return tuple(v/length for v in a)


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


class Surface:
    def __init__(self):
        self.vertices = []
        self.levels = [[], [], []]

    def vertex(self, p, uv, n, tangent, hand):
        n = unit(n)
        t = unit(sub(tangent, [c*dot(n, tangent) for c in n]))
        self.vertices.append((p, n, uv, (*t, hand)))
        return len(self.vertices)-1

    def fan(self, ring, center, offset, scale, strides, bottom=False, dry=False):
        axis = (0, -1 if bottom else 1, 0)
        def put(p):
            x, _, z = p
            # Keep the cap on the dry part of the runoff material.
            v = .355+z/3.95 if dry else z/scale
            return self.vertex(p, (x/scale+offset, v), axis, (1, 0, 0), axis[1]*-1)
        mid = put(center)
        ids = [put(p) for p in ring]
        for tris, stride in zip(self.levels, strides, strict=True):
            if not stride:
                continue
            for i in range(0, len(ids), stride):
                a, b = ids[i], ids[(i+stride) % len(ids)]
                tris.append((mid, a, b) if bottom else (mid, b, a))

    def band(self, rings, scale, offset, strides, cuts, strata=False):
        size = len(rings[0])
        distance = [0.]
        for i in range(size):
            distance.append(distance[-1]+math.dist(rings[0][i], rings[0][(i+1) % size]))
        width = max(1, round(distance[-1]/scale))
        start = len(self.vertices)
        for j, row in enumerate(rings):
            for i in range(size+1):
                k = i % size
                tangent = sub(row[(k+1) % size], row[k-1])
                rise = sub(rings[min(j+1, len(rings)-1)][k], rings[max(j-1, 0)][k])
                u = offset+width*distance[i]/distance[-1]
                v = .902-row[k][1]/2.56 if strata else -row[k][1]/scale
                self.vertex(row[k], (u, v),
                            cross(rise, tangent), tangent, 1)
        for tris, stride, keep in zip(self.levels, strides, cuts, strict=True):
            if not stride:
                continue
            for a, b in zip(keep, keep[1:]):
                for i in range(0, size, stride):
                    lo = start+a*(size+1)+i
                    hi = start+b*(size+1)+i
                    tris.extend(((lo, hi, lo+stride), (lo+stride, hi, hi+stride)))


def rounded(x, z, width, depth, power):
    d = (abs(x)**power+abs(z)**power)**(-1/power)
    return width*x*d, depth*z*d


def ledge(mesh, center, radii, seed, *, bedrock=False, pebble=False, submerged=False):
    """Continuous strata with local fractures. The proxy follows the outer shelf."""
    cx, base, cz = center
    rx, height, rz = radii
    rng = Random(seed)
    phase = rng.random()*math.tau
    if bedrock:
        # Closely spaced rings give the receding seams an independent normal.
        profile = [(0, .90), (.05, .99), (.20, .985), (.25, .946), (.27, .88),
                   (.29, .960), (.43, .995), (.47, .930), (.485, .907), (.51, .958),
                   (.56, .94), (.58, .90), (.605, .985), (.76, .97), (.80, .89),
                   (.815, .87), (.835, .925), (.935, .948), (.963, .911), (1., .79)]
        cuts = [list(range(20)), [0, 1, 3, 4, 5, 6, 8, 9, 12, 14, 15, 16, 17, 19],
                [0, 1, 6, 12, 17, 19]]
        strides, size, power = (1, 2, 4), 64, 4.1
    elif pebble:
        profile = [(0, .72), (.51, 1), (.88, .75), (1, .41)]
        cuts = [[0, 1, 2, 3], [0, 1, 3], [0, 1, 3]]
        strides = (1, 2 if max(rx, rz) > .085 else 0, 2 if submerged else 0)
        size, power = 12, 2.45
    else:
        profile = [(0, .965), (.08, .998), (.70, .995), (.88, .985), (1, .929)]
        cuts = [list(range(5)), [0, 1, 3, 4], [0, 2, 4]]
        strides, size, power = (1, 2, 4), 32, 7.5
    rows = []
    wear = .095 if pebble else .048 if bedrock else .009
    for j, (h, width) in enumerate(profile):
        row = []
        for i in range(size):
            a = math.tau*i/size
            x, z = rounded(math.cos(a), math.sin(a), rx, rz, power)
            chip = max(0., math.cos(a*7+phase+.62*h))**14
            relief = math.sin(3*a+phase+h)+.56*math.cos(9*a+phase)+.23*rng.uniform(-1, 1)
            f = width+wear*(relief-.98*chip)
            tilt = (.038 if bedrock else .085 if pebble else .006)
            y = h+tilt*(math.sin(a+phase)+.27*math.cos(5*a+phase+.5*h))
            if bedrock:
                # The upper and lower beds shear in different directions.
                # Preserve enough stone to contain the upright gameplay core.
                seam = .044*math.sin(5*a+11*h)+.031*math.cos(13*a-6*h)
                shear = .088*math.sin(2*a+5*h)-.044*math.cos(a-9*h)
                f += seam+shear
                if h < .99:
                    f = max(f, .024+min(.555/max(abs(x), .01), .762/max(abs(z), .01)))
                y += .028*math.sin(3*a+phase+4*h)+.022*math.cos(6*a+2*h)
                if h > .93:
                    y += .03*math.sin(8*a)*(h-.93)/.07
            row.append((cx+x*f, base+height*y, cz+z*f))
        rows.append(row)
    mesh.band(rows, 1.52, phase, strides, cuts, bedrock)
    mesh.fan(rows[-1], (cx, base+height, cz), phase, 1.52, strides, dry=bedrock)
    if not pebble:
        mesh.fan(rows[0], (cx, base, cz), phase, 1.52, strides, True)


def bluff():
    mesh = Surface()
    ledge(mesh, (0, -.125, 0), (.759, 2.04, 1.018), 44, bedrock=True)
    return mesh


def landing():
    mesh = Surface()
    ledge(mesh, (0, -.047, 0), (1.22, .4415, 1.089), 11)
    # Staggered joints run through the worn nosing, away from the centre mark.
    for j, (a, b, seams) in enumerate(((-1.04, -.27, [-1.18, .26, 1.18]),
                                       (-.27, .654, [-1.18, -.682, .68, 1.18]),
                                       (.654, 1.04, [-1.18, -.17, 1.18]))):
        for i, (l, r) in enumerate(zip(seams, seams[1:])):
            ledge(mesh, ((l+r)/2, .343, (a+b)/2),
                  ((r-l)/2-.006, .055, (b-a)/2-.006), 11*j+i)
    return mesh


def windrose():
    """Copper compass, aligned with the actual bridge. Raised bevel catches grazing light."""
    mesh = Surface()
    def point(theta, radius, height):
        return math.cos(theta)*radius/.701, height, .194+math.sin(theta)*radius

    def facet(a, b, c, levels):
        t = sub(b, a)
        n = unit(cross(t, sub(c, a)))
        if n[1] < 0:
            b, c = c, b
            n = tuple(-x for x in n)
        ids = tuple(mesh.vertex(p, p[::2], n, (1, 0, 0), -1) for p in (a, b, c))
        for tris in mesh.levels[:levels]:
            tris.append(ids)

    heading = math.atan2(9.146, 30.95)
    for i in range(64):
        t = heading+i*math.tau/64
        u = t+math.tau/64
        a, b = point(t, .35, .399), point(u, .35, .399)
        c, d = point(t, .365, .399), point(u, .365, .399)
        facet(a, b, c, 3)
        facet(c, b, d, 3)
        if i % 4 == 0:
            tick = .383 if i % 8 else .405
            facet(point(t-.022, .365, .399), point(t+.022, .365, .399), point(t, tick, .399), 2)
        if i % 8 == 0:
            tip = point(t, .342 if i == 0 else .307 if i % 16 == 0 else .232, .399)
            for sign in (-1, 1):
                facet(point(t, 0, .3998), tip, point(t+sign*math.pi/8, .083, .399), 3)
    return mesh


def waterline(x):
    # Local fit to the existing NW arc of aur-lago. At x=0 the shore is
    # 4.25 m beyond the first riser. At the eastern shelf it is only 2.45 m.
    return 4.25-.709*x+.035*x*x


def gravel():
    """One draw for the worn approach, shingle fan and submerged toe."""
    mesh = Surface()
    rng = Random(1274)
    for j in range(33):
        # The path flares around the outer course and sinks into the reeds.
        t = j/32
        width = 1.57+.14*math.sin(13*t)+2.23*math.exp(-((t-.805)/.19)**2)
        for i in range(17):
            u = (i-8)/8
            # Dry strip has its own shoulders. Pin them at every LOD so the
            # tapered skirts can disappear under the grass without exposing
            # the support box or pulling a corner of the walkable strip down.
            side = math.copysign(1, u)
            outer = max(0., (abs(u)-.75)*4)
            dry = side*(1.025*min(abs(u)/.75, 1.) + outer*(width-1.025))
            bank = min(1., max(0., (t-.55)*7))
            x = (1-bank)*dry+bank*width*u+.13*math.sin(9*t)*max(bank, outer)
            x += outer*(.067*math.sin(52*t+2*u)+.053*math.sin(121*t-u))
            z = -4.95+9.30*t
            if j > 19:
                # Shingle breaks over the old Riva ridge and ends below
                # the water. Cut the western corner short around the roots.
                edge = min(5.34, waterline(x))+.082*math.sin(5.3*x)
                z = .571875+(edge-.571875)*(j-19)/11
            fade = max(0., min(1., (1-abs(u))*4, t*19, (1-t)*16))
            ripple = .65*math.cos(x*7+z*2)+rng.uniform(-.35, .35)
            relief = max(outer, min(1., z*2))
            y = -.026+fade*(.061+.002*ripple+relief*(.024+.012*ripple))
            if j >= 27:
                y += fade*min(1., (j-27)/2)*.037
            if j < 3:
                # Shallow throat at the park end, reaching full height by z=-4.078.
                y = min(y, (-.026, .016, .025)[j])
            mesh.vertex((x, y, z), (x/2.2, z/2.2), (0, 1, 0), (1, 0, 0), -1)
    for j in range(33):
        for i in range(17):
            idx = j*17+i
            p, _, uv, _ = mesh.vertices[idx]
            du = sub(mesh.vertices[idx+(i < 16)][0], mesh.vertices[idx-(i > 0)][0])
            dv = sub(mesh.vertices[idx+17*(j < 32)][0], mesh.vertices[idx-17*(j > 0)][0])
            n = unit(cross(dv, du))
            mesh.vertices[idx] = (p, n, uv, (*unit((n[1], -n[0], 0)), -1))
    for level, tris in enumerate(mesh.levels):
        s = 1 << level
        rows = sorted({2, 3, 16, 17, 19, 30, *range(0, 33, s)})
        cols = sorted({2, 14, *range(0, 17, s)})
        for j, k in zip(rows, rows[1:]):
            for i, end in zip(cols, cols[1:]):
                a, b = j*17+i, k*17+i
                tris.extend(((a, b, a+end-i), (a+end-i, b, b+end-i)))
    # Three fans of loose stone collect at the fractured shelves. Keep the centre
    # free, with the largest fragments only in the water or at the foot of rock.
    # The cobble fringe follows the sill; where it folds around the willow it
    # thins out to leave the existing roots exposed. Shared geometry, no decals.
    placed = []
    for side in (-1, 1):
        for i in range(13):
            z = .08+i*.202+rng.uniform(-.041, .041)
            x = side*(.95+.13*math.sin(3.2*z)+rng.uniform(.04, .20))
            size = rng.uniform(.092, .19)
            ledge(mesh, (x, .011, z), (size, size*.67+.062, size*.68),
                  650+i+13*side, pebble=True)
            placed.append((x, z, size))
    for i in range(16):
        t = i/15
        x = -.54+3.62*t
        z = waterline(x)+.16*math.sin(9*t)+rng.uniform(-.18, .16)
        size = rng.uniform(.119, .203)
        ledge(mesh, (x, -.043, z), (size, size*.78+.057, size*.83),
              900+i, pebble=True, submerged=True)
        placed.append((x, z, size))
    for group, (cx, cz, spread, count) in enumerate((
        (-1.39, -.75, .55, 24), (1.7, .07, .50, 34),
        (-1.09, 2.98, 1.13, 86), (1.73, 2.41, .96, 78)
    )):
        for _ in range(count):
            x, z = cx+rng.gauss(0, spread), cz+rng.gauss(0, spread*.72)
            if abs(x) > 3.64 or z > 4.27 or z < -2.05 or (abs(x) < 1.21 and z < 2.68):
                continue
            wet = z > waterline(x)-.54
            radius = .034+rng.random()**3*(.24 if wet else .104)
            if any(math.hypot(x-a, z-b) < .91*(radius+r) for a, b, r in placed):
                continue
            placed.append((x, z, radius))
            height = .052+(.73 if wet else .404)*radius
            ledge(mesh, (x, -.014, z), (radius, height, .73*radius),
                  100*group+len(placed), pebble=True, submerged=wet and radius > .125)
    # Discontinuous pockets on the worn shoulders break the straight turf seam.
    for side in (-1, 1):
        for i in range(22):
            z = rng.uniform(-4.12, -.37)
            x = side*rng.uniform(1.09, 1.49)
            radius = .034+rng.random()**2*.074
            if any(math.hypot(x-a, z-b) < radius+r for a, b, r in placed):
                continue
            placed.append((x, z, radius))
            ledge(mesh, (x, .003, z), (radius, .044+.50*radius, radius*.8),
                  1400+i+side*22, pebble=True)
    return mesh
