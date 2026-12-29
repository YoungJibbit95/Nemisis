"""Three Italian cypress habits, with integrated ground flora, in local metres."""

from math import cos, sin, tau
from random import Random

import numpy as np
from cipresso_surface import uv

UP = np.array([0., 1., 0.])
SPECIES = ("cypress", "cypress_aria", "cypress_riva")


def direction(angle):
    return np.array([cos(angle), 0., sin(angle)])


def unit(x):
    return x / np.linalg.norm(x)


class Plant:
    def __init__(self, style):
        self.v, self.faces, self.tiers = [], [], []
        self.groups = []
        self.style = style
        self.rng = Random((58221, 58193, 59113)[style])

    def strip(self, rows, tile, last, closed=True):
        # Shared shading within one branch or leaf, with a split only along the UV seam.
        steps = len(rows[0]) - 1
        first = len(self.v)
        ids = []
        for j in range(len(rows)-1):
            for i in range(steps):
                a = j * (steps + 1) + i
                b = a + steps + 1
                ids.extend(((a, a+1, b), (a+1, b+1, b)))
        p = np.array(rows).reshape(-1, 3)
        tris = np.array(ids)
        a, b, c = p[tris].transpose(1, 0, 2)
        face_normals = np.cross(b-a, c-a)
        n = np.zeros_like(p)
        np.add.at(n, tris.ravel(), face_normals.repeat(3, axis=0))
        if closed:
            seam = n[::steps+1] + n[steps::steps+1]
            n[::steps+1] = seam
            n[steps::steps+1] = seam
        n /= np.linalg.norm(n, axis=1, keepdims=True)
        for k, point in enumerate(p):
            y, x = divmod(k, steps + 1)
            self.v.append((*point, *n[k], *uv(tile, x/steps, 1-y/(len(rows)-1))))
        self.faces.extend(tris + first)
        self.tiers.extend([last] * len(tris))
        self.groups.append(len(tris))

    def stem(self, path, radii, sides, last=2, tile=3, flute=0.07):
        axis = unit(path[-1] - path[0])
        a = unit(np.cross(axis, [0, 0, 1] if abs(axis[2]) < 0.93 else [1, 0, 0]))
        b = np.cross(axis, a)
        rings = []
        phase = self.rng.random() * tau
        for j, (center, radius) in enumerate(zip(path, radii, strict=True)):
            row = []
            for i in range(sides):
                t = tau * i / sides + phase + 0.079 * j
                r = radius * (1 + flute * (sin(3*t + j) + 0.52 * cos(5*t - j)))
                row.append(center + r * (a*cos(t) + b*sin(t)))
            rings.append([*row, row[0]])
        self.strip(rings, tile, last)

    def blade(self, origin, offset, width, side, bow, tile, last):
        tip = origin + offset
        center = origin + 0.49 * offset + bow
        self.strip([
            [origin - side * width * 0.14, origin + side * width * 0.14],
            [center - side * width, center + side * width],
            [tip - side * width * 0.019, tip + side * width * 0.019],
        ], tile, last, False)

    def axis(self, h):
        # A low fork, a wind-bent spire or a taller straight stem.
        drift = (0.024, -0.128, 0.102)[self.style]
        return UP*h + np.array([drift * (h/8)**2 + 0.039*sin(1.43*h),
                                0, 0.041*sin(0.84*h)])

    def foot(self):
        r = self.rng.uniform
        # The lowest ring sits below the ground even on the raised Scorcio beds.
        heights = [-0.065, 0.025, 0.19, 0.53, 1.12, 1.62, 2.45, 3.48, 4.82, 6.37, 7.61, 8.04]
        self.stem([self.axis(y) for y in heights],
                  [.276, .257, .201, .151, .131, .117, .101, .081, .067, .055, .029, .012], 15, flute=.105)
        for k in range(8):
            angle = tau * k / 8 + r(-.19, .19)
            u = direction(angle)
            v = np.cross(UP, u)
            reach = r(.42, .69)
            self.stem([self.axis(r(.17, .37)) + .074*u,
                       self.axis(.103) + .236*u,
                       .034*UP + reach*.71*u + v*r(-.075, .075),
                       -.047*UP + reach*u], [.095, .081, .046, .014], 7)
        for cluster in range(13):
            # Arched woodland sedges and wood anemones occupy the spaces between roots.
            a = (cluster + self.style * .41) * 2.399
            origin = direction(a) * r(.28, .58) - UP*.045
            height = r(.16, .43)
            for i in range(13):
                angle = a + i*2.399
                u = direction(angle)
                reach = r(.061, .275)
                tip = height * (1.33 - reach*2.62)
                tile = 5 if i % 4 == 0 else 4
                self.blade(origin, reach*u + tip*UP, r(.012, .038), np.cross(UP, u),
                           UP*reach*.52, tile, (2, 1, 0)[i%3])
            if cluster % 3 == self.style:
                for i in range(3):
                    begin = len(self.groups)
                    center = origin + direction(i*2.399)*.101 + UP*r(.29, .455)
                    self.stem([origin, center], [.0042, .0028], 3, 0, 4)
                    for j in range(6):
                        u = direction(j*tau/6 + i)
                        self.blade(center, u*.039 + UP*r(.004, .022), .016, np.cross(UP, u),
                                   -UP*.004, 6, 0)
                    self.stem([center, center+UP*.014], [.012, .009], 5, 0, 7)
                    self.groups[begin:] = [sum(self.groups[begin:])]

    def crown(self):
        r = self.rng.uniform
        start = (.91, 1.29, .73)[self.style]
        for j in range(16):
            h = start + j * ((7.67-start)/15)
            z = (h-start)/(8.52-start)
            amount = 7 if j < 11 else 5
            width = (.91, .86, .88)[self.style] * (1-z)**(.61, .57, .70)[self.style]
            for k in range(amount):
                angle = j*2.399 + k*tau/amount + r(-.25, .25)
                out = direction(angle)
                side = np.cross(UP, out)
                height = h + r(-.195, .195)
                length = width * r(.46, .78)
                size = r(.20, .327) * (1-.52*z)
                if self.style == 2:
                    length *= 1 + .11 * sin(2.2 * h + angle)
                elbow = self.axis(height-.22) + out * (.57*length)
                core = self.axis(height) + out * length
                tip = core + UP * min(r(.55, 1.08), 8.39-height) + out * r(-.074, .089)
                trunk = self.axis(max(.21, height-r(.46, .67)))
                visible = j < 3 or j > 12
                # One uninterrupted crotch joins each rising branch to its leader.
                self.stem([trunk, elbow, core+.12*UP], [.039*(1-.46*z), .024, .012],
                          3, 2 if visible else 0)
                tile = (k + self.style + j) % 3
                self.stem([elbow, core + UP*.021, core*.54 + tip*.46, tip],
                          [.038, size*(.58 if j < 3 else .81), size*.87, .014], 5, 2, tile, .145)
                # The outer split is a narrower lateral spray. Whorls stay intact
                # at a distance; interior twigs are removed as whole components.
                split = (1 if (j+k)%2 else -1) * side
                for i in range(11):
                    v = direction(angle + (i-5)*.339 + r(-.26,.26))
                    rise = (tip-core)*r(.28,.92)
                    offset = v*size*r(.77,1.34) + split*r(-.06,.06)
                    # The older, exposed lower forks turn outwards before rising.
                    spread = size*r(.162,.34)
                    if j < 4 and i % 2 == 0:
                        foot = .27*elbow + .73*core
                        self.blade(foot, rise*.42 + offset*1.29, spread*.76,
                                   np.cross(UP, v), offset*.21 - .112*UP, (k+i)%3, 1)
                    else:
                        self.blade(core + .024*UP, rise + offset, spread,
                                   np.cross(UP, v), offset*.34 - .027*UP,
                                   (tile+i)%3, 1 if i%2 else 0)
        apex = self.axis(8.545)
        self.stem([self.axis(7.46), self.axis(7.83), self.axis(8.19), apex],
                  [.112, .223, .141, .006], 8, 2, 2, .135)
        if self.style == 0:
            self.stem([self.axis(7.28), self.axis(7.74)+direction(.2)*.24,
                       self.axis(8.28)+direction(.2)*.26], [.073, .143, .007], 7, 2, 1, .14)


def geometry(plant):
    tree = Plant(SPECIES.index(plant))
    tree.foot()
    tree.crown()
    v = np.array(tree.v, dtype="<f4")
    # Keep the original bounds and ground contact across the three profiles.
    span = np.ptp(v[:, :3], axis=0)
    scale = np.array([1.79839, 8.60817, 1.88756]) / span
    v[:, :3] *= scale
    v[:, 3:6] /= scale
    v[:, 3:6] /= np.linalg.norm(v[:, 3:6], axis=1)[:, None]
    if not np.isfinite(v).all() or len(v) >= 65535:
        raise ValueError(f"{plant}: invalid geometry or index range")
    return v, np.array(tree.faces, dtype="<u2"), np.asarray(tree.tiers), tree.groups
