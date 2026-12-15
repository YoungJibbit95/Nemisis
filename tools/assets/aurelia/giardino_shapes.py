"""Model the ironwork and vines from the measured park path and deck."""

from math import cos, exp, pi, sin, tau
from random import Random

import numpy as np

from giardino_material import uv


def unit(vector):
    return vector / np.linalg.norm(vector)


class Mesh:
    def __init__(self):
        self.vertices = []
        self.faces = []

    def polygon(self, points, material, coords=None):
        points = np.asarray(points, dtype=float)
        normal = unit(np.cross(points[1] - points[0], points[2] - points[0]))
        if coords is None:
            edges = np.roll(points, -1, axis=0) - points
            u = unit(edges[np.argmax(np.sum(edges * edges, axis=1))])
            projection = points @ np.stack((u, np.cross(u, normal))).T
            coords = (projection - projection.min(axis=0)) / np.ptp(projection, axis=0)
        start = len(self.vertices)
        for point, pair in zip(points, coords, strict=True):
            self.vertices.append((*point, *normal, *uv(material, *pair)))
        self.faces.extend((start, start + i, start + i + 1) for i in range(1, len(points) - 1))

    def rings(self, layers, material, cap=True, top=None):
        """Join corresponding convex XZ rings, ordered with upward-facing tops."""
        for lower, upper in zip(layers[:-1], layers[1:]):
            for i in range(len(lower)):
                self.polygon((lower[i - 1], lower[i], upper[i], upper[i - 1]), material)
        if cap:
            self.polygon(layers[0][::-1], material)
            self.polygon(layers[-1], top or material)

    def chamfer(self, x, z, width, length, lo, hi, material, cut, bevel=0, top=None):
        """Masonry or milled timber with plan chamfers and eased top/bottom."""
        def ring(y, edge):
            a, b = width * 0.5 - edge, length * 0.5 - edge
            c = cut - 0.42 * edge
            outline = [
                (-a, -b + c), (-a, b - c), (-a + c, b), (a - c, b),
                (a, b - c), (a, -b + c), (a - c, -b), (-a + c, -b),
            ]
            return [(x + dx, y, z + dz) for dx, dz in outline]

        profile = [(lo, 0), (hi, 0)]
        if bevel:
            profile = [(lo, bevel), (lo + bevel, 0), (hi - bevel, 0), (hi, bevel)]
        self.rings([ring(y, e) for y, e in profile], material, top=top)

    def turned(self, x, z, profile, material, sides=8, phase=pi / 8):
        layers = [
            [(x + r * cos(phase - tau * i / sides), y, z + r * sin(phase - tau * i / sides))
             for i in range(sides)]
            for y, r in profile
        ]
        self.rings(layers, material)

    def tube(self, points, radius, material, sides=6, guide=(1, 0, 0), cap=True):
        """Sweep a narrow round bar or tendril, with smooth lighting across rings."""
        points = np.asarray(points, dtype=float)
        radii = [radius] * len(points) if isinstance(radius, (float, int)) else radius
        directions = np.array([unit(delta) for delta in np.diff(points, axis=0)])
        mid = [unit(directions[i - 1] + directions[i]) for i in range(1, len(directions))]
        if np.array_equal(points[0], points[-1]):
            seam = unit(directions[-1] + directions[0])
            directions = [seam, *mid, seam]
        else:
            directions = [directions[0], *mid, directions[-1]]
        first = len(self.vertices)
        rings = []
        for i, (center, r, forward) in enumerate(zip(points, radii, directions, strict=True)):
            across = guide - np.dot(guide, forward) * forward
            if np.linalg.norm(across) < 0.01:
                alternative = np.eye(3)[np.argmin(np.abs(forward))]
                across = alternative - np.dot(alternative, forward) * forward
            across = unit(across)
            up = np.cross(forward, across)
            ring = []
            for j in range(sides + 1):
                angle = tau * j / sides
                normal = cos(angle) * across + sin(angle) * up
                vertex = center + normal * r
                ring.append(vertex)
                self.vertices.append((*vertex, *normal, *uv(material, i / (len(points) - 1), j / sides)))
            rings.append(ring[:-1])
        for i in range(len(points) - 1):
            a = first + i * (sides + 1)
            b = a + sides + 1
            for j in range(sides):
                self.faces.extend(((a + j, a + j + 1, b + j + 1), (a + j, b + j + 1, b + j)))
        if cap:
            self.polygon(rings[0][::-1], material)
            self.polygon(rings[-1], material)

    def leaf(self, base, azimuth, length, width, tilt, material):
        b = np.asarray(base)
        along = np.array((cos(azimuth), tilt, sin(azimuth))) * length
        cross = np.array((-sin(azimuth), 0, cos(azimuth))) * width
        curve = np.array((0, 0.09 * length, 0))
        p = [b, b + along * 0.36 - cross, b + along * 0.79 - cross * 0.48,
             b + along, b + along * 0.73 + cross * 0.61, b + along * 0.39 + cross]
        center = b + along * 0.53 + curve
        coords = ((0, 0.5), (0.36, 0), (0.79, 0.26), (1, 0.5), (0.73, 0.81), (0.39, 1))
        for i, point in enumerate(p):
            group = [point, p[i - 1], center]
            mapped = [coords[i], coords[i - 1], (0.53, 0.5)]
            self.polygon(group, material, mapped)
            # A recessed underside avoids duplicate coplanar faces at card edges.
            bottom = [point, center - 1.36 * curve, p[i - 1]]
            self.polygon(bottom, "leaf_dark", [mapped[0], mapped[2], mapped[1]])

    def geometry(self):
        if len(self.vertices) >= 65535:
            raise ValueError(f"Giardino vertex budget exceeded ({len(self.vertices)})")
        return np.asarray(self.vertices, dtype="<f4"), np.asarray(self.faces, dtype="<u2")


def deck():
    m = Mesh()
    rng = Random(2317)
    m.chamfer(0, 0, 3.64, 12.04, 0, 0.198, "endgrain", 0.026, 0.008)
    for z in (-5.85, 5.85):
        m.chamfer(0, z, 3.668, 0.32, 0.003, 0.248, "stone", 0.061, 0.014)
        for x in (-1.62, 1.62):
            m.chamfer(x, z, 0.21, 0.23, 0.239, 0.262, "damp", 0.02, 0.005)
    plank_count = 45
    step = 11.42 / plank_count
    for i in range(plank_count):
        z = -5.71 + (i + 0.5) * step
        x = rng.uniform(-0.006, 0.006)
        timber = "silvered" if i % 9 in (0, 2, 5, 6, 8) else "oak"
        m.chamfer(x, z, 3.644, step - 0.004, 0.191, 0.255, timber, rng.uniform(0.012, 0.043), 0.006)
        for side in (-1, 1):
            for dz in (-0.058, 0.058):
                m.turned(side * 1.715 + x, z + dz, ((0.253, 0.013), (0.257, 0.0105)), "iron", 5)
        # Square-headed fish plates show three repairs without lifting the route.
        if i in (4, 23, 38):
            x = 1.3 if i == 23 else -1.32
            m.chamfer(x, z, 0.235, 0.29, 0.251, 0.261, "iron", 0.022, 0.002)
            for side in (-1, 1):
                m.turned(x + 0.077 * side, z + 0.088 * side, ((0.26, 0.016), (0.263, 0.013)), "bronze", 5)
    return m.geometry()


def rail():
    m = Mesh()
    m.chamfer(0, 0, 0.437, 11.44, 0, 0.246, "damp", 0.009)
    m.chamfer(0, 0, 0.447, 11.454, 0.231, 0.317, "stone", 0.014, 0.008)
    for i in range(19):
        z = (i - 9) * 0.592
        stone = "damp" if i % 5 in (0, 1) else "stone"
        m.chamfer(0, z, 0.464, 0.582, 0.03, 0.239, stone, 0.014, 0.008)

    def crest(z):
        return 0.984 + 0.228 * (1 - (z / 5.52) ** 2)

    z_values = np.linspace(-5.52, 5.52, 65)
    for height, radius, material in ((0.0, 0.032, "verde"), (-0.065, 0.013, "verdigris")):
        m.tube([(0, crest(z) + height, z) for z in z_values], radius, material, sides=8)
    m.tube([(0, 0.408, -5.53), (0, 0.408, 5.53)], 0.027, "verde", sides=8)

    stations = np.linspace(-5.52, 5.52, 13)
    for i, z in enumerate(stations):
        end = i in (0, len(stations) - 1)
        top = crest(z)
        if end:
            m.chamfer(0, z, 0.392, 0.278, 0.292, 0.486, "stone", 0.043, 0.01)
            m.turned(0, z, [(0.473, 0.118), (0.523, 0.112), (0.56, 0.056),
                             (0.76, 0.056), (0.808, 0.148)], "verde", 8)
            m.turned(0, z, [(0.786, 0.13), (0.815, 0.099), (1.052, 0.121)], "glass", 6, 0)
            for j in range(6):
                theta = j * tau / 6
                c, s = cos(theta), sin(theta)
                m.tube([(0.102 * c, 0.806, z + 0.102 * s),
                        (0.124 * c, 1.054, z + 0.124 * s)], 0.013, "bronze", 5, (0, 0, 1))
            m.turned(0, z, [(1.045, 0.149), (1.075, 0.142), (1.151, 0.071),
                             (1.174, 0.03), (1.189, 0.041), (1.214, 0.029), (1.24, 0.006)], "verde", 8)
        else:
            m.turned(0, z, [(0.307, 0.079), (0.347, 0.077), (0.39, 0.044),
                             (top - 0.065, 0.033), (top + 0.026, 0.048)], "verde", 8)
            m.turned(0, z, [(top + 0.022, 0.052), (top + 0.049, 0.058), (top + 0.093, 0.03),
                             (top + 0.122, 0.012)], "bronze", 8)

    for a, b in zip(stations[:-1], stations[1:]):
        center = (a + b) * 0.5
        middle = (crest(center) + 0.408) * 0.5
        # Paired mirrored curls open toward a central diamond. Split planes
        # give the leaves, barwork and the applied boss distinct shading.
        for s in (-1, 1):
            for t in (-1, 1):
                points = []
                cx, cy = center + 0.218 * s, middle + 0.108 * t
                for j in range(16):
                    fraction = j / 15
                    angle = 0.51 + fraction * 4.93
                    r = 0.194 - 0.16 * fraction
                    points.append((0.013 * t, cy + t * 0.98 * r * cos(angle), cx + s * r * sin(angle)))
                points.insert(0, (0.013 * t, crest(cx) - 0.038 if t == 1 else 0.408, cx + 0.032 * s))
                m.tube(points, 0.015, "verde", 5)
        outline = [(0.0, middle + 0.155, center), (0.0, middle, center + 0.093),
                   (0.0, middle - 0.155, center), (0.0, middle, center - 0.093)]
        m.tube([*outline, outline[0]], 0.019, "verdigris", 5, cap=False)
        m.turned(0, center, [(middle - 0.044, 0.019), (middle, 0.062),
                              (middle + 0.044, 0.018)], "bronze", 7)
    return m.geometry()


def pergola():
    m = Mesh()
    rng = Random(86023)
    ribs = (-3.38, -1.13, 1.13, 3.38)
    span = 2.34
    spring = 2.20
    rise = 1.25

    def arch(theta, z):
        return (span * cos(theta), spring + rise * sin(theta), z)

    for z in ribs:
        for side in (-1, 1):
            x = side * span
            m.chamfer(x, z, 0.62, 0.60, 0, 0.158, "damp", 0.096, 0.013)
            m.chamfer(x, z, 0.51, 0.51, 0.148, 0.445, "stone", 0.092, 0.019)
            m.chamfer(x, z, 0.58, 0.55, 0.426, 0.528, "stone", 0.076, 0.013)
            m.turned(x, z, [(0.498, 0.151), (0.573, 0.133), (0.605, 0.108),
                             (0.68, 0.086), (2.064, 0.067), (2.182, 0.093),
                             (2.228, 0.153), (2.262, 0.126)], "verde", 12)
            for j in range(6):
                angle = tau * j / 6
                c, s = cos(angle), sin(angle)
                m.tube([(x + c * 0.086, 0.645, z + s * 0.086),
                        (x + c * 0.07, 2.085, z + s * 0.07)], 0.012, "verdigris", 5)
            for y in (0.595, 2.115):
                m.turned(x, z, [(y, 0.107), (y + 0.022, 0.126), (y + 0.044, 0.095)], "bronze", 10)
        edge = [arch(j * pi / 24, z) for j in range(25)]
        m.tube(edge, 0.055, "verde", 8, (0, 0, 1))
        m.tube([(x * 0.988, y - 0.115, dz) for x, y, dz in edge],
               0.021, "verdigris", 6, (0, 0, 1))
        for j in range(1, 12):
            x, y, _ = arch(j * pi / 12, z)
            m.tube([(x * 0.988, y - 0.112, z), (x, y, z)], 0.028, "verde", 5, (0, 0, 1))
        # A stylized brass acanthus finial projects from each end elevation.
        if abs(z) > 3:
            front = z + 0.035 * (1 if z > 0 else -1)
            m.turned(0, front, [(3.38, 0.088), (3.45, 0.123), (3.53, 0.071),
                                (3.65, 0.038), (3.77, 0.007)], "bronze", 10)
            for side in (-1, 1):
                curl = []
                for j in range(13):
                    t = j / 12
                    a = t * 5.2 - 0.7
                    r = 0.24 - 0.19 * t
                    curl.append((side * (0.245 + r * cos(a)), 3.53 + r * sin(a), front))
                m.tube(curl, 0.018, "bronze", 5, (0, 0, 1))
    for j in range(1, 12):
        theta = j * pi / 12
        x, y, _ = arch(theta, 0)
        outer = 3.54
        m.tube([(x, y + 0.045, -outer), (x, y + 0.045, outer)], 0.034, "verde", 6)
        for z in (-outer, outer):
            m.turned(x, z, [(y + 0.004, 0.026), (y + 0.045, 0.045), (y + 0.086, 0.021)],
                     "bronze", 6)

    def spray(center, leaves, scale):
        """A leafy compound shoot with irregular paired folded leaflets."""
        azimuth = rng.uniform(0, tau)
        a = rng.uniform(0.20, 0.33) * scale
        points = [center]
        for i in range(1, leaves // 2 + 1):
            f = i / (leaves // 2)
            points.append((center[0] + f * a * cos(azimuth), center[1] + f * 0.11 * scale,
                           center[2] + f * a * sin(azimuth)))
        m.tube(points, 0.0065, "bark", 4, (0, 1, 0), cap=False)
        for point in points[1:]:
            for side in (-1, 1):
                material = rng.choice(("leaf", "leaf", "leaf", "leaf_gold", "leaf_dark"))
                m.leaf(point, azimuth + side * rng.uniform(0.68, 1.32),
                       rng.uniform(0.115, 0.248) * scale, rng.uniform(0.037, 0.070) * scale,
                       rng.uniform(-0.65, 0.35), material)

    def raceme(center, length, phase):
        """Tapered flower clusters with individual two-tone pea blossoms."""
        x, y, z = center
        stem = [(x, y, z), (x + 0.026 * cos(phase), y - length / 2, z),
                (x + 0.042 * cos(phase), y - length, z + 0.031 * sin(phase))]
        m.tube(stem, (0.008, 0.006, 0.004), "bark", 4, cap=False)
        for i in range(7):
            f = 0.12 + i * 0.12
            angle = phase + 2.38 * i
            radial = np.array((cos(angle), 0, sin(angle)))
            across = np.array((-sin(angle), 0, cos(angle)))
            width = (0.095 - 0.067 * f) * rng.uniform(0.81, 1.22)
            at = np.array((x + f * 0.042 * cos(phase), y - length * f, z + f * 0.031 * sin(phase)))
            root = at + radial * width * 0.33
            ridge = root + radial * width * 0.72 + (0, -0.02, 0)
            wing = root + radial * width * 0.23 + across * width * 0.6
            pocket = ridge + (0, -width * 0.75, 0)
            other = wing - across * width * 1.25
            end = root + radial * width * 1.02 + (0, -width * 0.59, 0)
            for j, (a, b) in enumerate(((root, wing), (wing, end), (end, other), (other, root))):
                m.polygon((a, b, ridge), "lilac" if j < 3 and i < 5 else "violet")
                m.polygon((b, a, pocket), "violet")

    # Growth follows the longitudinal trellis, with bare spans between dense
    # clumps. Four diagonal leaders climb separate piers without filling the arch.
    for side, z in ((-1, -3.38), (1, -1.13), (-1, 1.13), (1, 3.38)):
        x = side * span
        points = []
        for j in range(21):
            t = j / 20
            angle = t * 4.65 * pi
            points.append((x + 0.119 * cos(angle) - side * 0.45 * t**4,
                           0.119 + t * 2.61, z + 0.13 * sin(angle) + 0.32 * t**6))
        m.tube(points, [0.065 - j * 0.00235 for j in range(21)], "bark", 7, (0, 0, 1))
        for j in (3, 5, 6, 8, 10, 11, 12, 14, 16, 18, 19, 20):
            px, py, pz = points[j]
            spray((px + side * rng.uniform(0.08, 0.19), py, pz), 4, rng.uniform(0.7, 1.19))

    for k, theta in enumerate((0.39, 0.74, 1.16, 1.58, 2.02, 2.43, 2.77)):
        # Build dark trailing vines on both the visible roof and the underside.
        x, y, _ = arch(theta, 0)
        phase = rng.uniform(0, tau)
        points = [
            (x + 0.17 * cos(j * 0.64 + phase),
             y + 0.12 * sin(j * 0.79 + phase), -3.59 + j * 7.18 / 20)
            for j in range(21)
        ]
        m.tube(points, 0.029, "bark", 6)
        for j, (px, py, pz) in enumerate(points):
            if j in (0, 20) and k in (3, 4):
                continue
            # The two main masses are offset from each other along the walk.
            weight = 0.22 + 0.64 * exp(-((pz - (1.66 if k % 2 else -1.46)) / 1.65) ** 2)
            if rng.random() < 0.32 + weight * 0.64:
                spray((px, py + 0.026, pz), 6 if weight > 0.42 else 4, rng.uniform(0.93, 1.42))
            if rng.random() < 0.45 + weight * 0.31:
                lower = (px + rng.uniform(-0.15, 0.15), py, pz + rng.uniform(-0.079, 0.079))
                length = min(rng.uniform(0.29, 0.62), py - 2.27)
                raceme(lower, length, rng.uniform(0, tau))
                if weight > 0.62:
                    raceme((lower[0] + 0.124, py - 0.044, lower[2] + 0.137),
                           length * 0.71, rng.uniform(0, tau))
    return m.geometry()
