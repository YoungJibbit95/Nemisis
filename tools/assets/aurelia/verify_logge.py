"""Validate the Logge art kit, physical supports and walkway clearances."""

import math
from itertools import pairwise

from verify_casa import transformed
from verify_contrada import require, verify_prop
from verify_vicoli import WALKS, intersects

PREFIX = "env_aur_logge_"
# Frozen independently of future recooks. See the visual review in docs/recovery.
EXPECTED = {
    "gerani": (
        5008,
        [1.2425, 0.67202, 0.48593],
        "79af21983e4b3242c7f41986dd7e504cd0dc5171165159cee58f86bb934d2875",
    ),
    "iris": (
        3352,
        [1.54581, 1.16414, 0.92029],
        "7639e52debc3386418657e3f08a5e000ea38c622c8644972fd5b989ab98c3e74",
    ),
    "mandolino": (
        3156,
        [0.33764, 0.8141, 0.1863],
        "ad528b6544bfdd8a30f31ea613769a4b625ff0750834d4e9b76f8379ce7eec35",
    ),
    "orologio": (
        2156,
        [0.348, 1.211, 1.45],
        "a3229db4ec1265e07f428233630bed5f6b47f62aad87d81854d497ba5b5aef02",
    ),
    "pittore": (
        726,
        [1.06603, 0.95046, 0.36076],
        "75f2e491f990affdba29ad57a5e2bdd9a113e9c659890bd64b72767b944a04b8",
    ),
    "rosaio": (
        6888,
        [0.746, 1.69895, 0.72215],
        "77278166477c5d0b9c977a0e597643e86e0818144d3ea4dd228a5ee47abccc3a",
    ),
    "selci": (
        2400,
        [2.03009, 0.04654, 1.31102],
        "89b7c8cff1a536e8a58036c51d1cd14af65901f784a3ce4842eb495403d8c2cb",
    ),
    "valigia": (
        1884,
        [0.873, 0.4212, 0.3525],
        "1f1ce5e5a6d3d88f9bd0a5f77370ad85c100b770b40a0a8d6c6e876d3f985065",
    ),
}


def anchor(parent, *coords):
    local = {"position": coords, "halfExtents": [0, 0, 0]}
    return transformed(parent, local)[:3]


def verify_bench(obj, scene, style, occupied):
    key = obj["id"].removeprefix("lg-")
    house_id, indices = key.split("-upper-bench-")
    level, sign = (int(s) for s in indices.split("-", 1))
    home = scene[house_id]
    require(scene[key]["blocksMovement"] and sign in (-1, 1), key + " support")
    require((house_id, level) not in occupied, key + " duplicate storey")
    occupied.add((house_id, level))
    # The cushion is slightly higher and shallower than the collision box.
    seat = anchor(home, sign * 3.1, level * 3.05 + 0.5575, 3.62)
    width, _, depth = EXPECTED[style][1]
    sx, _, sz = obj["scale"]
    hx, _, hz = home["scale"]
    require(
        math.dist(obj["position"], seat) < 0.005
        and obj["rotationDegrees"] == home["rotationDegrees"]
        and width * sx <= 1.39 * hx
        and depth * sz <= 0.50 * hz,
        key + " off cushion",
    )


def verify_trough(obj, scene):
    key, side = obj["id"].removeprefix("lg-").rsplit("-", 1)
    h = scene[key]
    front = side == "nord"
    angle = h["rotationDegrees"][1] + (180 if front else 0)
    # Reserve the projecting balcony bays. The rear leg overlaps plaster by 32 mm.
    flower_shop = h["assetId"] == "env_aur_casa_fioraio"
    available = ([0] if flower_shop else [1]) if front else [0, 1]
    depth = EXPECTED["gerani"][1][2]
    face = (-1 if front else 1) * (4.5 + depth * 0.5 - 0.032)
    slots = [
        anchor(h, x * 2.97333, floor * 3.05 + 0.05, face)
        for x in available
        for floor in range(1, 3 if flower_shop else 2)
    ]
    require(
        side in ("nord", "sud")
        and obj["rotationDegrees"] == [0, angle, 0]
        and obj["scale"] == h["scale"]
        and min(math.dist(obj["position"], p) for p in slots) < 0.005,
        key + " bracket attachment",
    )


def verify_placements(objects):
    scene = {o["id"]: o for o in objects}
    for prefix, style, count in (
        ("via-clock", "orologio", 4),
        ("via-selci", "selci", 14),
        ("iris", "iris", 18),
    ):
        for i in range(1, count + 1):
            name = f"lg-{prefix}-{i:02}"
            require(
                scene.get(name, {}).get("assetId") == PREFIX + style,
                "Logge incomplete " + name,
            )
    covered = set()
    occupied = set()
    posts = set()
    facades = set()
    pergola = scene["aur-giardino-pergola"]
    pond = scene["aur-lago"]["position"]
    used = set()
    for k, obj in scene.items():
        if not k.startswith("lg-"):
            continue
        style = obj["assetId"].removeprefix(PREFIX)
        require(
            style in EXPECTED
            and obj["assetId"].startswith(PREFIX)
            and obj["kind"] == "mesh"
            and not obj.get("blocksMovement")
            and min(obj["scale"]) > 0,
            k + " visual mesh",
        )
        used.add(style)
        x, y, z = obj["position"]
        if style in {"mandolino", "pittore", "valigia"}:
            verify_bench(obj, scene, style, occupied)
        elif style == "gerani":
            verify_trough(obj, scene)
            facades.add(k)
        elif style == "iris":
            radius = math.hypot((x - pond[0]) / 18, (z - pond[2]) / 10.5)
            require(
                0.90 <= radius <= 1.015
                and pond[1] - 0.02 <= y <= pond[1] + 0.01
                and x < -100.2,
                k + " outside shoreline or inside bridge approach",
            )
        elif style == "rosaio":
            # The fluted shafts are offset from the flowering canopy's GLB bounds.
            supports = [
                anchor(pergola, side * 2.34 - 0.013103, 0.513, dz - 0.110571)
                for side in (-1, 1)
                for dz in (-3.38, -1.13, 1.13, 3.38)
            ]
            dist, post = min((math.dist(obj["position"], p), p) for p in supports)
            require(
                dist < 0.025 and post not in posts,
                k + " detached or duplicate climbing rose",
            )
            posts.add(post)
        elif style == "orologio":
            pillar = scene[
                {
                    "01": "obj-0880",
                    "02": "obj-0882",
                    "03": "obj-0888",
                    "04": "obj-0890",
                }[k[-2:]]
            ]
            a, _, c = pillar["position"]
            sign = -1 if c < 0 else 1
            base_z = c + sign * (pillar["halfExtents"][2] + EXPECTED[style][1][2] / 2)
            require(
                abs(z - base_z) < 0.002
                and abs(x - a) < 0.005
                and y >= 2.55
                and obj["rotationDegrees"] == [0, 180 if sign < 0 else 0, 0],
                k + " clock mount or headroom",
            )
        elif style == "selci":
            street = scene["obj-0001"]
            surface = street["position"][1] + street["halfExtents"][1]
            require(0.001 <= y - surface <= 0.008, k + " drain height")
            # A transverse edit of up to 25 cm retains the drain under the route.
            routes = {
                route
                for route, path in WALKS.items()
                if any(
                    intersects(a, b, ((x, x), (z, z)), 0.25) for a, b in pairwise(path)
                )
            }
            require(routes, k + " off route")
            covered.update(routes)
    require(covered == set(WALKS), "Logge incomplete street coverage")
    floors = set()
    for key in scene:
        if "-upper-bench-" in key and not key.startswith("lg-"):
            house, indices = key.split("-upper-bench-")
            floors.add((house, int(indices.split("-", 1)[0])))
    windows = {f"lg-{home}-{side}" for home, _ in floors for side in ("nord", "sud")}
    require(
        occupied == floors
        and facades == windows
        and len(posts) == 8
        and used == set(EXPECTED),
        "Logge incomplete storeys, facades, pergola or kit",
    )


def verify_logge(root, objects, catalog):
    cost = 0
    for style, expected in EXPECTED.items():
        name = PREFIX + style
        row = catalog[name]
        require(
            any(tag.startswith("category:") for tag in row["tags"]),
            name + " Studio category",
        )
        cost += verify_prop(root, name, row, expected, "tools/assets/aurelia/logge.py")
    require(cost <= 16 * 1024**2, "Logge texture budget including mipmaps")
    verify_placements(objects)
    print(
        f"Verified Logge meshes and mountings, {cost:,} bytes of RGBA8 textures with mipmaps"
    )
