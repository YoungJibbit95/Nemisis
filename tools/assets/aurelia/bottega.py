"""Cook original Aurelia streetscape props in metres, Y up and +Z forward."""

import argparse
import hashlib
import io
import math
from pathlib import Path

import numpy as np
from canopy import pack
from cook import KIT, load_cooker, write_json
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/bottega.py"
KINDS = ("market", "planter", "sign")
TILE = 256
UP = np.array([0.0, 1.0, 0.0])

# Tile name, sRGB pigment, roughness, metallic, and surface character.
PALETTES = {
    "market": (
        ("oak", (128, 83, 47), 202, 0, "wood"),
        ("endgrain", (164, 112, 67), 219, 0, "wood"),
        ("iron", (61, 58, 50), 161, 185, "metal"),
        ("brass", (181, 139, 73), 126, 179, "metal"),
        ("citrus", (235, 131, 30), 156, 0, "rind"),
        ("amber", (238, 164, 46), 165, 0, "rind"),
        ("russet", (196, 89, 28), 154, 0, "rind"),
        ("violet", (80, 46, 87), 101, 0, "fruit"),
        ("plum", (103, 53, 106), 115, 0, "fruit"),
        ("green", (82, 103, 45), 179, 0, "leaf"),
        ("linen", (213, 184, 133), 234, 0, "earth"),
    ),
    "planter": (
        ("clay", (169, 80, 49), 217, 0, "clay"),
        ("slip", (204, 123, 80), 192, 0, "clay"),
        ("stained", (119, 68, 46), 228, 0, "clay"),
        ("soil", (78, 60, 42), 241, 0, "earth"),
        ("fern", (79, 119, 53), 178, 0, "leaf"),
        ("jade", (55, 96, 62), 191, 0, "leaf"),
        ("sage", (111, 139, 94), 215, 0, "leaf"),
        ("stem", (75, 100, 46), 208, 0, "leaf"),
        ("rose", (221, 88, 108), 171, 0, "petal"),
        ("carmine", (168, 43, 74), 173, 0, "petal"),
        ("blush", (238, 143, 142), 176, 0, "petal"),
        ("cream", (240, 218, 172), 181, 0, "petal"),
        ("pollen", (222, 155, 44), 211, 0, "earth"),
    ),
    "sign": (
        ("iron", (55, 58, 56), 158, 177, "metal"),
        ("verde", (66, 94, 85), 164, 150, "metal"),
        ("brass", (197, 149, 73), 126, 180, "metal"),
        ("amber", (222, 167, 92), 85, 0, "enamel"),
        ("glass", (244, 202, 121), 88, 0, "enamel"),
        ("paint", (23, 85, 90), 119, 0, "badge"),
        ("enamel", (35, 83, 86), 134, 0, "enamel"),
        ("rust", (119, 64, 46), 206, 75, "metal"),
    ),
}


def emblem():
    """The citrus and the sun. Freehand enamel artwork without a host font."""
    scale = 3
    im = Image.new("L", (TILE * scale, TILE * scale))
    draw = ImageDraw.Draw(im)

    def xy(x, y):
        return round(x * im.width), round(y * im.height)

    def outline(x0, y0, x1, y1, width=0.01):
        draw.ellipse(
            [xy(x0, y0), xy(x1, y1)], outline=255, width=round(width * im.width)
        )

    def stroke(points, width=0.016):
        draw.line(
            [xy(x, y) for x, y in points],
            fill=255,
            width=round(width * im.width),
            joint="curve",
        )

    def lens(a, b, width, bend=0):
        a, b = np.array(a), np.array(b)
        transverse = np.array([-(b - a)[1], (b - a)[0]]) / np.linalg.norm(b - a)
        edge = []
        for side in (-1, 1):
            t = np.linspace(0, 1, 23)[::-side]
            edge.extend(
                xy(
                    *(
                        a
                        + s * (b - a)
                        + math.sin(math.pi * s) * (side * width + bend) * transverse
                    )
                )
                for s in t
            )
        draw.polygon(edge, fill=255)

    outline(0.290, 0.205, 0.710, 0.797, 0.016)
    outline(0.307, 0.230, 0.693, 0.773, 0.006)
    stroke([(0.411, 0.318), (0.463, 0.417), (0.504, 0.517), (0.541, 0.611)], 0.018)
    lens((0.456, 0.414), (0.355, 0.388), 0.043, -0.02)
    lens((0.474, 0.458), (0.576, 0.307), 0.034, 0.025)
    lens((0.504, 0.525), (0.387, 0.502), 0.034, 0.022)
    lens((0.519, 0.551), (0.638, 0.424), 0.040, 0.020)
    draw.ellipse([xy(0.476, 0.550), xy(0.614, 0.707)], fill=255)
    for x in (0.180, 0.820):
        for y in (0.42, 0.58):
            stroke(
                [
                    (x - 0.022, y),
                    (x, y - 0.038),
                    (x + 0.022, y),
                    (x, y + 0.038),
                    (x - 0.022, y),
                ],
                0.009,
            )
        draw.ellipse([xy(x - 0.009, 0.486), xy(x + 0.009, 0.514)], fill=255)
    return (
        np.asarray(im.resize((TILE, TILE), Image.Resampling.LANCZOS), dtype=np.float32)
        / 255
    )


def atlas(kind):
    rng = np.random.default_rng(814073)
    v, u = np.indices((TILE, TILE), dtype=np.float32) / (TILE - 1)

    def noise(w, h):
        im = Image.fromarray(rng.random((h, w), dtype=np.float32) - 0.5)
        return np.asarray(im.resize((TILE, TILE), Image.Resampling.BICUBIC))

    def reduced(field):
        return field.reshape(64, 4, 64, 4).mean(axis=(1, 3))

    color = np.zeros((1024, 1024, 3), dtype=np.uint8)
    orm = np.zeros((256, 256, 3), dtype=np.uint8)
    normal = np.empty_like(orm)
    normal[:] = (128, 128, 255)
    for index, (_, pigment, roughness, metallic, style) in enumerate(PALETTES[kind]):
        broad, mottling, grit = noise(9, 8), noise(36, 31), noise(128, 128)
        shade = 0.99 + 0.17 * broad + 0.09 * mottling
        relief = 0.08 * mottling + 0.06 * grit
        if style == "wood":
            grain = np.sin(102 * u + 3 * np.sin(v * 6) + noise(9, 3) * 10)
            scars = np.clip(-grain - 0.63, 0, 1) * np.clip(2 * v + broad, 0, 1)
            shade += 0.10 * grain - 0.38 * scars + 0.13 * noise(61, 5)
            relief += 0.24 * grain - 0.5 * scars
        elif style == "clay":
            mineral = np.clip(mottling + broad - 0.26, 0, 1)
            rings = np.sin(124 * v + u * 4 + 0.9 * np.sin(u * math.tau))
            shade += 0.21 * mineral - 0.17 * v + 0.036 * rings
            relief += 0.13 * rings + 0.24 * grit
        elif style == "metal":
            oxidation = np.clip(mottling + 0.62 * broad - 0.08, 0, 1)
            shade += 0.15 * grit - 0.49 * oxidation
            relief += 0.27 * grit + 0.24 * oxidation
        elif style == "rind":
            pores = np.clip(noise(95, 74) - 0.22, 0, 1)
            shade += 0.19 * np.sin(math.pi * v) - 0.26 * pores
            relief += 0.17 * pores
        elif style == "fruit":
            longitudinal = np.sin(u * math.tau * 12 + broad * 1.6)
            shade = (
                0.88 + 0.20 * np.sin(math.pi * v) + 0.09 * longitudinal + 0.11 * broad
            )
            relief *= 0.35
        elif style == "leaf":
            midrib = np.exp(-(((u - 0.5) * 55) ** 2)) * (1 - 0.85 * v)
            vein = np.maximum(0, np.cos((v - 0.43 * abs(u - 0.5)) * 70)) ** 9
            shade += 0.30 * midrib + 0.081 * vein
            relief += 0.15 * midrib + 0.07 * vein
        elif style == "petal":
            shade += (v - 0.58) * 0.19 + 0.038 * np.sin(23 * u + 9 * v)
        elif style == "earth":
            relief += 0.38 * grit + 0.11 * mottling
            shade += 0.23 * grit
        elif style in {"enamel", "badge"}:
            shade += 0.055 * np.sin(math.tau * (u * 1.6 + v * 0.8))
            relief *= 0.35
        pixels = shade[:, :, None] * pigment
        if style == "badge":
            gold = emblem() * (1 - 0.58 * (grit + broad > 0.73))
            pixels = pixels * (1 - gold[..., None]) + gold[..., None] * (249, 216, 145)
            relief += 0.15 * gold
        row, col = divmod(index, 4)
        large = np.s_[row * TILE : (row + 1) * TILE, col * TILE : (col + 1) * TILE]
        small = np.s_[row * 64 : (row + 1) * 64, col * 64 : (col + 1) * 64]
        color[large] = np.clip(pixels + 0.5, 0, 255).astype(np.uint8)
        dy, dx = np.gradient(reduced(relief))
        surface = np.stack((-dx * 0.90, -dy * 0.90, np.ones_like(dx)), axis=2)
        surface /= np.linalg.norm(surface, axis=2, keepdims=True)
        normal[small] = np.uint8((surface + 1) * 127.5 + 0.5)
        orm[small][..., 0] = 255
        orm[small][..., 1] = np.clip(
            roughness + 21 * reduced(mottling) + 48 * reduced(relief), 0, 255
        )
        orm[small][..., 2] = metallic

    def encode(data, fmt, **options):
        with io.BytesIO() as stream:
            Image.fromarray(data).save(stream, format=fmt, **options)
            return stream.getvalue()

    return {
        "pigment.jpg": encode(color, "JPEG", quality=94, subsampling=0),
        "surface.png": encode(orm, "PNG"),
        "relief.png": encode(normal, "PNG"),
    }


def unit(vector):
    return vector / np.linalg.norm(vector, axis=-1, keepdims=True)


class Mesh:
    def __init__(self, kind):
        self.vertices = []
        self.faces = []
        self.tiles = {entry[0]: index for index, entry in enumerate(PALETTES[kind])}

    def vertex_batch(self, points, normals, uv, tile):
        row, col = divmod(self.tiles[tile], 4)
        uv = (np.array([col, row]) + 0.08 + 0.84 * uv) / 4
        start = len(self.vertices)
        self.vertices.extend(np.column_stack((points, unit(normals), uv)))
        return start

    def patch(self, points, tile, reverse=False, mapping=None):
        rows, cols = points.shape[:2]
        du, dv = np.gradient(points, axis=(1, 0))
        normals = np.cross(du, dv)
        s, t = np.meshgrid(np.linspace(0, 1, cols), np.linspace(0, 1, rows))
        uv = np.stack((s, t), axis=2) if mapping is None else mapping
        start = self.vertex_batch(
            points.reshape(-1, 3),
            (-normals if reverse else normals).reshape(-1, 3),
            uv.reshape(-1, 2),
            tile,
        )
        a = np.arange(rows * cols).reshape(rows, cols)[:-1, :-1] + start
        b, c, d = a + 1, a + cols, a + 1 + cols
        faces = np.stack((a, b, c, b, d, c), axis=2).reshape(-1, 3)
        self.faces.extend(faces[:, ::-1] if reverse else faces)

    def cap(self, points, normal, tile, uv):
        center = np.mean(points, axis=0)
        start = self.vertex_batch(
            np.vstack((points, center)),
            np.tile(normal, (len(points) + 1, 1)),
            np.vstack((uv, np.mean(uv, axis=0))),
            tile,
        )
        a = np.arange(len(points))
        faces = start + np.column_stack((np.full(len(a), len(a)), a, np.roll(a, -1)))
        if np.dot(np.cross(points[0] - center, points[1] - center), normal) < 0:
            faces = faces[:, ::-1]
        self.faces.extend(faces)

    def board(self, center, size, tile, bevel=0.005):
        """Chamfered board on an X-oriented outline, with six independent face islands."""
        x, y, z = np.asarray(size) * 0.5
        b = bevel
        outline = np.array(
            [
                (-y + b, -z),
                (y - b, -z),
                (y, -z + b),
                (y, z - b),
                (y - b, z),
                (-y + b, z),
                (-y, z - b),
                (-y, -z + b),
            ]
        )
        for i in range(len(outline)):
            a, c = outline[i], outline[(i + 1) % len(outline)]
            edge = np.array([[[-x, *a], [-x, *c]], [[x, *a], [x, *c]]]) + center
            grain_uv = np.array([[[0, 0], [1, 0]], [[0, 1], [1, 1]]])
            self.patch(edge, tile, mapping=grain_uv)
        cap_uv = (outline / (y, z) + 1) * 0.5
        for sign in (-1, 1):
            points = (
                np.column_stack((np.full(len(outline), x * sign), outline)) + center
            )
            self.cap(points, (sign, 0, 0), tile, cap_uv)

    def loft(self, center, profile, tile, *, sides=24, axis=UP, deform=None, ends=True):
        """Stack XZ section rings along a centreline. Profiles list (height, radius)."""
        axis = unit(np.array(axis))
        ref = np.array([1.0, 0.0, 0.0] if abs(axis[0]) < 0.8 else [0.0, 0.0, 1.0])
        x = unit(ref - axis * np.dot(ref, axis))
        z = np.cross(x, axis)
        t = np.linspace(0.0, math.tau, sides + 1)
        circle = np.cos(t)[:, None] * x + np.sin(t)[:, None] * z
        rings = []
        for y, radius in profile:
            ring = np.asarray(center) + y * axis + radius * circle
            if deform:
                ring = deform(ring, y, t, circle)
            rings.append(ring)
        self.patch(np.stack(rings), tile, reverse=True)
        if ends:
            uv = (np.column_stack((np.cos(t[:-1]), np.sin(t[:-1]))) + 1) * 0.5
            for pts, normal in ((rings[0], -axis), (rings[-1], axis)):
                self.cap(pts[:-1], normal, tile, uv)

    def tube(self, path, width, tile, sides=8):
        path = np.asarray(path)
        axis = unit(np.gradient(path, axis=0))
        # Smooth ornamental paths are built in one plane. A perpendicular
        # reference keeps the section from twisting over a tight scroll.
        ref = np.eye(3)[np.argmin(np.max(np.abs(axis), axis=0))]
        right = unit(np.cross(ref, axis))
        around = np.cross(right, axis)
        t = np.linspace(0.0, math.tau, sides + 1)
        offset = (
            np.cos(t)[None, :, None] * right[:, None, :]
            + np.sin(t)[None, :, None] * around[:, None, :]
        )
        width = np.broadcast_to(width, (len(path),))
        self.patch(path[:, None, :] + width[:, None, None] * offset, tile, reverse=True)
        if not np.allclose(path[0], path[-1]):
            uv = (np.column_stack((np.cos(t[:-1]), np.sin(t[:-1]))) + 1) * 0.5
            for ix, sign in ((0, -1), (-1, 1)):
                self.cap(
                    path[ix] + width[ix] * offset[ix, :-1], sign * axis[ix], tile, uv
                )

    def blade(
        self, start, heading, side, length, width, arch, tile, ribs=0, petal=False
    ):
        start, heading, side = (
            np.array(start),
            unit(np.asarray(heading)),
            unit(np.asarray(side)),
        )
        up = unit(np.cross(side, heading))
        if up[1] < 0:
            side = -side
            up = -up
        t = np.linspace(0, 1, 5 if petal else 8)
        s = np.linspace(-1, 1, 3 if petal else 5)
        edge = (0.025 + 0.975 * np.sin(math.pi * t) ** 0.88) * (
            1 + ribs * np.sin(t * 20)
        )
        stem = (
            start
            + length * t[:, None] * heading
            + arch * np.sin(math.pi * t)[:, None] * up
        )
        pts = stem[:, None, :] + width * edge[:, None, None] * s[None, :, None] * side
        pts += (0.23 * width * edge[:, None, None] * (1 - s[None, :, None] ** 2)) * up
        self.patch(pts, tile)
        self.patch(pts - 0.0007 * up, tile, reverse=True)

    def arrays(self):
        if len(self.vertices) >= 65535:
            raise ValueError("Source mesh exceeds its 16-bit index buffer")
        return np.array(self.vertices, dtype="<f4"), np.array(self.faces, dtype="<u2")


def ellipsoid(mesh, center, radius, tile, *, axis=UP, slender=1.0, sides=16, seed=0.0, rings=11):
    """Round, slightly lopsided fruit rather than a scaled primitive sphere."""
    angle = np.linspace(-math.pi * 0.48, math.pi * 0.48, rings)
    profile = [(radius * slender * np.sin(t), radius * np.cos(t)) for t in angle]

    def shape(ring, height, t, radial):
        r = (height / (radius * slender) + 1) / 2
        asymmetry = 0.04 * np.sin(3 * t + seed) * (1 - (2 * r - 1) ** 2)
        return ring + radius * (asymmetry + 0.10 * (1 - r) - 0.10 * r)[
            :, None
        ] * radial * np.sin(math.pi * r)

    mesh.loft(center, profile, tile, sides=sides, axis=axis, deform=shape)


def market(mesh):
    # A portable grocer's display on a pre-existing countertop.
    for z in (-0.299, 0.299):
        mesh.board((0, 0.026, z), (1.25, 0.052, 0.075), "oak")
    for x in np.linspace(-0.55, 0.55, 12):
        mesh.board((x, 0.068, 0), (0.091, 0.037, 0.735), "endgrain")
    for x in (-0.624, 0.624):
        for y, depth in ((0.126, 0.724), (0.202, 0.747)):
            mesh.board((x, y, 0), (0.041, 0.063, depth), "oak")
        for z in (-0.324, 0.324):
            mesh.board((x * 0.97, 0.148, z), (0.065, 0.202, 0.055), "endgrain")
    for z, height in ((0.371, 0.122), (-0.371, 0.187)):
        mesh.board((0, height, z), (1.273, 0.075, 0.039), "oak")
        mesh.board((0, height + 0.065, z), (1.271, 0.049, 0.045), "endgrain")
        for x in (-0.598, 0.598):
            for y in (height, height + 0.065):
                mesh.loft(
                    (x, y, z + math.copysign(0.021, z)),
                    [(0, 0.010), (0.004, 0.009), (0.006, 0.007)],
                    "iron",
                    sides=10,
                    axis=(0, 0, math.copysign(1, z)),
                )
    for x in (-0.14, 0.30):
        mesh.board((x, 0.137, 0), (0.029, 0.097, 0.684), "oak")
    for x, width in ((-0.398, 0.44), (0.077, 0.37), (0.475, 0.25)):
        mesh.board((x, 0.092, 0), (width, 0.018, 0.674), "linen", bevel=0.003)

    rng = np.random.default_rng(12964)
    citrus = [
        (x, 0.148, z)
        for z in np.linspace(-0.264, 0.272, 5)
        for x in np.linspace(-0.543, -0.250, 4)
    ]
    citrus += [
        (-0.51, 0.232, 0.07),
        (-0.391, 0.235, -0.13),
        (-0.305, 0.228, 0.015),
        (-0.410, 0.236, 0.19),
    ]
    for x, y, z in citrus:
        pos = np.array(
            [
                x + rng.uniform(-0.012, 0.012),
                y + rng.uniform(-0.010, 0.012),
                z + rng.uniform(-0.019, 0.019),
            ]
        )
        axis = unit(
            np.array([rng.uniform(-1, 1), rng.uniform(0.72, 1), rng.uniform(-1, 1)])
        )
        radius = rng.uniform(0.040, 0.052)
        ellipsoid(
            mesh,
            pos,
            radius,
            rng.choice(("citrus", "amber", "citrus", "russet")),
            axis=axis,
            slender=1.24,
            seed=rng.uniform(0, math.tau),
            rings=7,
            sides=9,
        )
        top = pos + axis * radius * 1.17
        mesh.loft(
            top,
            [(0, 0.010), (0.006, 0.007), (0.019, 0.004)],
            "green",
            axis=axis,
            sides=5,
        )
        if rng.random() < 0.28:
            mesh.blade(
                top, (0.65, 0.35, 0.50), (0.53, 0, -0.68), 0.105, 0.021, 0.016, "green"
            )

    for i, (x, y, z) in enumerate(
        [
            (-0.038, 0.151, -0.189),
            (0.121, 0.160, -0.207),
            (0.194, 0.169, 0.035),
            (-0.039, 0.156, 0.099),
            (0.122, 0.222, 0.096),
            (0.067, 0.163, 0.25),
        ]
    ):
        center = np.array([x, y, z])
        axis = unit(np.array([(-1) ** i * 0.27, 0.23 + (i % 3) * 0.10, 0.93]))
        radius = 0.054 + 0.007 * (i % 3)
        outline = [
            (-0.108, 0.008),
            (-0.102, 0.031),
            (-0.082, 0.050),
            (-0.046, radius),
            (-0.004, radius * 0.98),
            (0.032, radius * 0.84),
            (0.067, radius * 0.57),
            (0.099, 0.019),
            (0.111, 0.008),
        ]
        across = unit(np.cross(UP, axis))

        def bend(ring, height, angles, radial, across=across, phase=i):
            amount = np.sin(math.pi * (height + 0.108) / 0.219)
            return (
                ring
                + 0.019 * amount * across
                + 0.003 * np.cos(angles * 3 + phase)[:, None] * radial * amount
            )

        mesh.loft(
            center,
            outline,
            "plum" if i % 2 else "violet",
            axis=axis,
            sides=10,
            deform=bend,
        )
        crown = center + 0.101 * axis + 0.005 * across
        mesh.loft(
            crown,
            [
                (-0.016, 0.031),
                (-0.005, 0.028),
                (0.009, 0.017),
                (0.028, 0.009),
                (0.047, 0.007),
            ],
            "green",
            axis=axis,
            sides=9,
        )
        for t in np.linspace(0, math.tau, 6, endpoint=False):
            radial = math.cos(t) * across + math.sin(t) * np.cross(axis, across)
            mesh.blade(
                crown + 0.023 * radial,
                -0.86 * axis + 0.27 * radial,
                np.cross(axis, radial),
                0.053,
                0.012,
                0.008,
                "green",
            )

    # Compact cast balance with a pan and two independent standard weights.
    x, z = 0.470, -0.144
    mesh.loft(
        (x, 0.106, z),
        [
            (0, 0.113),
            (0.015, 0.122),
            (0.033, 0.111),
            (0.044, 0.075),
            (0.057, 0.053),
            (0.074, 0.043),
            (0.081, 0.033),
            (0.165, 0.033),
            (0.177, 0.038),
            (0.198, 0.036),
        ],
        "iron",
        sides=24,
    )
    mesh.loft(
        (x, 0.303, z),
        [
            (0, 0.047),
            (0.015, 0.057),
            (0.022, 0.100),
            (0.040, 0.121),
            (0.050, 0.126),
            (0.055, 0.120),
            (0.040, 0.111),
            (0.030, 0.085),
            (0.024, 0.012),
        ],
        "brass",
        sides=32,
    )
    for wx, wz, r, h in ((0.421, 0.132, 0.034, 0.054), (0.541, 0.182, 0.047, 0.075)):
        mesh.loft(
            (wx, 0.102, wz),
            [
                (0, r),
                (0.016, r),
                (0.019, r * 0.83),
                (h * 0.68, r * 0.66),
                (h * 0.82, r * 0.35),
                (h, r * 0.44),
                (h + 0.006, r * 0.39),
            ],
            "iron",
            sides=10,
        )
        mesh.loft(
            (wx, 0.102 + h + 0.005, wz),
            [(0, r * 0.27), (0.003, r * 0.24)],
            "brass",
            sides=14,
        )


def planter(mesh):
    # Open trough with a rolled scalloped mouth and shallow finger-fluted clay.
    # The inside profile folds underneath the lip and terminates below the soil.
    theta = np.linspace(0, math.tau, 121)
    x = np.sign(np.cos(theta)) * abs(np.cos(theta)) ** 0.45
    z = np.sign(np.sin(theta)) * abs(np.sin(theta)) ** 0.45
    bands = [
        (0.001, 0.573, 0.221, 0.000, 0.000, "stained"),
        (0.025, 0.588, 0.244, 0.000, 0.000, "clay"),
        (0.055, 0.609, 0.257, 0.002, 0.000, "clay"),
        (0.062, 0.627, 0.260, 0.001, 0.000, "slip"),
        (0.081, 0.631, 0.266, 0.002, 0.000, "slip"),
        (0.097, 0.620, 0.260, 0.003, 0.000, "clay"),
        (0.141, 0.650, 0.278, 0.004, 0.000, "clay"),
        (0.225, 0.688, 0.293, 0.008, 0.005, "clay"),
        (0.271, 0.717, 0.314, 0.005, 0.012, "slip"),
        (0.288, 0.744, 0.335, 0.005, 0.013, "slip"),
        (0.313, 0.758, 0.350, 0.006, 0.013, "slip"),
        (0.328, 0.749, 0.343, 0.005, 0.013, "slip"),
        (0.332, 0.732, 0.327, 0.004, 0.013, "clay"),
        (0.310, 0.714, 0.305, 0.004, 0.012, "clay"),
        (0.226, 0.666, 0.260, 0.003, 0.000, "stained"),
    ]
    rings = []
    for y, w, d, flute, scallop, _ in bands:
        ripple = flute * np.cos(theta * 26)
        y = y + scallop * np.cos(theta * 14 + 0.26)
        rings.append(np.column_stack(((w + ripple) * x, y, (d + ripple) * z)))
    # Tile breaks follow actual joints in the moulded clay.
    first = 0
    for end in range(1, len(bands)):
        tile = bands[first][-1]
        if tile != bands[end][-1] or end == len(bands) - 1:
            mesh.patch(np.stack(rings[first : end + 1]), tile, reverse=True)
            first = end
    uv = (np.column_stack((x[:-1], z[:-1])) + 1) * 0.5
    mesh.cap(rings[0][:-1], -UP, "stained", uv)
    mesh.cap(rings[-1][:-1], UP, "soil", uv)

    rng = np.random.default_rng(48136)
    clusters = [
        (-0.57, -0.03),
        (-0.40, 0.11),
        (-0.25, -0.13),
        (-0.12, 0.08),
        (0.06, -0.12),
        (0.22, 0.12),
        (0.40, -0.11),
        (0.52, 0.11),
        (0.61, -0.02),
    ]
    for i, (x, z) in enumerate(clusters):
        start = np.array([x, 0.226, z])
        heading = np.array(
            [
                rng.uniform(-0.093, 0.093),
                rng.uniform(0.26, 0.46),
                rng.uniform(-0.078, 0.078),
            ]
        )
        tip = start + heading
        mesh.tube(
            [start, start + 0.50 * heading - [0.020, 0, 0.020], tip],
            [0.011, 0.008, 0.004],
            "stem",
            sides=7,
        )
        for leaf in range(8):
            angle = (leaf * 2.4 + i * 0.8) % math.tau
            origin = start + heading * (0.11 + (leaf % 4) * 0.13)
            toward = np.array(
                [math.cos(angle), rng.uniform(0.06, 0.61), math.sin(angle)]
            )
            side = np.array([math.sin(angle), 0, -math.cos(angle)])
            length = rng.uniform(0.100, 0.208)
            if abs(x) > 0.49:
                length *= 0.75
            width = length * (0.39 if i % 3 else 0.25)
            mesh.blade(
                origin,
                toward,
                side,
                length,
                width,
                0.044,
                ("fern", "jade", "sage")[(leaf + i) % 3],
                ribs=0.12,
            )
        if i in (0, 3, 5, 8):
            for j in range(2):
                ray = np.array(
                    [(-1) ** j * 0.055, 0.065 - j * 0.020, -0.012 + j * 0.039]
                )
                center = tip + ray
                mesh.tube(
                    [tip - 0.035 * UP, tip + 0.47 * ray, center],
                    [0.004, 0.003, 0.002],
                    "stem",
                    sides=6,
                )
                ellipsoid(mesh, center, 0.018, "pollen", slender=0.46, sides=10)
                for k, angle in enumerate(np.linspace(0, math.tau, 10, endpoint=False)):
                    angle += i + j
                    d = np.array([math.cos(angle), (-1) ** k * 0.09, math.sin(angle)])
                    side = np.array([math.sin(angle), 0, -math.cos(angle)])
                    mesh.blade(
                        center + 0.012 * d,
                        d,
                        side,
                        rng.uniform(0.042, 0.057),
                        0.011,
                        0.013,
                        "cream",
                        petal=True,
                    )
        else:
            for j in range(6):
                angle = j * math.tau / 6 + i
                ray = np.array(
                    [
                        0.032 * math.cos(angle),
                        0.039 + (j % 3) * 0.012,
                        0.032 * math.sin(angle),
                    ]
                )
                center = tip + ray
                mesh.tube(
                    [tip - 0.018 * UP, tip + 0.55 * ray, center],
                    [0.004, 0.003, 0.002],
                    "stem",
                    sides=6,
                )
                petal_color = ("blush", "rose", "carmine")[(i + j) % 3]
                ellipsoid(mesh, center, 0.010, "pollen", slender=0.37, sides=8)
                for k in range(5):
                    a = k * math.tau / 5 + angle
                    d = np.array(
                        [math.cos(a), 0.28 + 0.21 * np.cos(a + angle), math.sin(a)]
                    )
                    mesh.blade(
                        center + 0.005 * d,
                        d,
                        [math.sin(a), 0, -math.cos(a)],
                        rng.uniform(0.024, 0.035),
                        0.014,
                        0.014,
                        petal_color,
                        petal=True,
                    )

    # Low, recurved grey-green rosettes crowd the feet of the taller plants.
    for i, (x, z) in enumerate(
        (
            (-0.48, 0.21),
            (-0.28, -0.20),
            (-0.18, 0.19),
            (0.17, 0.18),
            (0.37, -0.21),
            (0.48, 0.22),
        )
    ):
        for index in range(7):
            angle = index * 2.4 + i
            d = np.array([math.cos(angle), 0.26 + 0.15 * (index % 2), math.sin(angle)])
            side = np.array([-math.sin(angle), 0, math.cos(angle)])
            start = np.array([x, 0.218, z]) + 0.022 * d
            length = rng.uniform(0.092, 0.149)
            mesh.blade(
                start,
                d,
                side,
                length,
                length * 0.29,
                0.046,
                "sage" if index % 3 else "jade",
                ribs=0.056,
            )

    for x, z, direction in ((-0.39, 0.25, 1), (0.38, 0.25, 1), (0.30, -0.24, -1)):
        path = [
            (x, 0.226, z),
            (x - 0.045, 0.340, z + direction * 0.05),
            (x - 0.081, 0.284, z + direction * 0.10),
            (x - 0.126, 0.190, z + direction * 0.108),
            (x - 0.173, 0.133, z + direction * 0.104),
        ]
        mesh.tube(path, [0.006, 0.005, 0.004, 0.003, 0.002], "stem", sides=6)
        for p in path[1:]:
            for dx in (-1, 1):
                mesh.blade(
                    p,
                    (dx, 0.08, direction * 0.60),
                    (direction * 0.60, 0, -dx),
                    0.065,
                    0.028,
                    0.019,
                    "sage",
                    ribs=0.08,
                )


def hanger(mesh):
    # The rear plate's flat bedding face is Z=-.455 before base centering.
    # S-curved wall braces meet the transverse beam at the lantern arm.
    mesh.board((0.015, 0.635, -0.432), (0.178, 0.494, 0.046), "iron", bevel=0.012)
    for x in (-0.037, 0.067):
        for y in (0.456, 0.823):
            mesh.loft(
                (x, y, -0.412),
                [(0, 0.016), (0.011, 0.016), (0.015, 0.013)],
                "brass",
                sides=10,
                axis=(0, 0, 1),
            )
    mesh.tube(
        [
            (0.015, 0.776, -0.417),
            (0.015, 0.779, -0.249),
            (0.015, 0.784, 0.070),
            (0.015, 0.779, 0.304),
        ],
        [0.036, 0.033, 0.031, 0.028],
        "iron",
        sides=12,
    )
    mesh.tube(
        [
            (-0.477, 0.774, 0.253),
            (-0.303, 0.787, 0.263),
            (0.015, 0.785, 0.269),
            (0.267, 0.785, 0.272),
            (0.543, 0.771, 0.275),
            (0.594, 0.742, 0.277),
        ],
        [0.017, 0.025, 0.031, 0.026, 0.027, 0.016],
        "iron",
        sides=10,
    )

    def scroll(center, plane, direction, radius, turns, start, metal, root=None):
        center = np.array(center)
        u = np.array(plane)
        a = np.linspace(0, turns * math.tau, 57)
        r = np.linspace(radius, radius * 0.19, len(a))
        s = start + direction * a
        path = center + (r * np.cos(s))[:, None] * u + (r * np.sin(s))[:, None] * UP
        widths = np.linspace(0.015, 0.0065, len(path))
        if root:
            root = np.array(root)
            end = path[0]
            handle = end - 0.33 * np.linalg.norm(end - root) * unit(path[1] - end)
            shoulder = root + 0.33 * (end - root)
            t = np.linspace(0, 1, 16, endpoint=False)[:, None]
            tail = (
                (1 - t) ** 3 * root
                + 3 * t * (1 - t) ** 2 * shoulder
                + 3 * t**2 * (1 - t) * handle
                + t**3 * end
            )
            path = np.vstack((tail, path))
            widths = np.concatenate((np.linspace(0.019, 0.016, len(tail)), widths))
        mesh.tube(path, widths, metal, sides=8)
        ellipsoid(mesh, path[-1], 0.012, "brass", sides=9)

    scroll(
        (0.015, 0.610, -0.103),
        (0, 0, 1),
        -1,
        0.158,
        1.34,
        2.62,
        "verde",
        root=(0.015, 0.481, -0.420),
    )
    scroll(
        (0.015, 0.664, 0.092),
        (0, 0, 1),
        1,
        0.096,
        1.19,
        2.2,
        "verde",
        root=(0.015, 0.775, 0.222),
    )
    scroll((-0.151, 0.696, 0.272), (1, 0, 0), 1, 0.088, 1.17, 1.47, "iron")
    scroll((0.365, 0.708, 0.275), (1, 0, 0), -1, 0.083, 1.14, 1.57, "verde")
    for x in (-0.472, 0.587):
        mesh.loft(
            (x, 0.773, 0.265),
            [(-0.022, 0.014), (-0.008, 0.022), (0.010, 0.022), (0.023, 0.011)],
            "brass",
            axis=(1, 0, 0),
            sides=12,
        )
    for z in (-0.301, -0.271):
        mesh.loft(
            (0.015, 0.780, z),
            [(-0.009, 0.041), (0.009, 0.041)],
            "brass",
            axis=(0, 0, 1),
            sides=14,
        )

    # A double-sided sign with ornamental cartouche outline and rolled brass edge.
    center = np.array([-0.110, 0.400, 0.270])
    contour = np.array(
        [
            (0, 0.218),
            (0.108, 0.211),
            (0.194, 0.194),
            (0.252, 0.162),
            (0.303, 0.137),
            (0.365, 0.132),
            (0.398, 0.112),
            (0.404, 0.085),
            (0.392, 0.050),
            (0.381, 0.000),
            (0.392, -0.048),
            (0.379, -0.080),
            (0.335, -0.108),
            (0.283, -0.116),
            (0.234, -0.137),
            (0.184, -0.169),
            (0.097, -0.186),
            (0, -0.203),
        ]
    )
    contour = np.vstack((contour, contour[-2:0:-1] * [-1, 1]))
    for side in (-1, 1):
        outline = contour * 0.94
        points = (
            np.column_stack((outline, np.full(len(outline), side * 0.019))) + center
        )
        uv = 0.5 + outline * np.array([side / 0.83, -1 / 0.505])
        # Triangles radiate from the hub so the badge artwork remains planar.
        mesh.cap(points, (0, 0, side), "paint", uv)
    closed = np.vstack((contour, contour[0]))
    rims = [
        np.column_stack((closed * scale, np.full(len(closed), depth))) + center
        for depth, scale in (
            (-0.020, 0.94),
            (-0.015, 0.99),
            (-0.005, 1),
            (0.006, 1),
            (0.017, 0.99),
            (0.021, 0.94),
        )
    ]
    mesh.patch(np.asarray(rims), "brass", reverse=True)
    for side in (-1, 1):
        for x in (-0.305, 0.305):
            mesh.loft(
                center + [x, 0.077, 0.019 * side],
                [(0, 0.012), (0.007, 0.010), (0.009, 0.007)],
                "brass",
                axis=(0, 0, side),
                sides=9,
            )
    for x in (-0.360, 0.138):
        hook = np.linspace(0, math.tau, 29)
        mesh.tube(
            np.column_stack(
                (
                    np.full_like(hook, x),
                    0.716 + 0.052 * np.cos(hook),
                    0.270 + 0.025 * np.sin(hook),
                )
            ),
            0.0085,
            "iron",
            sides=7,
        )
        mesh.tube(
            np.column_stack(
                (
                    x + 0.021 * np.sin(hook),
                    0.624 + 0.065 * np.cos(hook),
                    np.full_like(hook, 0.270),
                )
            ),
            0.0080,
            "verde",
            sides=7,
        )

    # Lantern shares the beam. Captive rings, spun bronze roof and frame
    # taper into an acorn finial; textured golden glass stays opaque in Studio.
    x, z = 0.496, 0.277
    a = np.linspace(0, math.tau, 33)
    for y, r, side in ((0.735, 0.041, 1), (0.686, 0.030, -1)):
        path = np.column_stack(
            (
                x + r * np.cos(a) * (side > 0),
                y + r * np.sin(a),
                z + r * np.cos(a) * (side < 0),
            )
        )
        mesh.tube(path, 0.009, "iron", sides=8)
    mesh.loft(
        (x, 0.609, z),
        [
            (0, 0.091),
            (0.015, 0.106),
            (0.029, 0.095),
            (0.055, 0.058),
            (0.067, 0.041),
            (0.081, 0.024),
            (0.084, 0.014),
        ],
        "verde",
        sides=8,
    )
    mesh.loft(
        (x, 0.605, z), [(0, 0.099), (0.008, 0.102), (0.016, 0.099)], "brass", sides=8
    )
    mesh.loft(
        (x, 0.341, z),
        [(0, 0.058), (0.018, 0.064), (0.246, 0.085), (0.267, 0.091)],
        "glass",
        sides=8,
    )
    mesh.loft(
        (x, 0.316, z),
        [(0, 0.043), (0.012, 0.065), (0.027, 0.069), (0.039, 0.065)],
        "verde",
        sides=8,
    )
    for angle in np.linspace(0, math.tau, 8, endpoint=False):
        d = np.array([math.cos(angle), 0, math.sin(angle)])
        p = np.array([x, 0.352, z])
        mesh.tube(
            [
                p + 0.061 * d,
                p + 0.076 * d + [0, 0.128, 0],
                p + 0.091 * d + [0, 0.255, 0],
            ],
            [0.007, 0.006, 0.008],
            "iron",
            sides=7,
        )
        mid = p + 0.083 * d + [0, 0.190, 0]
        across = np.cross(d, UP)
        mesh.tube(
            [mid - 0.019 * across, mid + 0.018 * UP, mid + 0.019 * across],
            [0.0032, 0.0042, 0.0032],
            "brass",
            sides=6,
        )
    mesh.loft(
        (x, 0.282, z),
        [(0, 0.010), (0.012, 0.020), (0.023, 0.024), (0.029, 0.033), (0.043, 0.047)],
        "brass",
        sides=14,
    )
    ellipsoid(mesh, (x, 0.274, z), 0.015, "verde", slender=1.2, sides=12)


def geometry(kind):
    mesh = Mesh(kind)
    {"market": market, "planter": planter, "sign": hanger}[kind](mesh)
    return mesh.arrays()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    architecture = load_cooker(HERE.parent, "architecture")
    args.output_root.joinpath(KIT).mkdir(parents=True, exist_ok=True)
    records = []
    for kind in KINDS:
        name = f"env_aur_bottega_{kind}"
        vertices, triangles = geometry(kind)
        payload, faces, dimensions, sizes = pack(
            architecture,
            name,
            atlas(kind),
            vertices,
            triangles,
            material_name=f"Aurelia bottega {kind}",
            metallic_factor=1,
        )
        relative = KIT / f"{name}.glb"
        path = args.output_root / relative
        path.write_bytes(payload)
        write_json(
            path.with_suffix(".metadata.json"),
            {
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
                "lods": [],
                "triangles": faces,
                "texture_sizes": sizes,
                "license": "Original Nemisis artwork",
                "sha256": hashlib.sha256(payload).hexdigest(),
            },
        )
        records.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": relative.as_posix(),
                "streamable": True,
                "priority": 40,
                "estimated_bytes": len(payload),
                "tags": [
                    "environment",
                    "aurelia",
                    "original",
                    "market",
                    "pbr",
                    "category:Props/Street",
                ],
            }
        )
        print(name, faces, dimensions, len(payload), flush=True)
    write_json(args.output_root / "catalog-rows.json", records)


if __name__ == "__main__":
    main()
