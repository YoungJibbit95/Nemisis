"""Playable research outposts and a second floor for Nysa, in world metres."""

from math import pi
from random import Random

from dressing import pipe
from natural_mesh import leaf
from surfaces import ALLOY, COPPER, FRAME, FROND, GLASS, HULL, LEAF, PANEL, SIGNAL, STRIP, WHITE


def hanging_growth(mesh, x, z, top, width, outward, seed):
    """Individual trailing stems and leaves on the outside of a rain facade."""
    rng = Random(seed)
    for i in range(17):
        xx = x - width * 0.47 + width * (i + 0.5) / 17
        if abs(xx - x) < 2.8:
            continue
        length = rng.uniform(0.8, 2.8)
        tip_x = xx + rng.uniform(-0.32, 0.32)
        face_z = z + outward * rng.uniform(0.10, 0.20)
        mesh.beam(COPPER, (xx, top, face_z), (tip_x, top - length, face_z), 0.035, 0.035)
        for j in range(4):
            t = (j + 0.5) / 4
            yy = top - length * t
            branch_x = xx + (tip_x - xx) * t
            angle = (0 if j % 2 else pi) + outward * rng.uniform(0.2, 0.8)
            leaf(mesh, FROND if j % 3 == 0 else LEAF, (branch_x, yy, face_z),
                 angle, rng.uniform(0.28, 0.49), rng.uniform(-0.44, -0.16))


def washing_station(w, x, y, z):
    """Inset wash basin and articulated taps on an existing lab counter."""
    c = w.core
    c.box(ALLOY, x, y + 1.08, z, 0.92, 0.045, 0.65)
    c.box(PANEL, x, y + 1.105, z, 0.72, 0.018, 0.42)
    for side in (-1, 1):
        c.box(WHITE, x + side * 0.41, y + 1.145, z, 0.08, 0.08, 0.66)
    pipe(c, ALLOY, (x, y + 1.13, z + 0.23), (x, y + 1.53, z + 0.23), 0.035, 8)
    pipe(c, ALLOY, (x, y + 1.53, z + 0.23), (x, y + 1.53, z - 0.07), 0.035, 8)
    pipe(c, ALLOY, (x, y + 1.53, z - 0.07), (x, y + 1.41, z - 0.07), 0.035, 8)
    for side in (-1, 1):
        c.lathe(SIGNAL, x + side * 0.26, y + 1.13, z + 0.23,
                [(0, 0.065), (0.055, 0.065), (0.08, 0.04)], 8)


def partition(w, key, x, y, z, depth):
    """A short screen divides work bays while keeping the central route open."""
    w.block(key, HULL, x, y + 1.35, z, 0.28, 2.70, depth, "wall")
    w.core.box(FRAME, x, y + 2.72, z, 0.33, 0.08, depth + 0.10)
    for side in (-1, 1):
        w.core.box(ALLOY, x, y + 1.30, z + side * depth * 0.48, 0.36, 2.56, 0.10)
    w.detail.box(GLASS, x + 0.15, y + 1.85, z, 0.03, 0.72, depth * 0.63)


def sample_freezer(w, key, x, z):
    """The Blender module snaps to this floor pivot and shares the existing cover."""
    w.models.append(("env_nysa_sample_vault_01", (x, 0, z), 180))
    w.collider(key, FRAME, x, 1.25, z, 1.9, 2.5, 1.0, "cover")


def utility_lockers(w, key, x, z):
    """Protective-clothing locker bank with separately articulated door details."""
    c = w.core
    w.block(key, FRAME, x, 1.15, z, 2.4, 2.3, 0.8, "cover")
    for j in range(3):
        xx = x + (j - 1) * 0.76
        c.box(HULL, xx, 1.17, z - 0.41, 0.70, 2.15, 0.04)
        c.box(ALLOY, xx + 0.20, 1.20, z - 0.44, 0.05, 0.23, 0.04)
        for k in range(4):
            c.box(PANEL, xx, 1.91 - k * 0.08, z - 0.435, 0.38, 0.025, 0.02)
        c.box(SIGNAL, xx, 0.37, z - 0.44, 0.58, 0.055, 0.025)


def sample_bench_details(w):
    """Working tools remain on the existing west counter and the back wall."""
    c, e = w.core, w.detail
    # Microscope with focusing wheel, specimen stage and angled ocular.
    c.box(PANEL, -52.05, 1.13, 45.77, 0.32, 0.10, 0.30)
    pipe(c, ALLOY, (-52.16, 1.18, 45.81), (-52.16, 1.58, 45.81), 0.045, 8)
    c.box(FRAME, -52.03, 1.39, 45.78, 0.27, 0.055, 0.22)
    pipe(c, HULL, (-52.16, 1.56, 45.81), (-51.95, 1.72, 45.81), 0.075, 10)
    pipe(c, PANEL, (-51.95, 1.72, 45.81), (-51.87, 1.85, 45.81), 0.055, 10)
    c.lathe(ALLOY, -52.18, 1.43, 45.66, [(0, .065), (.045, .065)], 10)

    # Desk lamp with two bent arms and a shaded task-light housing.
    c.lathe(FRAME, -52.24, 1.08, 46.24, [(0, .11), (.055, .11), (.10, .07)], 10)
    pipe(c, ALLOY, (-52.24, 1.18, 46.24), (-52.24, 1.61, 46.24), .025, 8)
    pipe(c, ALLOY, (-52.24, 1.61, 46.24), (-51.96, 1.80, 46.16), .025, 8)
    pipe(c, ALLOY, (-51.96, 1.80, 46.16), (-51.75, 1.76, 46.02), .025, 8)
    c.lathe(FRAME, -51.75, 1.66, 46.02, [(0, .15), (.07, .14), (.15, .055)], 12)
    c.lathe(WHITE, -51.75, 1.645, 46.02, [(0, .10), (.02, .10)], 12)

    # Six capped sample tubes sit in individual bores in the portable tray.
    c.box(PANEL, -50.73, 1.105, 45.72, .49, .06, .32)
    for j in range(6):
        xx = -50.89 + (j % 3) * .16
        zz = 45.64 + (j // 3) * .16
        c.lathe(GLASS, xx, 1.14, zz, [(0, .035), (.20, .035), (.23, .025)], 8)
        c.lathe(SIGNAL if j % 2 else WHITE, xx, 1.37, zz,
                [(0, .036), (.035, .036)], 8)
        e.box(WHITE, xx, 1.25, zz - .037, .048, .06, .009)

    # A small shelf sits above the line of sight and does not narrow the bays.
    c.box(FRAME, -49.65, 2.28, 48.70, 1.30, .07, .40)
    for xx in (-50.18, -49.12):
        c.box(ALLOY, xx, 2.20, 48.74, .07, .19, .30)
    for j in range(4):
        xx = -50.10 + j * .30
        c.box(HULL if j % 2 else PANEL, xx, 2.46, 48.70, .23, .31, .25)
        e.box(SIGNAL, xx, 2.49, 48.56, .15, .035, .02)

    # Fixed small stool is offset from the central doorway-to-doorway route.
    x, z = -49.50, 44.50
    w.collider("nw_lab_stool", PANEL, x, .26, z, .46, .52, .46, "cover")
    c.lathe(ALLOY, x, 0.03, z, [(0, .22), (.04, .22), (.08, .05), (.44, .05)], 10)
    c.lathe(PANEL, x, .47, z, [(0, .24), (.08, .24), (.10, .21)], 12)


def repair_bench_details(w):
    """Small clamp, hand tools and parts tray on the utility laboratory bench."""
    c = w.core
    x, z = 52.45, -44.06
    c.box(FRAME, x + .55, 1.17, z, .48, .13, .28)
    c.box(ALLOY, x + .55, 1.30, z, .35, .14, .24)
    c.box(PANEL, x + .55, 1.40, z - .06, .30, .10, .05)
    pipe(c, ALLOY, (x + .55, 1.32, z - .14), (x + .55, 1.32, z - .32), .035, 8)
    c.box(PANEL, x - .68, 1.15, z + .02, .56, .06, .36)
    for j in range(3):
        xx = x - .85 + j * .16
        c.lathe(ALLOY, xx, 1.19, z + .02, [(0, .042), (.045, .042)], 8)
    for j in range(2):
        xx = x - .02 + j * .16
        pipe(c, ALLOY, (xx, 1.17, z - .20), (xx + .07, 1.17, z + .11), .022, 8)


def facade(w, x, y, z, width, height, side, seed):
    """Draining facade strips, frames, canopy growth and suspended cable."""
    c = w.core
    front = z + side * 0.24
    for k in range(6):
        xx = x + (k / 5 - 0.5) * (width - 1.3)
        if abs(xx - x) < 2.5:
            continue
        c.box(FRAME, xx, y + height * 0.56, front, 0.18, height * 0.82, 0.16)
        c.box(PANEL, xx, y + height * 0.25, front + side * 0.08, 0.34, 0.5, 0.10)
    pipe(c, COPPER, (x - width * 0.44, y + height - 0.35, front),
         (x + width * 0.44, y + height - 0.35, front), 0.055, 8)
    hanging_growth(c, x, front + side * 0.08, y + height - 0.1, width, side, seed)


def build(w):
    """Add two ground-level POIs and the occupied storey above the field laboratory."""
    if w.slug != "nysa":
        return

    # Both outposts have 4 m central doors on the north and south sides. Their
    # furniture and later dress pass leave the corridor between those doors open.
    w.room("nw_sample_lab", -44, 0, 42, 20, 14, 4.4, 1, "lab")
    w.room("se_utility_lab", 46, 0, -40, 18, 14, 4.2, 2, "lab")
    for key, x, z in (("nw_sample_lab", -44, 42), ("se_utility_lab", 46, -40)):
        partition(w, key + "_west_screen", x - 3.6, 0, z + 2.1, 2.8)
        partition(w, key + "_east_screen", x + 3.6, 0, z - 2.1, 2.8)
        for side in (-1, 1):
            facade(w, x, 0, z + side * 7, 20 if x < 0 else 18,
                   4.4 if x < 0 else 4.2, side, key + str(side))
    washing_station(w, -51.35, 0, 46.06)
    washing_station(w, 39.65, 0, -35.94)
    sample_freezer(w, "nw_sample_freezer", -37.1, 46.8)
    for z, yaw in ((35, 180), (49, 0)):
        w.models.append(("env_nysa_lab_portal_01", (-44, 0, z), yaw))
    utility_lockers(w, "se_clothing_lockers", 52.1, -35.2)
    sample_bench_details(w)
    repair_bench_details(w)

    # The first laboratory's existing roof is a full, collision-backed floor.
    # Its exterior stairs land directly on the roof before the upper doorway.
    floor_y = 5.35
    w.deck("upper_lab_landing", -10.5, floor_y, 10.0, 4.0, 4.0, HULL, 0.20)
    w.stairs("upper_lab_stair", -20, 0, 11.5, 3.5, floor_y, 10.0, True, 1)
    for i in range(6):
        x = -19.8 + 1.9 * i
        y = floor_y * (x + 20) / 10
        pipe(w.core, FRAME, (x,y,13.21), (x,y+1.07,13.21), .044, 8)
    for lift in (.49, 1.07):
        pipe(w.core, ALLOY, (-19.8,.107+lift,13.21), (-10.3,5.19+lift,13.21), .043, 10)
    w.room("upper_lab", -4, floor_y, -0.5, 12, 12, 4.0, 1, "lab")
    washing_station(w, -7.35, floor_y, 2.98)
    for side in (-1, 1):
        facade(w, -4, floor_y, -0.5 + side * 6, 12, 4.0, side, "upper" + str(side))

    # Slender perimeter railings reveal the second-storey route without
    # blocking the landing or either upper laboratory doorway.
    c = w.core
    for xx in (-10.5, 10.5):
        for zz in (-7.5, -3.8, 0.0, 3.8, 7.5):
            c.box(ALLOY, xx, floor_y + 0.53, zz, 0.075, 1.06, 0.075)
        pipe(c, SIGNAL, (xx, floor_y + 1.05, -8.0),
             (xx, floor_y + 1.05, 8.0), 0.04, 8)
    c.box(STRIP, -10.5, floor_y + 0.03, 10.0, 3.4, 0.035, 0.12)
