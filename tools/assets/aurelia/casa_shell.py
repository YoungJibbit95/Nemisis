"""Join the original Isolato upper levels to a genuinely open shop floor."""

from math import cos, pi, sin

import numpy as np
from casa_material import STYLES, mapped
from isolato import HOUSES, STORY, Facade, elevation, roof, window
from vetrate import Front

# The same walk is possible on both houses. The central partition screens the
# opposite portal, leaving a choice between the two side passages.
WALK = [
    [-2.72, -5.7],
    [-2.72, -3.14],
    [-3.15, -3.14],
    [-3.15, 2.6],
    [3.15, 2.6],
    [3.15, 3.14],
    [2.72, 3.14],
    [2.72, 5.7],
]
SPRING = 2.30
RADIUS = 1.10
REVEAL = 0.36


class Room(Front):
    def __init__(self, style):
        super().__init__()
        self.style = style
        self.boxes = []

    def vertex(self, point, normal, slot, u, v):
        self.positions.append(point)
        self.normals.append(normal)
        self.uv.append(mapped(slot, u, v))
        return len(self.positions) - 1

    def solid(self, name, center, size):
        self.boxes.append(
            {
                "id": name,
                "position": [round(a, 5) for a in center],
                "halfExtents": [round(b / 2, 5) for b in size],
            }
        )

    def decorate(self, first, x, z, yaw):
        # Rotate only the newly added detail about the Y axis.
        c, s = cos(yaw), sin(yaw)
        basis = np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]])
        self.positions[first:] = np.asarray(self.positions[first:]) @ basis + [x, 0, z]
        self.normals[first:] = np.asarray(self.normals[first:]) @ basis


class Street(Facade):
    upper = False

    def face(self, points, material, coords=None):
        # Existing elevation() emits the entire building side. Only retain the
        # upper floors and balcony brackets above the new portal.
        heights = [p[1] for p in points]
        if self.upper and max(heights) <= STORY and min(heights) < 2.96:
            return
        start = len(self.vertices)
        super().face(points, "stone", coords)
        if coords is None:
            coords = [(0, 1), (1, 1), (1, 0), (0, 0)]
        for i, (u, v) in enumerate(coords[: len(points)]):
            self.vertices[start + i] = (
                *self.vertices[start + i][:6],
                *mapped(material, u, v),
            )

    def trim(self, x, w, lo, hi, d, material="stone", back=0, sides=None):
        # The upper panes are openings. Keep their surrounding frames and shutters.
        if self.upper and material in ("sky", "dark"):
            return
        return super().trim(x, w, lo, hi, d, material, back, sides)

    def inside(self, a, b, lo, hi):
        points = [(a, lo), (a, hi), (b, hi), (b, lo)]
        self.face(
            [(x, y, -REVEAL) for x, y in points],
            "wall",
            [(0.5 + x / self.length, 1 - y / STORY) for x, y in points],
        )

    def solid_wall(self, a, b, lo, hi):
        self.fill(a, b, lo, hi)
        self.inside(a, b, lo, hi)

    def cut(self, a, b):
        self.face([(*a, 0), (*b, 0), (*b, -REVEAL), (*a, -REVEAL)], "stone")


def portal(f, m):
    x = 2.72
    a, b = x - RADIUS, x + RADIUS
    # Pair of shuttered and barred shop windows, backed by the inner wall.
    left = -5
    for cx in (-3.05, -0.27):
        f.fill(left, cx - 0.61, 0, STORY)
        window(f, cx, 0, False, 1, STYLES[m.style], False, 0.61)
        for side in (-1, 1):
            f.trim(cx + side * 0.995, 0.525, 0.79, 2.447, 0.122, "slats", 0.024, "oak")
        left = cx + 0.61
    f.fill(left, a, 0, STORY)
    f.inside(-5, a, 0, STORY)
    f.solid_wall(b, 5, 0, STORY)
    for lo, hi in ((-4.96, a - 0.207), (b + 0.207, 4.96)):
        f.trim((lo + hi) / 2, hi - lo, 0.02, 0.425, 0.087, "ashlar")
    for s in (-1, 1):
        edge = x + s * RADIUS
        f.cut((edge, 0 if s == 1 else SPRING), (edge, SPRING if s == 1 else 0))
        f.trim(edge + s * 0.114, 0.228, 0, SPRING, 0.132)
        f.trim(edge + s * 0.121, 0.272, 0.017, 0.216, 0.19, "ashlar")
        f.trim(edge + s * 0.12, 0.278, SPRING - 0.147, SPRING, 0.205)
        lamp = edge + s * 0.413
        f.trim(lamp, 0.072, 1.744, 2.196, 0.104, "iron")
        f.trim(lamp, 0.043, 2.171, 2.22, 0.338, "iron")
        f.trim(lamp, 0.202, 1.843, 2.165, 0.341, "glow", 0.149)
        for dx in (-0.106, 0.106):
            f.trim(lamp + dx, 0.023, 1.825, 2.18, 0.356, "iron", 0.127)
        for y in (1.797, 2.15):
            f.trim(lamp, 0.261, y, y + 0.042, 0.37, "brass", 0.091)

    # A segmented arch rather than a door decal. The interior face, soffit,
    # jambs and exterior share each sampled point along the reveal.
    def arc(i, w=1.1, h=0.453):
        return x + w * cos(pi * i / 15), SPRING + h * sin(pi * i / 15)

    for i in range(15):
        p, q = arc(i), arc(i + 1)
        shape = [q, p, (p[0], STORY), (q[0], STORY)]
        f.plaster(shape)
        f.face([(u, v, -REVEAL) for u, v in reversed(shape)], "stone")
        f.cut(p, q)
        h = 0.661 if i == 7 else 0.615
        f.panel(
            [p, arc(i, 1.326, h), arc(i + 1, 1.326, h), q],
            0.184 if i == 7 else 0.136 + 0.012 * (i % 2),
            "stone",
            -0.012,
        )
    f.trim(-1.75, 2.35, 2.485, 2.955, 0.218, "oak")
    f.trim(-1.75, 2.276, 2.516, 2.921, 0.239, "sign", 0.206, "brass")

    s = 1 if f.side == 2 else -1
    for i, (lo, hi) in enumerate(((-4.959, a - 0.006), (b + 0.006, 4.959))):
        # Keep visible box faces behind the closed casements at |z| = 4.32.
        m.solid(
            f"wall-{f.side}-{i}",
            (s * (lo + hi) / 2, 1.495, s * 4.23),
            (hi - lo, 2.95, 0.128),
        )
    m.solid(f"lintel-{f.side}", (s * x, 2.865, s * 4.32), (2.22, 0.216, 0.294))
    # Two fixed panes throw a cool highlight above the banquette or planter.
    for cx in (-3.05, -0.27):
        begin = len(m.positions)
        m.panel(0, 1.914, 0.005, 1.152, 1.058, "glass")
        m.frame(0, 1.914, 0.029, 1.195, 1.105, 0.073, "plank")
        m.box(0, 1.914, 0.027, 0.049, 1.087, 0.049, "panel")
        for y in (1.715, 2.095):
            m.box(0, y, 0.026, 1.162, 0.041, 0.045, "panel")
        m.box(0, 1.357, 0.049, 1.31, 0.069, 0.118, "oak")
        m.decorate(begin, s * cx, s * 4.14, pi if s == 1 else 0)


def transom(f, m):
    # The side windows are open from the top of the sill to the lintel.
    # No player-sized opening is hidden behind an opaque collision proxy.
    a, b, lo, hi = -0.974, 0.974, 1.038, 2.459
    for left, right in ((-4.5, a), (b, 4.5)):
        f.solid_wall(left, right, 0, STORY)
    f.solid_wall(a, b, 0, lo)
    f.solid_wall(a, b, hi, STORY)
    pts = [(a, lo), (b, lo), (b, hi), (a, hi)]
    for i in range(4):
        f.cut(pts[i - 1], pts[i])
    f.trim(0, 2.428, 0.898, lo, 0.186, "stone", -0.466)
    f.trim(0, 2.376, hi, hi + 0.171, 0.124, "stone", -0.42)
    f.trim(0, 8.925, 0.013, 0.417, 0.093, "ashlar")
    for s in (-1, 1):
        f.trim(s * 1.04, 0.132, lo, hi, 0.106)
        f.trim(s * 1.516, 0.759, lo, hi, 0.127, "slats", 0.027, "oak")
        # Narrow shuttered service recesses flank the window.
        f.trim(s * 3.18, 1.164, 0.827, 2.454, 0.061, "slats")
        for y in (0.712, 2.454):
            f.trim(s * 3.18, 1.384, y, y + 0.115, 0.153, "stone")
    x = 4.82 if f.side == 3 else -4.82
    for s in (-1, 1):
        m.solid(f"side-{f.side}-{s + 1}", (x, 1.495, s * 2.71), (0.284, 2.95, 3.456))
    m.solid(f"sill-{f.side}", (x, 0.525, 0), (0.284, 1.01, 2.008))
    m.solid(f"head-{f.side}", (x, 2.72, 0), (0.284, 0.501, 2.008))


def string_course(wall):
    """Mitred underside, ashlar fascia and bevelled cap at the first floor."""
    # Each edge ends at the neighbouring facade's matching diagonal.
    # Keep the original cornice silhouette without capping the stairwell.
    def edge(y, depth):
        half = wall.length / 2 + depth
        return [(-half, STORY + y, depth), (half, STORY + y, depth)]

    inner = edge(-0.08, 0)
    fascia = edge(-0.08, 0.13)
    lip = edge(0.07, 0.17)
    top = edge(0.126, 0)
    wall.face(inner + fascia[::-1], "ashlar")
    wall.face(fascia + lip[::-1], "ashlar")
    wall.face(lip + top[::-1], "stone")


def shell(m):
    style = STYLES[m.style]
    w, d, levels = HOUSES[style]
    vertices, triangles = [], []
    walls = [Street(vertices, triangles, i, w, d, levels * STORY) for i in range(4)]
    for f in walls:
        f.upper = True
        elevation(f, style, levels)
        f.upper = False
        if f.side % 2:
            transom(f, m)
        else:
            portal(f, m)
    roof(walls, style, open_stairwell=True)
    for wall in walls:
        string_course(wall)
    # Portal glazing is already in the room. Street indices are local to the shell.
    base_index = len(m.positions)
    for row in vertices:
        m.positions.append(row[:3])
        m.normals.append(row[3:6])
        m.uv.append(row[6:])
    m.indices.extend(base_index + i for face in triangles for i in face)
    # Tile the entire footprint including the two thresholds.
    for i in range(6):
        for j in range(5):
            x, z = (i - 3) * 1.666, (j - 2.5) * 1.799
            m.quad(
                [
                    (x, 0.016, z),
                    (x, 0.016, z + 1.799),
                    (x + 1.666, 0.016, z + 1.799),
                    (x + 1.666, 0.016, z),
                ],
                "floor",
            )
    for s in (-1, 1):
        for y, h, slot in (
            (0.119, 0.21, "plank"),
            (0.801, 0.061, "brass"),
            (2.676, 0.092, "plank"),
        ):
            m.box(s * 4.612, y, 0, 0.081, h, 8.32, slot)
            for x, width in ((-1.482, 6.18), (4.247, 0.833)):
                m.box(s * x, y, s * 4.116, width, h, 0.076, slot)
