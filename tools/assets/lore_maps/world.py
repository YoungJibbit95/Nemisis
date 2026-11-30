"""Architectural kit. Collision comes from the same placements as the visible shells."""

from math import sin, cos, tau, ceil
from random import Random
from geometry import Mesh
from natural_mesh import habitat, ridge
from surfaces import (
    HULL,
    GROUND,
    FRAME,
    STRIP,
    SIGNAL,
    GLASS,
    STONE,
    ALLOY,
    PANEL,
    COPPER,
    RAIN_CONCRETE,
)


class World:
    def __init__(self, spec):
        self.s = spec
        self.slug = spec["slug"]
        self.core, self.detail = Mesh(), Mesh()
        self.rng = Random(self.slug)
        self.boxes = []
        self.models = []
        self.materials = []
        self.rooms = []
        self.keys = set()

    def block(self, key, m, x, y, z, w, h, d, kind="wall"):
        self.core.box(m, x, y, z, w, h, d)
        self.collider(key, m, x, y, z, w, h, d, kind)

    def collider(self, key, m, x, y, z, w, h, d, kind):
        if key in self.keys or min(w, h, d) <= 0:
            raise ValueError(key)
        self.keys.add(key)
        self.boxes.append((key, kind, x, y, z, w / 2, h / 2, d / 2, m))

    def deck(self, key, x, top, z, w, d, m=GROUND, h=0.4):
        self.block(key, m, x, top - h / 2, z, w, h, d, "floor")

    def stairs(self, key, x, y, z, w, rise, run, along_x=False, sign=1):
        count = ceil(rise / 0.25)
        material = RAIN_CONCRETE if key == "upper_lab_stair" else HULL
        for i in range(count):
            h = rise * (i + 1) / count
            p = sign * run * (i + 0.5) / count
            dx, dz = (p, 0) if along_x else (0, p)
            width, depth = (run / count, w) if along_x else (w, run / count)
            self.block(
                f"{key}_{i}", material, x + dx, y + h / 2, z + dz, width, h, depth, "ledge"
            )
            self.core.box(
                SIGNAL,
                x + dx,
                y + h + 0.008,
                z + dz,
                0.085 if along_x else w,
                0.016,
                w if along_x else 0.085,
            )

    def gallery(self, x, y, z, width=38):
        self.deck("gallery", x, y + 3, z, width, 4, HULL)
        for side in (-1, 1):
            self.stairs(
                "gallery_stair" + str(side),
                x + side * (width / 2 + 7),
                y,
                z,
                4,
                3,
                7,
                True,
                -side,
            )
            for i in range(4):
                xx = x + side * (i + 0.3) * width / 8
                self.core.beam(
                    FRAME, (xx, y, z - 1.6), (xx, y + 2.88, z - 1.6), 0.25, 0.25
                )
        self.core.box(STRIP, x, y + 2.89, z - 2.01, width, 0.09, 0.09)

    def room(self, key, x, y, z, w, d, h, row, style):
        c = self.core
        e = self.detail
        wall_material = RAIN_CONCRETE if self.slug == "nysa" else HULL
        self.rooms.append((key, x, y, z, w, d, h))
        door = 4.0
        for side in (-1, 1):
            xx = x + side * w / 2
            self.block(
                f"{key}_side{side}",
                wall_material,
                xx,
                y + h * 0.5,
                z,
                0.36,
                h,
                d,
                "wallrun" if side == -1 else "wall",
            )
            c.box(FRAME, xx + side * 0.21, y + 0.29, z, 0.12, 0.46, d + 0.12)
            for i in range(1, ceil(d / 3)):
                zz = z - d / 2 + i * d / ceil(d / 3)
                c.box(ALLOY, xx + side * 0.21, y + h / 2, zz, 0.12, h - 0.16, 0.14)
            c.box(STRIP, xx + side * 0.224, y + h * 0.71, z, 0.12, 0.065, d - 0.8)
            zz = z + side * d / 2
            for flank in (-1, 1):
                span = (w - door) / 2
                fx = x + flank * (door / 2 + span / 2)
                self.block(
                    f"{key}_face{side}_{flank}", wall_material, fx, y + h / 2, zz, span, h, 0.40
                )
                c.box(
                    FRAME, x + flank * (door / 2 + 0.1), y + 1.45, zz, 0.22, 2.9, 0.70
                )
                c.box(
                    STRIP, x + flank * (door / 2 + 0.23), y + 1.45, zz, 0.08, 2.63, 0.71
                )
                c.box(SIGNAL, fx, y + 0.51, zz, span - 0.3, 0.22, 0.43)
            if h > 3.01:
                self.block(
                    f"{key}_header{side}",
                    FRAME,
                    x,
                    y + (3 + h) / 2,
                    zz,
                    door,
                    h - 3,
                    0.42,
                )
        self.deck(key + "_roof", x, y + h + 0.2, z, w + 0.65, d + 0.65, HULL, 0.2)
        for dx in (-1, 1):
            c.box(FRAME, x + dx * w / 2, y + h + 0.18, z, 0.48, 0.28, d + 0.8)
        c.plate(x - w * 0.32, y + h * 0.56, z - d / 2 - 0.211, min(w * 0.29, 6.2), row)
        # Task lighting, internal beams and ventilation ducts reveal room depth.
        for i in range(1, ceil(d / 4)):
            zz = z - d / 2 + i * d / ceil(d / 4)
            c.box(FRAME, x, y + h - 0.15, zz, w - 0.3, 0.22, 0.20)
            c.box(STRIP, x, y + h - 0.28, zz, w * 0.45, 0.035, 0.28)
        for k in range(3):
            c.box(
                COPPER,
                x - w / 2 + 0.36 + k * 0.15,
                y + h - 0.4,
                z,
                0.12,
                0.13,
                d - 0.55,
            )
        for idx in range(3):
            zz = z + (idx - 1) * d * 0.29
            xx = x + (-1 if idx % 2 == 0 else 1) * (w / 2 - 2.65)
            self.fixture(key + f"_station{idx}", style, xx, y, zz)
        # Silhouette read from the other end of the exterior route.
        vx = x + w * 0.24
        self.block(
            key + "_vent",
            FRAME,
            vx,
            y + h + 0.78,
            z + d * 0.21,
            2.4,
            1.16,
            2.5,
            "cover",
        )
        c.lathe(
            ALLOY,
            vx,
            y + h + 1.36,
            z + d * 0.21,
            [(0, 0.76), (0.13, 0.8), (0.19, 0.73)],
            20,
        )
        for j in range(9):
            e.box(
                PANEL,
                vx - 0.84 + j * 0.21,
                y + h + 1.57,
                z + d * 0.21,
                0.075,
                0.035,
                1.1,
            )

    def fixture(self, key, style, x, y, z):
        c = self.core
        e = self.detail
        if style == "archive":
            self.block(key, PANEL, x, y + 1.25, z, 2.4, 2.5, 0.95, "cover")
            for j in range(9):
                c.box(FRAME, x, y + 0.21 + j * 0.26, z - 0.50, 2.24, 0.20, 0.06)
                for k in range(3):
                    e.box(
                        STRIP,
                        x - 0.90 + k * 0.17,
                        y + 0.21 + j * 0.26,
                        z - 0.542,
                        0.065,
                        0.032,
                        0.018,
                    )
            return
        if style == "pumps":
            self.block(key, FRAME, x, y + 0.31, z, 2.6, 0.62, 1.75, "cover")
            c.lathe(
                SIGNAL,
                x,
                y + 0.61,
                z,
                [(0, 0.72), (0.15, 0.8), (0.23, 0.70), (0.88, 0.66), (1.02, 0.45)],
                24,
            )
            for j in range(8):
                a = tau * j / 8
                e.box(
                    ALLOY,
                    x + 0.66 * cos(a),
                    y + 1.0,
                    z + 0.66 * sin(a),
                    0.09,
                    0.7,
                    0.09,
                )
            c.beam(COPPER, (x, y + 1.47, z), (x + 1.3, y + 1.47, z), 0.26, 0.26)
            self.collider(
                key + "_motor", SIGNAL, x, y + 1.08, z, 1.36, 0.96, 1.32, "cover"
            )
            return
        self.collider(key, HULL, x, y + 0.52, z, 2.7, 1.04, 1.05, "cover")
        c.box(HULL, x, y + 0.99, z, 2.7, 0.15, 1.05)
        for dx in (-0.97, 0.97):
            c.box(FRAME, x + dx, y + 0.45, z, 0.42, 0.90, 0.84)
        c.box(PANEL, x, y + 1.30, z + 0.22, 1.1, 0.55, 0.10)
        c.box(GLASS, x, y + 1.32, z + 0.16, 0.99, 0.43, 0.032)
        for j in range(6):
            e.box(
                STRIP,
                x - 0.4,
                y + 1.16 + j * 0.047,
                z + 0.14,
                0.10 + 0.065 * (j % 3),
                0.018,
                0.012,
            )
        e.box(PANEL, x, y + 1.08, z - 0.20, 0.80, 0.055, 0.28)
        if style == "lab":
            for k in range(4):
                c.lathe(
                    GLASS,
                    x + 0.77 + (k % 2) * 0.17,
                    y + 1.07,
                    z + (k // 2) * 0.26,
                    [(0, 0.075), (0.26, 0.075), (0.30, 0.04), (0.36, 0.04)],
                    12,
                )
        # Seat, stem and swivel foot stay out of the clear central corridor.
        xx = x + 0.80
        zz = z - 1.00
        c.lathe(
            ALLOY, xx, y, zz, [(0, 0.33), (0.06, 0.33), (0.11, 0.07), (0.47, 0.06)], 12
        )
        c.box(PANEL, xx, y + 0.50, zz, 0.54, 0.11, 0.53)
        c.box(SIGNAL, xx, y + 0.80, zz - 0.23, 0.53, 0.49, 0.11)
        self.collider(key + "_seat", PANEL, xx, y + 0.47, zz, 0.55, 0.94, 0.56, "cover")

    def cargo(self, key, x, y, z, w=3, d=1.65, h=1.25):
        c = self.core
        e = self.detail
        self.block(key, SIGNAL, x, y + h / 2, z, w, h, d, "cover")
        for dx in (-1, 1):
            c.box(FRAME, x + dx * w * 0.38, y + h / 2, z, 0.13, h + 0.08, d + 0.08)
            e.box(
                ALLOY,
                x + dx * w * 0.38,
                y + h * 0.71,
                z - d * 0.5 - 0.055,
                0.19,
                0.23,
                0.065,
            )
        c.box(HULL, x, y + h + 0.036, z, w * 0.72, 0.072, d * 0.82)
        e.plate(x, y + h * 0.36, z - d * 0.5 - 0.011, min(1.45, w * 0.61), 3)

    def habitat(self, x, z, h, r):
        habitat(self.core, self.rng, x, z, h, r)

    def ridge(self, x, y, z, r, h, mat=STONE):
        ridge(self.core, self.rng, self.slug, x, y, z, r, h, mat)
