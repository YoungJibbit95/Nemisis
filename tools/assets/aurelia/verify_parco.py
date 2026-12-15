"""Check the planted study using only the committed meshes and their catalog."""

from collections import Counter


def verify_parco(objects, catalog):
    (water,) = [o for o in objects if o.get("assetId") == "env_aur_lago_acqua"]
    (ground,) = [o for o in objects if o["name"] == "Park grass"]
    # The GLB cooker relocates the lowest edge to local y=0. Keep it
    # just below the grass while the interior rises above the surface.
    surface = ground["position"][1] + ground["halfExtents"][1]
    if not 0 < surface - water["position"][1] < 0.01:
        raise ValueError("pond edge must intersect the park surface")
    minima = {
        "arboreto_pino": 6,
        "arboreto_palma": 4,
        "arboreto_jacaranda": 4,
        "arboreto_sughera": 4,
        "arboreto_azalea": 40,
        "arboreto_bosso": 40,
        "prato_riva": 40,
        "prato_sentiero": 70,
        "prato_raduno": 50,
        "selva_rocky_terrain_02": 8,
        "selva_forest_floor": 5,
        "selva_forrest_ground_01": 12,
    }
    plants = [
        item
        for item in objects
        if item.get("assetId", "").removeprefix("env_aur_") in minima
    ]
    density = Counter(item["assetId"] for item in plants)
    for name, count in minima.items():
        key = "env_aur_" + name
        row = catalog[key]
        if (
            density[key] < count
            or row["kind"] != "mesh"
            or "collision-box" in row["tags"]
        ):
            raise ValueError(f"{name} must be a planted, visual-only mesh")
    beds = [item for item in objects if item["name"] == "Park tall hedge wall"]
    for item in plants:
        x, y, z = item["position"]
        pitch, yaw, roll = item["rotationDegrees"]
        if pitch or roll or not -180 <= yaw <= 180:
            raise ValueError(f"{item['id']} needs a normalized planting angle")
        if item["kind"] != "mesh" or not (-147 < x < -51 and -73 < z < 73):
            raise ValueError(f"{item['id']} outside the park")
        if item["assetId"].endswith("_bosso"):
            # Thick foliage surrounds the solid core, with the root strip
            # concealed in the stone footing underneath it.
            if (
                not any(
                    abs(x - bed["position"][0]) <= bed["halfExtents"][0]
                    and abs(z - bed["position"][2]) <= bed["halfExtents"][2]
                    for bed in beds
                )
                or not 0.28 <= y <= 0.40
            ):
                raise ValueError(f"{item['id']} missing its hedge support")
        elif not -0.10 <= y <= 0.05:
            raise ValueError(f"{item['id']} unsupported planting")
        if -98.8 <= x <= -95.2 and -35 <= z <= -23:
            raise ValueError(f"{item['id']} on the bridge deck")
