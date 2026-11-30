"""Walkable rock shelves and rain-cut service tracks in the Nysa wetland basin.

World coordinates are metres. A continuous visible crest follows the narrow KCC
support treads. Their centres coincide; the largest height difference at either
edge is half a tread rise (12.5 cm).
"""

from dataclasses import dataclass
from math import ceil, cos, hypot, pi, sin
from random import Random

from surfaces import DECK, GRAVEL, GROUND, HULL, STONE, WET_MUD


@dataclass(frozen=True)
class Shelf:
    name: str
    across_z: bool
    start: float
    end: float
    centre: float
    height: float
    summit_length: float
    half_width: float
    bend: float

    def xyz(self, along, y, offset):
        return (offset, y, along) if self.across_z else (along, y, offset)

    def section(self, along):
        span = self.end - self.start
        u = (along - self.start) / span
        grade = (span - self.summit_length) * 0.5
        rise = max(0.0, min(1.0, (along - self.start) / grade, (self.end - along) / grade))
        centre = self.centre + self.bend * sin(2 * pi * u) + 0.65 * sin(4 * pi * u)
        width = self.half_width + 0.60 * sin(3 * pi * u) + 0.30 * cos(6 * pi * u)
        return centre, width, self.height * rise

    def treads(self):
        count = ceil(self.height / 0.25)
        run = (self.end - self.start - self.summit_length) * 0.5
        ends = [self.start + run * i / count for i in range(count + 1)]
        # Several strips on the summit follow the turning crest instead of
        # putting a wide flat collision rectangle across a curved footpath.
        left = ends[-1]
        segments = ceil(self.summit_length / 2)
        ends.extend(left + self.summit_length * i / segments for i in range(1, segments + 1))
        left = ends[-1]
        ends.extend(left + run * i / count for i in range(1, count + 1))
        return zip(ends, ends[1:])


SHELVES = (
    Shelf("north_levee", False, -28, 34, 40, 4.5, 9, 4.7, 2.0),
    Shelf("basalt_saddle", False, -65, 9, -42, 6.0, 12, 5.2, -2.4),
    Shelf("east_spur", True, -26, 24, 63, 3.0, 8, 4.0, 1.6),
)


def surface_height(x, z):
    """Visible height for small terrain dressing. Use the centre lane for tall plants."""
    for shelf in SHELVES:
        along, offset = (z, x) if shelf.across_z else (x, z)
        if shelf.start <= along <= shelf.end:
            centre, width, height = shelf.section(along)
            distance = abs(offset - centre)
            if distance <= width:
                return height
            if distance < width + 0.85:
                return height * (1 - (distance - width) / 0.85)
    return 0.0


def strip(mesh, material, points, uv_scale=2.6):
    # Project into the dominant plane in metres so UVs stay continuous across
    # the small strips, even along vertical scarp faces.
    a, b, c, _ = points
    ab = [b[i] - a[i] for i in range(3)]
    ac = [c[i] - a[i] for i in range(3)]
    n = [
        ab[1] * ac[2] - ab[2] * ac[1],
        ab[2] * ac[0] - ab[0] * ac[2],
        ab[0] * ac[1] - ab[1] * ac[0],
    ]
    axis = max(range(3), key=lambda k: abs(n[k]))
    if abs(n[axis]) < 1e-7:
        return
    u, v = ((2, 1), (0, 2), (0, 1))[axis]
    uv = [(p[u] / uv_scale, -p[v] / uv_scale) for p in points]
    mesh.quad(material, *points, uv)


def sculpt_shelf(w, shelf):
    def profile(along):
        center, width, h = shelf.section(along)
        # Broken basalt bed, a band of wet sediment and a gravel footpath.
        layers = (
            (-width - 0.85, 0.003),
            (-width - 0.40, h * 0.39 + 0.008),
            (-width - 0.18, h * 0.68 + 0.012),
            (-width, h + 0.015),
            (-1.60, h + 0.021),
            (1.60, h + 0.021),
            (width, h + 0.015),
            (width + 0.18, h * 0.68 + 0.012),
            (width + 0.40, h * 0.39 + 0.008),
            (width + 0.85, 0.003),
        )
        return [shelf.xyz(along, y, center + offset) for offset, y in layers]

    mat = (GROUND, STONE, STONE, WET_MUD, GRAVEL, WET_MUD, STONE, STONE, GROUND)
    for index, (left, right) in enumerate(shelf.treads()):
        midpoint = (left + right) * 0.5
        center, width, height = shelf.section(midpoint)
        x, _, z = shelf.xyz(midpoint, 0, center)
        length = right - left
        dx, dz = (width * 2, length) if shelf.across_z else (length, width * 2)
        key = f"{shelf.name}_{index}"
        if left <= (shelf.end + shelf.start) / 2 < right:
            key = shelf.name + "_crest"
        w.collider(key, GROUND, x, height / 2, z, dx, height, dz, "floor")
        a, b = profile(left), profile(right)
        for j, surface in enumerate(mat):
            points = [a[j], a[j + 1], b[j + 1], b[j]]
            strip(w.core, surface, points[::-1] if shelf.across_z else points)


# The first and last points of each track sit clear of the architecture's
# 4 m doorways. All widths below describe the wearing course, in metres.
TRACKS = (
    (
        "sample_boardwalk",
        3.2,
        DECK,
        ((-44, 33.9), (-44, 29.6), (-40, 24.8), (-35, 19.5), (-30, 18), (-22, 22), (-19.6, 23)),
    ),
    (
        "sample_return",
        3.6,
        GRAVEL,
        ((-44, 50.1), (-44, 54.3), (-36, 55), (-29, 51), (-31, 46), (-28, 40)),
    ),
    ("wetland_loop", 3.5, GRAVEL, ((34, 40), (40, 39.2), (50, 36.7), (58, 30), (63, 24))),
    (
        "pump_spillway",
        3.6,
        WET_MUD,
        ((46, -32), (45.8, -26), (40.5, -21.8), (35.5, -23.2), (30.0, -22.1), (29, -20.6)),
    ),
    (
        "pump_return",
        3.2,
        GRAVEL,
        ((46, -48.2), (46, -52.5), (37, -53.5), (27, -50.2), (17, -46.5), (9, -42)),
    ),
    (
        "east_track",
        3.2,
        GRAVEL,
        ((63, -26), (62.7, -33), (58.9, -39.5), (58.3, -46.5), (53.5, -51.2), (46, -52.5)),
    ),
    (
        "root_pass",
        4.2,
        WET_MUD,
        (
            (-65, -42),
            (-68, -34),
            (-68.7, -18),
            (-65.6, -5),
            (-60, 5),
            (-55, 13),
            (-55, 19),
            (-50.2, 22.2),
            (-44, 23),
            (-40, 24.8),
        ),
    ),
    (
        "south_connector",
        3.0,
        GRAVEL,
        (
            (9, -42),
            (11.6, -34),
            (18, -30.8),
            (24, -30.4),
            (26.5, -29.2),
            (28.2, -26.5),
            (29, -22),
            (29, -20.6),
        ),
    ),
)


def track(mesh, route, width, mat, rng):
    # One continuous mitered ribbon per route avoids coplanar overlapping
    # corner polygons and keeps the margins visibly worn and irregular.
    edges = []
    distance = 0
    fine = [route[0]]
    for a, b in zip(route, route[1:]):
        pieces = ceil(hypot(b[0] - a[0], b[1] - a[1]) / 2)
        fine.extend(
            (a[0] + (b[0] - a[0]) * k / pieces, a[1] + (b[1] - a[1]) * k / pieces)
            for k in range(1, pieces + 1)
        )
    for i, (x, z) in enumerate(fine):
        a, b = fine[max(0, i - 1)], fine[min(i + 1, len(fine) - 1)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        norm = hypot(dx, dz)
        left, right = (width * 0.5 * rng.uniform(0.90, 1.1) for _ in range(2))
        y = 0.027 if mat == DECK else 0.019
        if i:
            distance += hypot(x - fine[i - 1][0], z - fine[i - 1][1])
        edges.append(
            (
                (x - dz * left / norm, y, z + dx * left / norm),
                (x + dz * right / norm, y, z - dx * right / norm),
                distance,
            )
        )
    for (left, right, u), (next_left, next_right, v) in zip(edges, edges[1:]):
        mesh.quad(
            mat,
            left,
            next_left,
            next_right,
            right,
            ((0, u / 3), (0, v / 3), (width / 3, v / 3), (width / 3, u / 3)),
        )


def splitters(w):
    # Eroded retaining walls create distinct openings between the outer ways
    # and the lab district. Each stone mass has an individually fitted proxy.
    retaining = (
        (-46, 17.1, 11.5, 1.35, 1.85),
        (-33, 27.5, 9.5, 1.25, 1.46),
        (-18.2, 32.0, 8.3, 1.65, 2.22),
        (7, 30.6, 8.7, 1.3, 1.84),
        (32.8, 24.6, 1.7, 8.7, 2.05),
        (47.1, 9.2, 1.52, 10.2, 1.56),
        (50.5, -12.4, 1.4, 8.1, 2.1),
        (32.0, -30.0, 8.1, 1.36, 1.73),
        (18.0, -37.8, 1.65, 7.2, 2.13),
        (-17, -30.5, 10.1, 1.8, 1.63),
        (-40.0, -26.3, 10.8, 1.75, 2.1),
        (-52, -13.1, 1.65, 9.0, 1.85),
    )
    for i, (x, z, dx, dz, height) in enumerate(retaining):
        key = f"retaining_{i}"
        along_x = dx > dz
        w.collider(key, STONE, x, height / 2, z, dx, height, dz, "cover")
        length, width = (dx, dz) if along_x else (dz, dx)
        rng = Random(740 + i)
        sections = ceil(length / 1.4)

        def vertex(d, h, side):
            return (x + d, h, z + side) if along_x else (x + side, h, z + d)

        rings = []
        for section in range(sections + 1):
            d = length * (section / sections - 0.5)
            h = height - rng.uniform(0, 0.11)
            lean = rng.uniform(-0.06, 0.06)
            rings.append(
                [
                    vertex(d, 0, -width * 0.5),
                    vertex(d, h * 0.38, -width * 0.52),
                    vertex(d, h - 0.14, -width * 0.48 + lean),
                    vertex(d, h, -width * 0.39 + lean),
                    vertex(d, h, width * 0.39 + lean),
                    vertex(d, h - 0.14, width * 0.48 + lean),
                    vertex(d, h * 0.38, width * 0.52),
                    vertex(d, 0, width * 0.5),
                ]
            )
        colors = (STONE, STONE, HULL, GROUND, HULL, STONE, STONE)
        for a, b in zip(rings, rings[1:]):
            for j, surface in enumerate(colors):
                pts = [a[j], a[j + 1], b[j + 1], b[j]]
                strip(w.core, surface, pts if along_x else pts[::-1])
        # End faces expose the block where the service track breaks through.
        for ring, rev in ((rings[0], True), (rings[-1], False)):
            for j in range(3):
                pts = [ring[j], ring[j + 1], ring[-2 - j], ring[-1 - j]]
                strip(w.core, STONE, pts[::-1] if rev == along_x else pts)


def build(w):
    for shelf in SHELVES:
        sculpt_shelf(w, shelf)
    for name, width, material, points in TRACKS:
        track(w.core, points, width, material, Random(name))
    splitters(w)
