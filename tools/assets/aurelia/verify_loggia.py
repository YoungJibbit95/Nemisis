"""Physical supports, tactical cover and entrances at the Loggia delle Ore."""

import math

from verify_contrada import require
from verify_logge import EXPECTED
from verify_rione import check_corridors
from verify_vicoli import intersects
from world_precision import same_vector

BAYS = (10.6, 17, 23.4)
ROWS = (("nord", -11.4), ("sud", -4.6))

# Only new collision volumes count against the additional city budget.
# Centre and half-extents in metres, independent of the loaded document.
FIXED = {
    "a13-ovest-cornice": ((10.6, 6.195, -8), (0.57, 0.15, 2.83)),
    "a13-tetto": ((13.8, 6.475, -8), (3.855, 0.13, 4.055)),
    "a13-trave-a": ((19.395, 6.46, -6.3), (1.855, 0.115, 0.115)),
    "a13-trave-b": ((21.39, 6.46, -9.6), (0.115, 0.115, 1.75)),
    "a13-ara": ((17, 0.21, -8), (0.98, 0.21, 0.98)),
    "a13-cippo": ((17, 1.08, -8), (0.745, 0.66, 0.745)),
    "a13-lastra": ((17, 1.84, -8), (0.855, 0.1, 0.855)),
    "a13-crollo-core": ((20.65, 0.35, -7.85), (1.46, 0.35, 0.54)),
    "cf-muro-sud": ((-56, 3.4, -31), (0.22, 3.4, 2.5)),
    "cf-architrave": ((-56, 4.75, -35), (0.22, 2.05, 1.5)),
    "cf-pietra": ((-48, 0.03, -35), (7.9, 0.037, 6.4)),
    "ms-pensione-pietra": ((-45, 0.02, 73), (8.72, 0.03, 7.72)),
    "ms-stampa-fondo": ((-25.18, 1.12, -44.47), (2.04, 1.12, 0.165)),
    "ms-stampa-ovest": ((-30.49, 0.95, -41.3), (1.16, 0.95, 0.32)),
    "ms-stampa-est": ((-19.42, 0.95, -46.61), (0.32, 0.95, 1.35)),
    "ms-ottica-fondo": ((18.23, 1.255, -41.61), (2.04, 1.255, 0.165)),
    "ms-ottica-luce": ((12.66, 1.37, -45.58), (0.18, 1.37, 1.82)),
    "ms-ottica-lente": ((23.99, 0.45, -41.63), (1.34, 0.45, 0.61)),
}
for side, z in ROWS:
    FIXED[f"a13-{side}-cornice"] = ((17, 6.195, z), (7.055, 0.15, 0.57))
    for index, x in enumerate(BAYS, 1):
        pier = f"a13-{side}{index}"
        FIXED[pier + "-base"] = ((x, 0.255, z), (0.68, 0.255, 0.68))
        FIXED[pier + "-pilastro"] = ((x, 1.635, z), (0.495, 1.125, 0.495))
        FIXED[pier + "-capitello"] = ((x, 2.9, z), (0.655, 0.14, 0.655))

# Already counted before the new west door and cart move.
REUSED = {
    "obj-0530": ((-56, 3.4, -39), (0.22, 3.4, 2.5)),
    "aur-via-sole-core": ((47.2, 0.35, -14), (0.51, 0.35, 0.84)),
}

# Reserve direct peeks and a 68 cm margin either side of the through routes.
# The native walk test also follows the bends and steps between these sections.
LANES = {
    "Loggia north": [(8.7, -9.75), (26.3, -9.75)],
    "Loggia south": [(8.7, -6.2), (26.3, -6.2)],
    "Loggia crossing": [(18, -13.7), (15.26, -13.1), (15.26, -2), (18, 0)],
    "Cart flank": [(48.98, -19), (48.98, -10)],
    "Arcade door": [(48, 0), (56, 0)],
    "Cafe west": [(-58.4, -35), (-54.5, -35)],
}

# A moved barrier must not accidentally mask the loss of the intended screen.
SCREENS = (
    ((8.7, -8), (25.65, -8), 1.65, {"a13-cippo"}),
    ((17, -14), (17, -2.5), 1.65, {"a13-nord2-pilastro", "a13-sud2-pilastro", "a13-cippo"}),
    ((-47.6, -44), (-47.6, -26), 1.65, {"obj-0832"}),
    ((46.2, -21), (46.2, -11), 0.94, {"obj-0195"}),
)


def check_architecture(scene):
    for key, (position, half) in (FIXED | REUSED).items():
        obj = scene.get(key, {})
        require(
            obj.get("kind") == "box"
            and obj.get("blocksMovement") is True
            and same_vector(obj["position"], position)
            and same_vector(obj["halfExtents"], half),
            f"Loggia collision mismatch on {key}",
        )

    def mesh(key, model, position, yaw, scale=(1, 1, 1)):
        obj = scene.get(key, {})
        require(
            obj.get("kind") == "mesh"
            and obj.get("assetId") == "env_aur_" + model
            and not obj.get("blocksMovement")
            and same_vector(obj["position"], position)
            and same_vector(obj["rotationDegrees"], (0, yaw, 0))
            and same_vector(obj["scale"], scale),
            f"Loggia detached mesh {key}",
        )

    # All seven arches spring from the capitals at 3.04 m.
    for side, z in ROWS:
        for index, x in enumerate((13.8, 20.2), 1):
            mesh(f"a13-{side}-arco{index}", "arch", (x, 3.04, z), 90, (0.8, 0.7, 0.8))
    for index, x in enumerate(BAYS, 1):
        mesh(f"a13-volta-{index}", "arch", (x, 3.04, -8), 0, (0.8, 0.7, 0.85))
    mesh("a13-nord-ora", "logge_orologio", (17, 2.77, -12.62), 180)
    mesh("a13-sud-ora", "logge_orologio", (17, 2.77, -3.38), 0)
    mesh("a13-busto", "marble_bust_01", (17, 1.94, -8), -75, (1.72,) * 3)
    mesh("a13-crollo", "contrada_spolia", (20.65, 0, -7.85), 180)
    mesh("aur-via-sole", "contrada_carretto", (47.2, 0, -14), 90)
    for key, x in (("obj-0435", -25), ("obj-0463", 18)):
        mesh(key, "passeggio_tenda", (x, 2.91, -51.71), 180, (1.45, 1, 1))
    mesh("obj-0537", "passeggio_tenda", (-48, 2.81, -42.2), 180, (1.6, 0.9, 1))
    mesh("obj-0538", "passeggio_tenda", (-48, 2.81, -27.8), 0, (1.6, 0.9, 1))
    mesh("cf-ombra-ovest", "passeggio_tenda", (-56.7, 2.81, -35), -90, (1.34, 0.9, 1))
    mesh("a13-tenda", "passeggio_tenda", (47.28, 2.61, -2.62), 90, (1.14, 0.91, 1))
    mesh("ms-bar-tenda", "passeggio_tenda", (-25, 2.94, 34.29), 180, (1.51, 1, 1))


def check_displays(scene):
    # Allow rearranging the displays within their actual counters. Use the
    # rotated footprint of the cooked Logge mesh, including the case handles.
    for key, support, style in (
        ("a13-cassa", "obj-0196", "valigia"),
        ("a13-quadro", "obj-0196", "pittore"),
        ("cf-quadro", "obj-0545", "pittore"),
        ("ms-ciclo-borsa", "obj-0821", "valigia"),
        ("ms-ottica-studio", "ms-ottica-lente", "pittore"),
        ("ms-ottica-lente-cassa", "ms-ottica-lente", "valigia"),
    ):
        prop, table = scene.get(key, {}), scene.get(support, {})
        require(
            prop.get("kind") == "mesh"
            and prop.get("assetId") == "env_aur_logge_" + style
            and not prop.get("blocksMovement")
            and table.get("kind") == "box"
            and table.get("blocksMovement"),
            f"Loggia missing display {key} on {support}",
        )
        x, y, z = table["position"]
        a, b, c = table["halfExtents"]
        px, py, pz = prop["position"]
        width, _, depth = EXPECTED[style][1]
        sx, sy, sz = prop["scale"]
        pitch, yaw, roll = prop["rotationDegrees"]
        angle = math.radians(yaw)
        co, si = abs(math.cos(angle)), abs(math.sin(angle))
        require(
            pitch == roll == 0 and min(sx, sy, sz) > 0
            and abs(py - y - b) < 0.001
            and abs(px - x) + (width * sx * co + depth * sz * si) / 2 <= a
            and abs(pz - z) + (depth * sz * co + width * sx * si) / 2 <= c,
            f"Loggia unsupported display {key} on {support}",
        )


def check_openings(objects):
    # A nonblocking shutter can still visually close a playable doorway.
    # Exclude the jambs (6 cm reveal), threshold and lintel from the test.
    openings = [
        (x, z, 1.94, 0.5)
        for x, north, south in (
            (-25, -51, -35), (18, -51, -35), (-25, 35, 51), (22, 35, 51),
            (-48, -41.5, -28.5), (-45, 65, 81), (45, -84, -68),
        )
        for z in (north, south)
    ]
    openings.append((-56, -35, 0.5, 1.44))  # Cafe, narrower west door.
    for obj in objects:
        if obj["kind"] != "box":
            continue
        x, y, z = obj["position"]
        a, b, c = obj["halfExtents"]
        if y + b <= 0.15 or y - b >= 2.42:
            continue
        for cx, cz, dx, dz in openings:
            if abs(x - cx) < dx + a and abs(z - cz) < dz + c:
                raise ValueError(f"Shop opening at {(cx, cz)} obscured by {obj['id']}")


def verify_loggia(objects):
    scene = {o["id"]: o for o in objects}
    require(len(scene) == len(objects), "Loggia duplicate object ID")
    check_architecture(scene)
    check_displays(scene)
    check_corridors(LANES, objects)
    check_openings(objects)
    for start, end, height, expected in SCREENS:
        for key in expected:
            obj = scene.get(key, {})
            require(obj.get("blocksMovement"), f"Loggia missing sightline screen {key}")
            x, y, z = obj["position"]
            a, b, c = obj["halfExtents"]
            require(
                y - b <= height <= y + b
                and intersects(start, end, ((x - a, x + a), (z - c, z + c))),
                f"Loggia lost sightline screen {key}",
            )
