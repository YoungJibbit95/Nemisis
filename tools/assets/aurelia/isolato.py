"""Aurelia courtyard houses in metres. Base centre pivot, Y up, street at -Z."""

import argparse
from hashlib import sha256
from math import cos, pi, sin
from pathlib import Path

import numpy as np
from canopy import pack
from cook import KIT, load_cooker, write_json
from isolato_corte import Corte, add_levels
from isolato_material import texture, uv

HOUSES = {"sienna": (14, 10, 5), "ochre": (10, 9, 4), "vino": (10, 9, 3)}
STORY = 3.05
RECESS = -0.18
SCRIPT = "tools/assets/aurelia/isolato.py"


class Facade:
    """Right, up, out coordinates as seen from this street. Wall plane at out=0."""

    def __init__(self, vertices, triangles, side, width, depth, height):
        self.vertices, self.triangles = vertices, triangles
        self.side = side
        self.length, self.span = (depth, width) if side % 2 else (width, depth)
        self.height = height

    def face(self, points, material, coords=None):
        pos = np.asarray(points, dtype=float)
        x, y, d = pos.T
        z = d + self.span / 2
        world = np.column_stack(
            ((-x, -z, x, z)[self.side], y, (-z, x, z, -x)[self.side])
        )
        normal = np.cross(world[1] - world[0], world[2] - world[0])
        normal /= np.linalg.norm(normal)
        if coords is None:
            coords = [(0, 1), (1, 1), (1, 0), (0, 0)]
        index = len(self.vertices)
        for p, (u, v) in zip(world, coords):
            self.vertices.append((*p, *normal, *uv(material, u, v)))
        self.triangles.append((index, index + 1, index + 2))
        if len(points) == 4:
            self.triangles.append((index, index + 2, index + 3))

    def panel(self, profile, front, material, back=None, sides=None):
        """Extrude a convex CCW profile. Flush applied trims have no hidden cap."""
        cap = [(x, y, front) for x, y in profile]
        self.face(cap, material)
        if back is None:
            return
        base = [(x, y, back) for x, y in profile]
        if back != RECESS and not (back >= RECESS and back <= 0 <= front):
            self.face(base[::-1], sides or material)
        for i in range(len(cap)):
            self.face([base[i - 1], base[i], cap[i], cap[i - 1]], sides or material)

    def trim(self, x, w, lo, hi, d, material="stone", back=0, sides=None):
        a, b = x - w / 2, x + w / 2
        self.panel([(a, lo), (b, lo), (b, hi), (a, hi)], d, material, back, sides)

    def plaster(self, points):
        # Continuous projection across bay boundaries. The other streets crop
        # and reverse the weathering field to vary the distribution of damage.
        u0, u1 = [(0, 1), (0.78, 0.04), (1, 0), (0.21, 0.98)][self.side]
        coords = [
            (u0 + (x / self.length + 0.5) * (u1 - u0), 1 - y / self.height)
            for x, y in points
        ]
        self.face([(x, y, 0) for x, y in points], "lime", coords)

    def fill(self, a, b, lo, hi):
        self.plaster([(a, lo), (b, lo), (b, hi), (a, hi)])

    def reveal(self, a, b):
        self.face([(*a, 0), (*b, 0), (*b, RECESS), (*a, RECESS)], "stone")


def window(f, x, floor, balcony, pattern, style, attic, radius):
    base = floor * STORY
    lo = base + (0.32 if balcony else 1.06 if attic else 0.78)
    hi = base + (2.33 if attic else 2.48)

    a, b = x - radius, x + radius
    f.fill(a, b, base, lo)
    f.fill(a, b, hi, base + STORY)
    corners = [(a, lo), (b, lo), (b, hi), (a, hi)]
    for i in range(4):
        f.reveal(corners[i - 1], corners[i])
    # Recessed paired casements. Some are shut against the sun, others
    # retain only one shutter or are hastily boarded over.
    boarded = pattern == 3 and not balcony
    for s in (-1, 1):
        cx = x + s * radius * 0.5
        f.trim(cx, radius, lo, hi, RECESS, "sky" if pattern % 3 else "dark", None)
        if not floor or balcony:
            f.trim(x + s * (radius - 0.04), 0.08, lo, hi, -0.118, "oak", RECESS)
        f.trim(x + s * (radius + 0.055), 0.11, lo, hi, 0.067)
        if not floor:
            for offset in (0.15, 0.38):
                f.trim(x + s * offset, 0.028, lo, hi, -0.026, "iron", -0.058)
        elif pattern in (0, 1) and not balcony:
            f.trim(
                cx + s * 0.012,
                radius - 0.015,
                lo + 0.01,
                hi - 0.01,
                0.022,
                "slats",
                -0.046,
                "oak",
            )
        elif not boarded and (pattern != 4 or s == 1):
            if isinstance(f, Corte):
                f.hinge = s
            f.trim(
                x + s * (radius * 1.5 + 0.105),
                radius,
                lo + 0.01,
                hi - 0.01,
                0.135,
                "slats",
                0.065,
                "oak",
            )
    f.trim(x, 0.046, lo, hi, -0.102, "oak", RECESS)
    if boarded:
        for i, slope in enumerate((0.21, -0.055, -0.23)):
            y = lo + 0.29 + i * (hi - lo - 0.55) / 2
            f.panel(
                [
                    (a - 0.13 - i * 0.019, y - slope),
                    (b + 0.14 + i * 0.02, y + slope),
                    (b + 0.14 + i * 0.02, y + slope + 0.16),
                    (a - 0.13 - i * 0.019, y - slope + 0.16),
                ],
                0.127 + i * 0.038,
                "oak",
                0.064 - i * 0.006,
            )
    if not balcony:
        f.trim(x, 2 * radius + 0.39, lo - 0.11, lo, 0.204)
    f.trim(x, 2 * radius + 0.28, hi, hi + 0.119, 0.108)
    if floor == 1 or (not floor and style == "sienna"):
        f.trim(x, 2 * radius + 0.48, hi + 0.119, hi + 0.19, 0.177)
        f.trim(x, 0.174, hi - 0.046, hi + 0.148, 0.138, "ashlar")


def portal(f, x, r):

    spring = 1.81

    f.trim(x, 2 * r, 0, spring, RECESS, "door", None)
    for s in (-1, 1):
        edge = x + s * r
        f.reveal((edge, 0 if s == 1 else spring), (edge, spring if s == 1 else 0))
        f.trim(edge + s * 0.11, 0.22, 0, spring, 0.129)
        for y in (0.018, 1.69):
            f.trim(edge + s * 0.11, 0.31, y, y + 0.14, 0.191)
        f.trim(x + s * 0.115, 0.078, 0.82, 1.08, -0.14, "iron", RECESS)
        f.trim(x + s * 0.115, 0.048, 0.88, 1.018, -0.093, "brass", -0.141)
    f.trim(x, 2 * r, 0.001, 0.079, 0.215, "stone", RECESS)
    f.trim(x, 2 * r, spring - 0.055, spring + 0.035, -0.086, "oak", RECESS)

    # Segment the plaster above the semicircle and line the vault with
    # wedge stones. Their inner edges continue the two stone jambs exactly.
    def arc(index, radius):
        angle = index * pi / 13
        return x + radius * cos(angle), spring + radius * sin(angle)

    for i in range(13):
        left, right = arc(i + 1, r), arc(i, r)
        f.plaster([left, right, (right[0], STORY), (left[0], STORY)])
        f.reveal(right, left)
        f.face([(x, spring, RECESS), (*right, RECESS), (*left, RECESS)], "iron")
        crown = i == 6
        outer = r + (0.31 if crown else 0.214)
        inner = r - (0.065 if crown else 0.002)
        f.panel(
            [arc(i, inner), arc(i, outer), arc(i + 1, outer), arc(i + 1, inner)],
            0.196 if crown else 0.141 + 0.008 * (i % 2),
            "stone",
            -0.012,
        )
        if i % 2:
            f.panel(
                [
                    arc(i + 0.065, 0.06),
                    arc(i - 0.065, 0.06),
                    arc(i - 0.065, r),
                    arc(i + 0.065, r),
                ],
                -0.129,
                "brass",
                RECESS,
            )


def balcony(f, x, width):
    y = STORY + 0.32
    f.trim(x, width, y - 0.155, y, 0.79)
    f.trim(x, width - 0.106, y - 0.214, y - 0.155, 0.72, "ashlar")
    for s in (-1, 1):
        f.trim(x + s * (width / 2 - 0.31), 0.21, y - 0.39, y - 0.214, 0.44)
        for d in (0.21, 0.386, 0.562):
            f.trim(
                x + s * (width / 2 - 0.19), 0.025, y, y + 0.937, d, "iron", d - 0.028
            )
        for h in (0.172, 0.92):
            f.trim(
                x + s * (width / 2 - 0.19), 0.042, y + h, y + h + 0.036, 0.738, "iron"
            )
    for h in (0.154, 0.905):
        f.trim(x, width - 0.26, y + h, y + h + 0.052, 0.759, "iron", 0.704)
    posts = round(width / 0.19)
    for i in range(posts + 1):
        px = x + (i / posts - 0.5) * (width - 0.38)
        f.trim(px, 0.029, y, y + 0.934, 0.743, "iron", 0.711)
        if i % 2:
            f.panel(
                [
                    (px, y + 0.37),
                    (px + 0.074, y + 0.53),
                    (px, y + 0.69),
                    (px - 0.074, y + 0.53),
                ],
                0.754,
                "iron",
                0.702,
            )
        elif i not in (0, posts):
            f.trim(px, 0.052, y + 0.47, y + 0.58, 0.749, "brass", 0.705)


def elevation(f, style, floors):
    bays = 5 if f.length == 14 else 3
    # A two-bay service elevation leaves room for a patched blind wall.
    if f.side == 1 and style != "sienna":
        bays = 2
    step = (f.length - 1.08) / bays
    centers = [(i - (bays - 1) / 2) * step for i in range(bays)]
    entrance = {"sienna": 2, "ochre": 0, "vino": 1}[style] if f.side == 0 else bays - 1
    doors = {entrance} if f.side in (0, 2) else set()
    if style == "vino" and f.side == 0:
        doors.add(0)
    if f.side == 0:
        terrace = {"sienna": [1, 2, 3], "ochre": [0], "vino": [1, 2]}[style]
    elif f.side == 2:
        terrace = [0]
    else:
        terrace = []
    for floor in range(floors):
        y = floor * STORY
        left = -f.length / 2
        for i, x in enumerate(centers):
            door = not floor and i in doors
            attic = floor == floors - 1 and style != "vino"
            radius = 0.805 if door else 0.49 if attic else 0.56
            f.fill(left, x - radius, y, y + STORY)
            left = x + radius
            if door:
                portal(f, x, radius)
            else:
                pattern = (i * 5 + floor * 7 + f.side * 3 + floors) % 13
                window(
                    f,
                    x,
                    floor,
                    floor == 1 and i in terrace,
                    pattern,
                    style,
                    attic,
                    radius,
                )
        f.fill(left, f.length / 2, y, y + STORY)
    if terrace:
        balcony(
            f,
            (centers[terrace[0]] + centers[terrace[-1]]) / 2,
            step * (len(terrace) - 1) + 2.02,
        )
    if isinstance(f, Corte):
        f.finish(style, centers, doors, STORY)
    # Continuous plinth, broken only at the two portal jambs.
    start = -f.length / 2 + 0.033
    for i in sorted(doors):
        end = centers[i] - 1.025
        f.trim((start + end) / 2, end - start, 0.003, 0.43, 0.089, "ashlar")
        start = centers[i] + 1.025
    end = f.length / 2 - 0.033
    f.trim((start + end) / 2, end - start, 0.003, 0.43, 0.089, "ashlar")
    if f.side == 0:
        # Gilded lanterns on iron brackets over the street entrances.
        for s in (-1, 1):
            x = centers[entrance] + s * 1.285
            f.trim(x, 0.109, 1.829, 2.185, 0.044, "iron")
            f.trim(x, 0.042, 2.124, 2.171, 0.229, "iron")
            f.trim(x, 0.155, 1.828, 2.132, 0.222, "brass", 0.079)
            for dx in (-0.072, 0, 0.072):
                f.trim(x + dx, 0.015, 1.801, 2.125, 0.23, "iron", 0.217)
            for y in (1.789, 2.101):
                f.trim(x, 0.187, y, y + 0.047, 0.239, "iron", 0.068)
    if style == "vino" and f.side == 0:
        x = centers[2]
        f.trim(x, 2.24, 2.38, 2.959, 0.158, "oak")
        f.trim(x, 2.14, 2.428, 2.91, 0.191, "vinous", 0.156, "brass")
    count = round(f.length / (0.713 if isinstance(f, Corte) else 0.44))
    for i in range(count):
        x = (i + 0.5) * f.length / count - f.length / 2
        f.trim(x, 0.166, f.height - 0.208, f.height - 0.059, 0.263)


def roof(walls, style, *, open_stairwell=False):
    front = walls[0]
    w, d, h = front.length, front.span, front.height

    # Fit the running string courses, cornice and rusticated stone corners
    # as single volumes, so adjacent streets never double their end faces.
    def block(x, z, y, width, depth, height, material="stone"):
        front.trim(
            x,
            width,
            y,
            y + height,
            z + depth / 2 - d / 2,
            material,
            z - depth / 2 - d / 2,
        )

    front.face(
        [(-w / 2, 0, 0), (-w / 2, 0, -d), (w / 2, 0, -d), (w / 2, 0, 0)], "stone"
    )
    # Closed houses use a wrapped corner shell instead of buried stone cubes.
    corners = () if isinstance(front, Corte) else (-w / 2, w / 2)
    for x in corners:
        for z in (-d / 2, d / 2):
            for i, y in enumerate(np.arange(0.03, h - 0.56, 0.445)):
                size = 0.372 if i % 2 else 0.535
                block(
                    x - np.sign(x) * (size / 2 - 0.123),
                    z - np.sign(z) * (size / 2 - 0.123),
                    y,
                    size,
                    size,
                    0.415,
                )
    for y, thick, overhang, material in [
        (STORY - 0.08, 0.15, 0.13, "ashlar"),
        (STORY + 0.07, 0.056, 0.17, "stone"),
        (h - 0.074, 0.132, 0.308, "stone"),
        (h + 0.058, 0.112, 0.376, "oak"),
        (h + 0.17, 0.12, 0.43, "stone"),
    ]:
        if open_stairwell and y < h - STORY:
            # Casa has an open stairwell. Its facade supplies a mitred
            # string course instead of running these slabs through the room.
            continue
        block(0, 0, y, w + 2 * overhang, d + 2 * overhang, thick, material)

    # Hip roof. Both ends converge on the same pair of ridge points.
    rise = {"sienna": 1.55, "ochre": 1.93, "vino": 1.19}[style]
    eave = h + 0.29
    ridge = eave + rise
    half = (w - d) / 2
    for f in walls:
        a = f.length / 2 + 0.43
        b = f.span / 2
        coords = [(0, 1), (1, 1)]
        slope = [(-a, eave, 0.43), (a, eave, 0.43)]
        if f.side % 2:
            slope.append((0, ridge, -b + half))
            coords.append((0.5, 0))
        else:
            slope.extend([(half, ridge, -b), (-half, ridge, -b)])
            coords.extend([(0.5 + 0.5 * half / a, 0), (0.5 - 0.5 * half / a, 0)])
        f.face(slope, "coppi", coords)
    block(0, 0, ridge - 0.052, 2 * half + 0.32, 0.215, 0.156, "oak")
    stacks = {
        "sienna": [(-4.3, 0.4), (3.1, -2.46), (-1.3, 1.93)],
        "ochre": [(2.32, 1.55), (-2.01, -0.36)],
        "vino": [(-2.61, 1.82)],
    }
    for i, (x, z) in enumerate(stacks[style]):
        y = ridge + 0.31 - 0.21 * i
        block(x, z, eave, 0.71, 0.64, y - eave, "ashlar")
        block(x, z, y, 0.86, 0.78, 0.126)
        for offset in (-0.18, 0.18):
            block(x + offset, z, y + 0.126, 0.24, 0.24, 0.32, "oak")
            block(x + offset, z, y + 0.446, 0.29, 0.29, 0.086, "iron")


class StreetHouse(Corte, Facade):
    """Keep the original Facade contract for the open Casa interiors."""


def geometry(style):
    width, depth, floors = HOUSES[style]
    vertices, triangles = [], []
    walls = [
        StreetHouse(vertices, triangles, side, width, depth, floors * STORY)
        for side in range(4)
    ]
    tiers = []
    for wall in walls:
        wall.tiers = tiers
        elevation(wall, style, floors)
    for wall in walls:
        wall.roof = True
    roof(walls, style)
    if len(vertices) >= 65536:
        raise ValueError(f"{style} exceeds the 16-bit index budget")
    return np.array(vertices, dtype="<f4"), np.array(triangles, dtype="<u2"), np.array(tiers)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", required=True, type=Path)
    args = parser.parse_args()
    art = load_cooker(Path(__file__).resolve().parents[1], "architecture")
    records = []
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    for style in HOUSES:
        name = "env_aur_isolato_" + style
        relative = KIT / (name + ".glb")
        vertices, triangles, tiers = geometry(style)
        data, faces, dimensions, sizes = pack(
            art,
            name,
            texture(style, corte=True),
            vertices,
            triangles,
            material_name="Aurelia - " + style,
            metallic_factor=1,
        )
        data, counts = add_levels(data, tiers)
        path = args.output_root / relative
        path.write_bytes(data)
        meta = {
            "id": name,
            "source": SCRIPT,
            "export": relative.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "base_center",
            "dimensions_m": dimensions,
            "collision": "visual_only",
            "sockets": [],
            "lods": [f"{name}_lod{i}" for i in range(3)],
            "index_lod_triangles": counts,
            "triangles": faces,
            "texture_sizes": sizes,
            "license": "Original Nemisis artwork",
            "sha256": sha256(data).hexdigest(),
        }
        write_json(path.with_suffix(".metadata.json"), meta)
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": meta["source"],
                "cooked": meta["export"],
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "architecture",
                    "building",
                    "pbr",
                    "category:Architecture/Townhouses",
                ],
            }
        )
        print(name, faces, dimensions, len(data))
    write_json(args.output_root / "isolato.json", records)


if __name__ == "__main__":
    main()
