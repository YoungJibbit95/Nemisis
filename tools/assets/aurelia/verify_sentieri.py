"""Walking lanes, screened crossfire and prop registration for Aurelia."""

from collections import Counter

from verify_loggia import FIXED as LOGGIA_SOLIDS, verify_loggia
from verify_rione import check_corridors
from verify_vicoli import intersects
from world_precision import same_scalar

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

# Previously open views at the standing CameraRigTuning eye height (metres).
EYE_HEIGHT = 1.65
SCREENS = {
    "Cipressi": ((-136, 4), (-136, 30)),
    "Lavanda": ((-78, 28), (-62, 28)),
    "Agrumi": ((62, -18), (70, -18)),
    "Ritratti": ((66, -6), (74, -6)),
    "Fiori": ((70, 10), (78, 10)),
    "Terrecotte": ((78, -27), (86, -27)),
    "Edicola north": ((-143, -67), (-143, 0)),
    "Edicola south": ((-143, 0), (-143, 65)),
    "Riva": ((-140, -9), (-112, -9)),
}


def verify_sentieri(objects):
    check_corridors(PATHS, objects)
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
    if len(fixed) != 2023 + len(expected) or not expected <= {o["id"] for o in fixed}:
        raise ValueError("Unexpected city or park collision layout")
    by_id = {o["id"]: o for o in objects}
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
