"""Occupied workspaces with clear through-routes, use-worn floors and dedicated equipment."""

from surfaces import (
    HULL,
    FRAME,
    SIGNAL,
    ALLOY,
    PANEL,
    WHITE,
    GLASS,
    COPPER,
    DECK,
)
from dressing import pipe


def cabinet(w, key, x, y, z, width):
    c = w.core
    w.block(key, FRAME, x, y + 0.54, z, width, 1.08, 0.77, "cover")
    c.box(ALLOY, x, y + 1.11, z, width + 0.09, 0.065, 0.86)
    for j in range(3):
        xx = x + (j - 1) * width / 3
        c.box(HULL, xx, y + 0.54, z - 0.40, width / 3 - 0.046, 0.93, 0.037)
        c.box(ALLOY, xx + 0.14, y + 0.91, z - 0.443, 0.23, 0.045, 0.085)


def shelf(w, key, x, y, z, industrial):
    c = w.core
    e = w.detail
    w.collider(key, FRAME, x, y + 1.12, z, 2.5, 2.24, 0.82, "cover")
    if w.slug == "nysa" and key == "nw_sample_lab_stock":
        w.models.append(("env_nysa_spectrometer_01", (x, y, z), 0))
        return
    for side in (-1, 1):
        for face in (-1, 1):
            c.box(ALLOY, x + side * 1.22, y + 1.13, z + face * 0.38, 0.079, 2.26, 0.078)
    for j in range(3):
        yy = y + 0.13 + j * 0.81
        c.box(FRAME, x, yy, z, 2.5, 0.078, 0.84)
        for k in range(3):
            xx = x + (k - 1) * 0.72
            if industrial:
                c.box(HULL, xx, yy + 0.23, z, 0.64, 0.39, 0.57)
                c.box(SIGNAL, xx, yy + 0.31, z - 0.30, 0.48, 0.08, 0.025)
                e.box(ALLOY, xx, yy + 0.19, z - 0.322, 0.20, 0.077, 0.025)
            else:
                c.lathe(
                    GLASS, xx, yy + 0.04, z, [(0, 0.15), (0.36, 0.15), (0.42, 0.11)], 20
                )
                c.lathe(WHITE, xx, yy + 0.46, z, [(0, 0.135), (0.06, 0.135)], 16)
                e.box(WHITE, xx, yy + 0.25, z - 0.146, 0.14, 0.10, 0.018)


def furnish(w):
    c = w.core
    e = w.detail
    for row, (key, x, y, z, width, depth, h) in enumerate(w.rooms):
        # Threshold-to-threshold flooring makes the workroom legible from outside.
        c.box(DECK, x, y + 0.019, z, width - 0.37, 0.038, depth - 0.4)
        for dx in (-1, 1):
            c.box(ALLOY, x + dx * 2.16, y + 0.045, z, 0.09, 0.016, depth - 0.5)
            for k in range(4):
                zz = z + (k / 3 - 0.5) * (depth - 2.0)
                c.box(SIGNAL, x + dx * 2.15, y + 0.057, zz, 0.26, 0.022, 0.55)
        # Three side bays preserve at least four metres through the centre.
        sx = x - width * 0.5 + 2.05
        sz = z + depth * 0.11
        shelf(w, key + "_stock", sx, y, sz, w.slug not in ("nysa", "kairon"))
        cx = x + width * 0.5 - 2.55
        cz = z - depth * 0.29
        cabinet(w, key + "_bench", cx, y, cz, 3.35)
        if w.slug in ("nysa", "kairon"):
            # Microscopy bench with sample wheel, microscope stand and rack of vials.
            c.lathe(
                PANEL,
                cx - 0.62,
                y + 1.15,
                cz,
                [(0, 0.31), (0.09, 0.32), (0.13, 0.26)],
                24,
            )
            c.beam(
                ALLOY,
                (cx - 0.77, y + 1.24, cz),
                (cx - 0.77, y + 1.71, cz + 0.04),
                0.10,
                0.13,
            )
            c.beam(
                HULL,
                (cx - 0.77, y + 1.69, cz + 0.04),
                (cx - 0.45, y + 1.82, cz),
                0.15,
                0.14,
            )
            pipe(c, PANEL, (cx - 0.46, y + 1.75, cz), (cx - 0.35, y + 1.99, cz), 0.075)
            c.box(ALLOY, cx + 0.62, y + 1.22, cz, 1.05, 0.13, 0.49)
            for k in range(6):
                xx = cx + 0.28 + (k % 3) * 0.29
                zz = cz + (k // 3 - 0.5) * 0.23
                c.lathe(
                    GLASS,
                    xx,
                    y + 1.29,
                    zz,
                    [(0, 0.065), (0.32, 0.065), (0.36, 0.052)],
                    12,
                )
                e.lathe(SIGNAL, xx, y + 1.65, zz, [(0, 0.065), (0.052, 0.065)], 12)
        elif w.slug in ("boreas", "umbra", "orison"):
            for k in range(2):
                xx = cx + (k - 0.5) * 1.42
                c.box(PANEL, xx, y + 1.66, cz, 1.17, 0.73, 0.13)
                c.box(GLASS, xx, y + 1.67, cz - 0.083, 1.08, 0.60, 0.042)
                c.plate(xx, y + 1.66, cz - 0.109, 0.96, k + 1)
                e.box(PANEL, xx, y + 1.18, cz - 0.24, 0.82, 0.052, 0.24)
        else:
            # Service case, manifest sheets and one raised instrument display.
            c.box(SIGNAL, cx - 0.74, y + 1.37, cz, 0.76, 0.44, 0.5)
            c.box(FRAME, cx - 0.74, y + 1.61, cz, 0.80, 0.065, 0.53)
            for i in range(4):
                e.box(
                    WHITE,
                    cx + 0.28 + i * 0.05,
                    y + 1.156 + 0.017 * i,
                    cz,
                    0.47,
                    0.016,
                    0.32,
                )
        # Backlit wall graphics, supply cabinet and service risers complete the wall elevation.
        zz = z + depth * 0.5 - 0.26
        xx = x + width * 0.28
        c.box(FRAME, xx, y + h * 0.58, zz, min(width * 0.30, 4.2), 1.15, 0.11)
        c.plate(xx, y + h * 0.56, zz - 0.061, min(width * 0.28, 3.9), row + 1)
        for k in range(3):
            xx = x - width * 0.5 + 0.31 + k * 0.22
            pipe(
                c,
                COPPER,
                (xx, y + 0.21, z + depth * 0.36),
                (xx, y + h - 0.44, z + depth * 0.36),
                0.065,
            )
        # Suspended wayfinding, oriented toward the entry. Lowest edge stays above head height.
        if h > 3.3:
            sign_width = min(4.2, width * 0.36)
            c.box(FRAME, x, y + 2.88, z + depth * 0.17, sign_width, 0.66, 0.13)
            c.plate(x, y + 2.68, z + depth * 0.17 - 0.073, sign_width - 0.12, row + 1)
            for direction in (-1, 1):
                xx = x + direction * sign_width * 0.42
                pipe(
                    c,
                    ALLOY,
                    (xx, y + 3.2, z + depth * 0.17),
                    (xx, y + h - 0.1, z + depth * 0.17),
                    0.025,
                    8,
                )
