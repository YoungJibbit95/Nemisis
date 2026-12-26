"""Characterize the designed Aurelia pedestrian links in the authored study.

These coordinates describe floor-level routes on the continuous cobbled base.
The clearance test sweeps a standing player conservatively against solid boxes.
It does not evaluate mesh silhouettes, lighting or runtime movement.
"""

from itertools import pairwise

# X / Z in metres. The two sides of each main approach are tested separately.
WALKS = {
    "Fioraio": [
        (-26, 0),
        (-30, 0),
        (-30, -6.5),
        (-45, -6.5),
        (-50, -7),
        (-50, -13),
        (-56, -14.5),
        (-56, -23.5),
        (-62, -23.5),
    ],
    "Osteria": [
        (-26, 0), (-28, 4), (-32, 5), (-34, 7), (-45, 7),
        (-57, 7), (-58.75, 6), (-62, 6),
    ],
    "Vetrai": [
        (19, 0),
        (25, 0),
        (25, -4),
        (35.5, -4),
        (35.5, -9),
        (48, -9),
        (48, 0),
        (56, 0),
    ],
    "Spezie": [
        (19, 0),
        (19, 5.6),
        (28, 5.9),
        (32, 7),
        (35.5, 8.5),
        (48, 8.5),
        (48, 0),
        (56, 0),
    ],
    "Seta": [
        (0, -82),
        (5, -79),
        (15, -74),
        (15, -54),
        (6, -54),
        (6, -49),
        (1, -47),
        (-4, -46.5),
        (-6, -45),
        (-6, -32),
        (5, -30),
        (5, -16),
        (0, -13),
    ],
    "Lino": [
        (0, -82),
        (-4.5, -79),
        (-4.5, -58),
        (-13.5, -58),
        (-24, -56),
        (-37, -60),
        (-54.5, -62),
        (-54.5, -46),
        (-63, -43),
    ],
    "Campana": [
        (0, -82),
        (-5, -78),
        (-5, -75.5),
        (-30, -75.5),
        (-42, -76),
        (-42, -62),
        (-38, -61),
        (-37, -46),
        (-54, -46),
        (-63, -43),
    ],
    "Copista": [
        (0, -82),
        (14, -82),
        (15, -71),
        (33, -67),
        (33, -53),
        (44, -49),
        (47, -39),
        (47, -32),
        (48, -20),
        (56, -20),
    ],
    "Pietra": [
        (0, 82),
        (-4, 86),
        (-34.5, 85),
        (-34.5, 63.5),
        (-40.3, 63.5),
        (-40.3, 53),
        (-38, 43),
        (-51, 42),
        (-60, 40),
    ],
    "Colomba": [
        (0, 82),
        (-3, 74),
        (-6, 68),
        (-18, 67),
        (-18, 63.5),
        (-24, 63.5),
        (-23.5, 52.5),
        (-37.1, 52.5),
        (-37.1, 29),
        (-52, 29),
        (-60, 30),
    ],
    "Stampa": [
        (0, 82),
        (4, 77),
        (26, 77),
        (26, 74),
        (29.5, 64),
        (48, 61.5),
        (61, 62),
        (61, 49),
        (67, 47),
        (69, 42),
    ],
    "Legno": [
        (0, 82),
        (5, 74),
        (6, 60),
        (7.5, 55),
        (32.4, 55),
        (32.4, 44),
        (48, 44),
        (48, 30),
        (48, 20),
        (56, 20),
    ],
}

# Canonical body width, depth and eaves height before instance scaling.
HOUSES = {
    "env_aur_isolato_sienna": (14, 10, 15.25),
    "env_aur_isolato_ochre": (10, 9, 12.20),
    "env_aur_isolato_vino": (10, 9, 9.15),
}


def intersects(start, end, bounds, margin=0):
    """Clip the entire segment to both slabs, including near-parallel cases."""
    first, last = 0.0, 1.0
    for origin, target, (low, high) in zip(start, end, bounds):
        delta = target - origin
        if abs(delta) < 1e-10:
            if not low - margin <= origin <= high + margin:
                return False
            continue
        a = (low - margin - origin) / delta
        b = (high + margin - origin) / delta
        first = max(first, min(a, b))
        last = min(last, max(a, b))
        if last < first:
            return False
    return True


def verify_houses(objects, catalog):
    """Each separate mesh hides its own solid core inside the facade shell."""
    solids = {o["id"]: o for o in objects if o["kind"] == "box" and o["blocksMovement"]}
    found = set()
    for item in objects:
        key = item.get("assetId")
        if key not in HOUSES:
            continue
        found.add(key)
        name = item["id"]
        core = solids.get(name + "-core")
        if core is None:
            raise ValueError(f"{name} needs a matching solid core")
        pitch, yaw, roll = item["rotationDegrees"]
        if pitch or roll or yaw % 90:
            raise ValueError(f"{name} must be axis aligned to its solid core")
        width, depth, height = HOUSES[key]
        sx, sy, sz = item["scale"]
        x, y, z = item["position"]
        # The inset leaves the window glass in front of the solid box.
        half_x = (width / 2 - 0.20) * sx
        half_z = (depth / 2 - 0.20) * sz
        if yaw % 180:
            half_x, half_z = half_z, half_x
        half_y = (height * sy - 0.08) / 2
        expected = (x, y + 0.02 + half_y, z, half_x, half_y, half_z)
        actual = (*core["position"], *core["halfExtents"])
        if any(abs(a - b) > 0.002 for a, b in zip(expected, actual)):
            raise ValueError(f"{name} and its core must move or scale together")
    if found != HOUSES.keys():
        raise ValueError("Missing street house variants")
    for key in found:
        row = catalog[key]
        if (
            row["source"] != "tools/assets/aurelia/isolato.py"
            or row["cooked"] != f"assets/generated/aurelia/{key}.glb"
            or "collision-box" in row["tags"]
        ):
            raise ValueError(f"Bad architectural catalog entry for {key}")


def verify_walks(objects):
    # The 0.68 m margin includes extra room beyond the 0.42 m player radius.
    # Detailed ground-floor trim can project beyond the inset collision core.
    obstacles = []
    screens = []
    for item in objects:
        if item["kind"] != "box" or not item["blocksMovement"]:
            continue
        x, y, z = item["position"]
        a, b, c = item["halfExtents"]
        bounds = ((x - a, x + a), (z - c, z + c))
        if y + b > 0.001 and y - b < 1.8:
            obstacles.append((item["id"], bounds))
        if y - b < 1.6 < y + b:
            screens.append(bounds)

    for name, path in WALKS.items():
        for start, end in pairwise(path):
            for key, bounds in obstacles:
                if intersects(start, end, bounds, 0.68):
                    raise ValueError(f"{name} {start} to {end} obstructed by {key}")
        # A player should round a corner on each route instead of seeing its exit.
        if not any(intersects(path[0], path[-1], bounds) for bounds in screens):
            raise ValueError(f"{name} exposes the entire connection at eye height")
