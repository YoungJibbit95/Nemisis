"""Walkable timber stairs and furnished upper levels for the Rione houses."""

from random import Random

import numpy as np
from casa_interiors import arrangement, bottle, lantern
from isolato import HOUSES, STORY


def stair_joinery(room, base):
    """Edge strips and a narrow, continuous handrail along the two inner strings."""
    profile = [
        (0.0, 0.036),
        (0.075, 0.036),
        (0.093, 0.019),
        (0.64, 0.019),
        (0.67, 0.032),
        (0.72, 0.032),
        (0.755, 0.019),
    ]
    up = np.array([0.0, 1.0, 0.0])
    for side in (-1, 1):
        rail = []
        for i in range(7):
            rise = (i + (1 if side == -1 else 8)) * STORY / 14
            z = -1.57 + i * 0.48 if side > 0 else 1.31 - i * 0.48
            x, y = 0.98 * side, base + rise
            nose = z - side * 0.213
            room.box(x, y - 0.003, nose, 1.858, 0.028, 0.064, "oak")
            room.box(x, y + 0.012, nose, 1.79, 0.006, 0.012, "brass")
            # Stanchions stay over the inner edge of their own tread.
            origin = np.array([0.105 * side, y, z])
            room.turn(origin, up, profile, "iron", 7)
            room.turn(origin, up, [(0.615, 0.029), (0.649, 0.029)], "brass", 7)
            rail.append(origin + up * 0.78)
        room.cable(np.array(rail), 0.049, "oak", n=8, ref=np.array([1.0, 0.0, 0.0]))
        for point in (rail[0], rail[-1]):
            room.turn(
                point,
                up,
                [(-0.057, 0.034), (0.008, 0.067), (0.061, 0.042), (0.078, 0.016)],
                "brass",
                10,
            )
    if base == 0:
        # Inset joinery on the high, formerly blank face of the return flight.
        for i in range(3):
            x = 0.42 + i * 0.56
            room.box(x, 1.41, 1.56, 0.49, 2.45, 0.029, "panel")
            room.frame(x, 1.41, 1.585, 0.46, 2.42, 0.036, "oak")
            room.frame(x, 1.41, 1.606, 0.31, 2.16, 0.018, "brass")
        room.box(0.98, 0.092, 1.593, 1.86, 0.18, 0.105, "oak")
        room.box(0.98, 2.77, 1.593, 1.86, 0.13, 0.105, "oak")


def upper_floors(room, original):
    levels = HOUSES[original][2]
    points = []

    def block(name, x, y, z, w, h, d, material):
        room.box(x, y, z, w, h, d, material)
        room.solid(
            name,
            (x, y - 0.0015, z),
            (max(0.01, w - 0.02), h - 0.003, max(0.01, d - 0.02)),
        )

    # Leave space for the ground-floor passage behind the first half-landing.
    # The occupied centre lines are unchanged at every turn.
    for level in range(levels - 1):
        base = level * STORY
        way = [[-0.98, base, 2.36]]
        for step in range(7):
            rise = (step + 1) * STORY / 14
            z = 1.31 - step * 0.48
            thick = rise if level == 0 else 0.13
            block(
                f"stair-{level}-a-{step}",
                -0.98,
                base + rise - thick / 2,
                z,
                1.86,
                thick,
                0.48,
                "plank",
            )
            if level:
                room.box(-0.98, base + rise - 0.17, z - 0.21, 1.86, 0.22, 0.06, "plank")
            way.append([-0.98, base + rise, z])
        thick = STORY / 2 if level == 0 else 0.14
        block(
            f"stair-{level}-landing",
            0,
            base + STORY / 2 - thick / 2,
            -2.51,
            3.50 if level == 0 else 3.82,
            thick,
            1.40,
            "plank",
        )
        way += [[-0.98, base + STORY / 2, -2.51], [0.98, base + STORY / 2, -2.51]]
        for step in range(7):
            rise = (step + 8) * STORY / 14
            z = -1.57 + step * 0.48
            thick = rise if level == 0 else 0.13
            block(
                f"stair-{level}-b-{step}",
                0.98,
                base + rise - thick / 2,
                z,
                1.86,
                thick,
                0.48,
                "plank",
            )
            if level:
                room.box(0.98, base + rise - 0.17, z + 0.21, 1.86, 0.22, 0.06, "plank")
            way.append([0.98, base + rise, z])
        way.append([0.98, base + STORY, 2.36])
        points.append(way)
        stair_joinery(room, base)
        y = (level + 1) * STORY
        # Four solids form the floor around the open stairwell.
        for index, (x, z, w, d) in enumerate(
            (
                (-3.375, 0, 2.85, 8.5),
                (3.375, 0, 2.85, 8.5),
                (0, 2.90, 3.9, 2.70),
                (0, -3.73, 3.9, 1.04),
            )
        ):
            block(f"floor-{level + 1}-{index}", x, y - 0.06, z, w, 0.12, d, "floor")
        # Narrow rails keep the stair opening readable from the room.
        for x in (-1.98, 1.98):
            block(f"rail-{level + 1}-{x}", x, y + 0.90, -1.05, 0.08, 0.08, 4.3, "oak")
            for z in (-3.50, -2.35, -1.20, -0.05, 0.75):
                room.box(x, y + 0.45, z, 0.07, 0.90, 0.07, "plank")
        # Low side cabinets leave the stair approach and windows clear.
        for x in (-4.2, 4.2):
            block(f"cabinet-{level + 1}-{x}", x, y + 0.45, 0, 0.65, 0.9, 1.8, "panel")
            room.box(x, y + 0.94, 0, 0.72, 0.09, 1.9, "oak")
            # Different room arrangements keep the upper storeys distinct.
            if level % 2 == 0:
                for z in (-0.66, -0.22, 0.22, 0.66):
                    room.box(x, y + 1.08, z, 0.21, 0.23, 0.12, "fresco")
            else:
                room.box(x, y + 1.18, 0, 0.28, 0.48, 0.28, "brass")
        for side in (-1, 1):
            block(
                f"upper-bench-{level + 1}-{side}",
                side * 3.1,
                y + 0.25,
                3.65,
                1.4,
                0.5,
                0.55,
                "plank",
            )
            room.box(side * 3.1, y + 0.65, 3.92, 1.4, 0.8, 0.08, "panel")
            room.box(side * 3.1, y + 0.52, 3.62, 1.39, 0.075, 0.5, "cloth")
            for offset in (-0.34, 0.34):
                room.frame(
                    side * 3.1 + offset, y + 0.24, 3.37, 0.58, 0.32, 0.032, "oak"
                )
            room.box(side * 4.65, y + 0.12, 0, 0.09, 0.21, 8.29, "oak")
            room.box(side * 4.65, y + 2.826, 0, 0.12, 0.12, 8.34, "plank")
            room.box(0, y + 2.826, side * 4.09, 9.18, 0.12, 0.12, "plank")
            room.box(0, y + 2.89, side * 4.01, 9.28, 0.07, 0.08, "oak")
        # Place interior piers between the actual facade bays. Their gaps
        # match the paired casements generated by isolato.elevation.
        attic = level + 1 == levels - 1 and original != "vino"
        radius = 0.49 if attic else 0.56
        for side in range(4):
            length = 9 if side % 2 else 10
            bays = 2 if side == 1 else 3
            step = (length - 1.08) / bays
            centers = [(k - (bays - 1) / 2) * step for k in range(bays)]
            intervals = []
            edge = -length / 2 + 0.08
            for center in centers:
                intervals.append((edge, center - radius))
                edge = center + radius
            intervals.append((edge, length / 2 - 0.08))
            for k, (left, right) in enumerate(intervals):
                mid = (left + right) / 2
                width = right - left
                if side in (0, 2):
                    block(
                        f"pier-{level + 1}-{side}-{k}",
                        mid,
                        y + 1.61,
                        -4.22 if side == 0 else 4.22,
                        width,
                        1.74,
                        0.18,
                        "wall",
                    )
                else:
                    block(
                        f"pier-{level + 1}-{side}-{k}",
                        -4.78 if side == 1 else 4.78,
                        y + 1.61,
                        mid,
                        0.18,
                        1.74,
                        width,
                        "wall",
                    )
            # Sills and lintels provide the continuous interior wall surface.
            for k, (cy, h) in enumerate(((0.37, 0.74), (2.76, 0.58))):
                if side in (0, 2):
                    block(
                        f"upper-z-{level + 1}-{side}-{k}",
                        0,
                        y + cy,
                        -4.22 if side == 0 else 4.22,
                        9.5,
                        h,
                        0.18,
                        "wall",
                    )
                else:
                    block(
                        f"upper-x-{level + 1}-{side}-{k}",
                        -4.78 if side == 1 else 4.78,
                        y + cy,
                        0,
                        0.18,
                        h,
                        8.5,
                        "wall",
                    )
        # A pair of framed decorative panels and timber beams enliven rooms
        # without touching the 1.05 metre stair approach.
        for side in (-1, 1):
            room.box(side * 4.64, y + 1.95, 2.3, 0.05, 0.80, 1.05, "oak")
            room.box(side * 4.60, y + 1.95, 2.3, 0.04, 0.68, 0.93, "fresco")
            room.box(side * 4.25, y + 2.85, 0, 0.13, 0.16, 8.1, "plank")
            start = len(room.positions)
            lantern(room, side * 3.25, 2.55)
            room.positions[start:] = np.asarray(room.positions[start:]) + [0, y, 0]
        rng = Random(311 + level)
        for z in (-0.7, 0.1, 0.7):
            bottle(room, np.array([-4.15, y + 0.99, z]), 0.34, "wine")
        arrangement(room, np.array([4.15, y + 0.99, 0]), rng, 0.22, 4)
        if level == levels - 2:
            block(
                f"ceiling-{level + 1}", 0, y + STORY - 0.06, 0, 9.5, 0.12, 8.5, "wall"
            )
    return points
