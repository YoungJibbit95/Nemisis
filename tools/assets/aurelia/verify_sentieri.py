"""Walking lanes, screened crossfire and prop registration for Aurelia."""

from collections import Counter
from itertools import pairwise
from math import cos, dist, radians, sin

from scorcio import WALLS
from verify_belvedere import verify_passage
from verify_fornace import verify_court
from approdo import footings
from verify_loggia import FIXED as LOGGIA_SOLIDS, verify_loggia
from verify_rione import check_corridors
from verify_vicoli import intersects
from world_precision import same_scalar, same_vector

PATHS = {
    "Fontana west": [(-143, 43), (-109, 43), (-103, 43)],
    "Pavilion west": [(-143, 12), (-104, 12)],
    "Pavilion east": [(-104, 12), (-88, 12), (-60, 12)],
    "Pavilion crossing": [
        (-95, 0), (-94.25, 3), (-94.25, 13.25), (-95, 16), (-96, 18)
    ],
    "Lungolago": [(-80, -66), (-80, -51), (-80, -7)],
    "Pergola": [
        (-97, -28), (-97, -35.6), (-97, -43), (-93, -43), (-93, -51), (-80, -51)
    ],
    "East promenade": [
        (-57, -67), (-57, -25), (-57.6, -20), (-57.6, 6), (-58.25, 10),
        (-58.25, 22), (-57, 25), (-57, 65),
    ],
    "West promenade": [
        (-143, -67), (-143, -50), (-141.35, -47), (-141.35, -43.75), (-143, -40),
        (-143, 22), (-144.65, 25), (-144.65, 28.5), (-143, 32), (-143, 65),
    ],
    "North promenade": [(-143, -67), (-57, -67)],
    "South promenade": [(-143, 65), (-57, 65)],
}

# Clearance includes the 42 cm player radius on both sides of each measured
# outer lane. The stone terrace is narrower between the column bases.
PROMENADES = {
    "West gravel": [(-143.18, -67), (-143.18, 65)],
    "East gravel": [(-57.65, -67), (-57.65, 65)],
    "North gravel": PATHS["North promenade"],
    "South gravel": PATHS["South promenade"],
    "Lakeside": [(-80, -67), (-80, -6)],
    "Ponte": [(-97, -43), (-97, -11), (-89, -11), (-89, 0), (-95, 0)],
    "Pergola": [(-97, -43), (-93, -43), (-93, -51), (-80, -51)],
    "Fontana": [(-96, 17), (-96, 29), (-109, 29), (-109, 43), (-143, 43)],
    "Basin": [(-109, 43), (-101.5, 43)],
    "Cafe gate": [(-62, -35), (-54.55, -35)],
    "Fioraio gate": [(-62, -23.5), (-55, -23.5)],
    "Osteria gate": [(-62, 6), (-58.75, 6), (-57, 7), (-45, 7)],
}
TERRACE = {
    "Belvedere": [
        (-143, 12), (-109, 12), (-104, 11.22), (-88, 11.22),
        (-83, 12), (-57.65, 12),
    ]
}

# Horizontal radii of the GLB vertices below head height, rounded up.
# The amphora includes its flowers. Lanterns are above head height.
RADII = {
    "env_aur_passeggio_anfora": 0.553,
    "env_aur_passeggio_lampione": 0.21,
}


def check_park_clearance(objects):
    for paths, margin in ((PROMENADES, 1.32), (TERRACE, 1.20)):
        check_corridors(paths, objects, margin)
        for obj in objects:
            x, y, z = obj["position"]
            if obj.get("assetId") in RADII and y < 1.8:
                sx, _, sz = obj["scale"]
                half_x = half_z = RADII[obj["assetId"]] * max(sx, sz)
            elif obj.get("assetId") == "env_aur_passeggio_panca" and y < 1.8:
                a, b = 0.925, 0.325
                sx, _, sz = obj["scale"]
                angle = radians(obj["rotationDegrees"][1])
                c, s = abs(cos(angle)), abs(sin(angle))
                half_x, half_z = a*sx*c + b*sz*s, a*sx*s + b*sz*c
            elif obj["kind"] == "box" and not obj["blocksMovement"]:
                half_x, half_y, half_z = obj["halfExtents"]
                if y + half_y < 0.2 or y - half_y >= 1.8:
                    continue
            else:
                continue
            bounds = ((x-half_x, x+half_x), (z-half_z, z+half_z))
            for name, path in paths.items():
                if any(intersects(p, q, bounds, margin) for p, q in pairwise(path)):
                    raise ValueError(f"{name} visual obstruction at {obj['id']}")


def check_seating(scene):
    for index in range(7):
        key = f"log-sosta-{index:02}"
        bench = scene[key]
        x, y, z = bench["position"]
        angle = radians(bench["rotationDegrees"][1])
        for piece, expected in (
            ("seduta", (x, y + 0.48, z)),
            ("spalliera", (x - 0.29*sin(angle), y + 0.765, z - 0.29*cos(angle))),
        ):
            part = scene[key + "-" + piece]
            if not part["blocksMovement"] or dist(part["position"], expected) > 0.002:
                raise ValueError(f"Detached {piece} on {key}")
        stone = scene.get(f"sosta-pietra-{index:02}", {})
        if (
            stone.get("assetId") != "env_aur_rione_selciato"
            or stone.get("blocksMovement")
            or not same_vector(stone["scale"], (0.84, 0.9, 0.27))
            or stone["rotationDegrees"] != bench["rotationDegrees"]
            or dist(stone["position"], bench["position"]) > 0.36
        ):
            raise ValueError(f"Missing paving under {key}")


def check_street_tables(scene):
    # Both displays are mounted on existing 72.5 cm bistro tops. Keep their
    # supports and artwork together when moving a street scene in Studio.
    for prop, support, asset in (
        ("quart-fioraio-studio", "aur-0451", "env_aur_logge_pittore"),
        ("quart-pietra-busto", "quart-pietra-tavolo", "env_aur_marble_bust_01"),
    ):
        table, item = scene.get(support, {}), scene.get(prop, {})
        if (table.get("assetId") != "env_aur_bistro_table"
                or item.get("assetId") != asset or item.get("blocksMovement")):
            raise ValueError(f"Missing street display {prop} on {support}")
        x, y, z = table["position"]
        px, py, pz = item["position"]
        if (dist((x, z), (px, pz)) > .06
                or abs(y + .725 * table["scale"][1] - py) > .003):
            raise ValueError(f"Detached street display {prop} on {support}")


def check_bridge_approaches(scene):
    additions = set()
    for sign, bank in ((-1, "nord"), (1, "sud")):
        for i in (1, 2):
            key = f"ponte-soglia-{bank}-{i}"
            additions.add(key)
            step = scene.get(key, {})
            if not (
                step.get("blocksMovement")
                and same_vector(step["position"], (-97, .04*i, -29+sign*(7.5-.6*i)))
                and same_vector(step["halfExtents"], (1.65, .04*i, .30))
                and step.get("textureAssetId") == "tex_acg_limestone_check_basecolor"
            ):
                raise ValueError(f"Bridge approach mismatch on {key}")
    return additions


def check_gallery_stairs(scene):
    additions = set()
    for side, first, z in (("nord", 986, -31.2), ("sud", 996, 31.2)):
        for i in range(19):
            if i % 2:
                key = f"gal-scala-{side}-{i+1:02}"
                additions.add(key)
            else:
                key = f"obj-{first + i//2:04}"
            step = scene.get(key, {})
            half_y = (i + 1) * 0.0875
            if not (
                step.get("blocksMovement")
                and same_vector(step["position"], (59.73 + i*0.58, half_y, z))
                and same_vector(step["halfExtents"], (0.29, half_y, 1.8))
                and step.get("textureAssetId") == "tex_acg_limestone_check_basecolor"
            ):
                raise ValueError(f"Galleria tread mismatch on {key}")
    return additions


# Previously open views at the standing CameraRigTuning eye height (metres).
EYE_HEIGHT = 1.65
SCREENS = {
    "Cipressi": ((-136, 4), (-136, 30)),
    "Lavanda": ((-78, 28), (-62, 28)),
    "Agrumi": ((62, -18), (70, -18)),
    "Ritratti": ((66, -6), (74, -6)),
    "Fiori": ((70, 10), (78, 10)),
    "Terrecotte": ((78, -27), (86, -27)),
    # Keep the flanking peeks screened while leaving the gravel itself clear.
    "Edicola north": ((-143, -67), (-147.5, -38)),
    "Edicola south": ((-143, 0), (-138.5, 34)),
    "Riva": ((-140, -9), (-112, -9)),
}


def verify_sentieri(objects):
    check_corridors(PATHS, objects)
    check_park_clearance(objects)
    by_id = {o["id"]: o for o in objects}
    check_seating(by_id)
    check_street_tables(by_id)
    solids = [o for o in objects if o.get("blocksMovement")]
    for name, ray in SCREENS.items():
        for o in solids:
            x, y, z = o["position"]
            a, b, c = o["halfExtents"]
            if y - b <= EYE_HEIGHT <= y + b and intersects(
                *ray, ((x - a, x + a), (z - c, z + c)), 0
            ):
                break
        else:
            raise ValueError(f"{name} lost its sightline break")

    # Separate fixed city architecture from editable garden beds and furniture.
    beds = Counter(o["name"] for o in solids)
    for hedge, base in (
        ("Park tall hedge wall", "Park screen stone foot"),
        ("Bosco | Siepe", "Bosco | Muretto"),
    ):
        count = sum(value for key, value in beds.items() if key.startswith(hedge))
        if count < 10 or count != beds[base]:
            raise ValueError(f"{hedge} needs matching masonry footings")
    fixed = [
        o for o in solids
        if not o["name"].startswith((
            "Park garden wall", "Park tall hedge wall", "Park screen stone foot",
            "Giardino | Retaining wall", "Bosco | Siepe", "Bosco | Muretto",
            "Tempietto | Panca",
        ))
    ]
    # Keep the existing city budget independent of this park revision. Test
    # individual cores and IDs too, so another random collider cannot replace one.
    # Each approach to the raised pavilion has a half-height stone step.
    steps = [o for o in fixed if o["id"].startswith("sen-gradino-")]
    if len(steps) != 4 or any(
        not same_scalar(o[key][1], 0.09)
        for o in steps
        for key in ("position", "halfExtents")
    ):
        raise ValueError("Missing or displaced pavilion step")
    expected = {
        f"aur-vic09-work-{i:02d}-{part}"
        for i in range(10)
        for part in ("banco", "scorte", "coronamento")
    }
    expected.update(f"aur-vic09-{i:03d}-base" for i in range(20))
    expected.update(f"sen-palo-{i}" for i in range(4))
    expected.update(f"sen-gradino-{side}" for side in ("ovest", "est", "nord", "sud"))
    for i in range(2):
        expected.update(f"sen-nicchia-{i}{side}-pilastro" for side in (-1, 1))
        expected.add(f"sen-nicchia-{i}-podio")
        expected.add(f"sen-edicola-{i}-cover")
    verify_loggia(objects)
    expected.update(LOGGIA_SOLIDS)
    expected.update(o["id"] for o in footings())
    expected.update("scorcio-"+key+"-core" for key in WALLS)
    expected.update(check_gallery_stairs(by_id))
    expected.update(verify_passage(objects))
    expected.update(verify_court(objects))
    expected.update(check_bridge_approaches(by_id))
    if len(fixed) != 2023 + len(expected) or not expected <= {o["id"] for o in fixed}:
        raise ValueError("Unexpected city or park collision layout")
    for obj in objects:
        if not obj["id"].startswith("log-"):
            continue
        suffix = {
            "env_aur_passeggio_lampione": "-ferro",
            "env_aur_passeggio_anfora": "-vaso",
        }.get(obj.get("assetId"))
        if suffix:
            core = by_id[obj["id"] + suffix]
            if (
                not core.get("blocksMovement")
                or obj["position"][::2] != core["position"][::2]
            ):
                raise ValueError(f"Detached collision on {obj['id']}")
