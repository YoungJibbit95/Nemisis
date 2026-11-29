"""Place light sources at the same world coordinates as the visible lamp housings."""

from geometry import Mesh
from surfaces import FRAME, ALLOY, WHITE, WARM_LENS, COOL_LENS
from props import PLACEMENTS

AMBER = (1.00, 0.53, 0.23)
WORK = (0.62, 0.81, 1.00)
EMERGENCY = (0.96, 0.14, 0.31)


def fixtures(w):
    lights = []
    night = Mesh()

    def lamp(x, y, z, width, depth, color, power, radius):
        # The light origin clears its housing so the first shaded point is outside it.
        w.core.box(FRAME, x, y + 0.12, z, width + 0.16, 0.25, depth + 0.16)
        w.core.box(WHITE, x, y - 0.014, z, width, 0.034, depth)
        lens = WARM_LENS if color[0] > color[2] else COOL_LENS
        night.box(lens, x, y - 0.037, z, width, 0.02, depth)
        lights.append((x, y - 0.15, z, radius, *color, power))

    for i, (key, x, y, z, width, depth, h) in enumerate(w.rooms):
        lamp(
            x,
            y + h - 0.42,
            z - depth * 0.21,
            2.9,
            0.32,
            WORK if i == 0 else AMBER,
            38,
            7.7,
        )
        lamp(x, y + h - 0.42, z + depth * 0.26, 2.9, 0.32, WORK, 34, 7.1)
        for side in (-1, 1):
            sample_lab = key == "nw_sample_lab"
            zz = z + side * (depth / 2 + (0.55 if sample_lab else 1.30))
            lamp(x, y + (3.97 if sample_lab else 2.78), zz, 1.76, 0.27,
                 AMBER if side == -1 else WORK, 28, 6.6)
    accent = (
        EMERGENCY
        if w.slug == "umbra"
        else WORK
        if w.slug in ("boreas", "nysa")
        else AMBER
    )
    for i in (1, 3):
        x, y, z = PLACEMENTS[w.slug][i]
        # Fasten the lantern to the back of an existing field instrument.
        w.core.box(ALLOY, x, y + 1.81, z + 0.24, 0.13, 1.96, 0.14)
        w.core.box(FRAME, x, y + 2.81, z - 0.02, 0.16, 0.18, 0.63)
        lamp(x, y + 2.68, z - 0.27, 0.56, 0.39, accent, 37, 7.7)
    for asset, (x, y, z), _ in w.models:
        if asset == "env_nysa_spectrometer_01":
            # The integrated strip is 1.95 m above the floor. Place its small
            # neutral task pool below the lens, ahead of the geological core.
            lights.append((x - .375, y + 1.90, z + .34, 1.40, 1.0, .85, .68, 1.8))
    return lights, night
