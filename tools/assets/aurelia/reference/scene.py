"""Cook the separate Aurelia route variant from the installed study and catalog."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
MAPS = Path("configs/maps")
BASE = MAPS / "aurelia-study.world.json"
REFERENCE = MAPS / "aurelia-reference.world.json"
CATALOG = "configs/assets/nemisis_assets.json"


def additions(base):
    result = []

    def mesh(key, model, x, y, z, yaw=0, size=1, **properties):
        result.append(dict(id="ref-" + key, name="Riviera | " + key.replace("-", " "),
                           position=[x, y, z], kind="mesh", assetId="env_aur_" + model,
                           rotationDegrees=[0, yaw, 0],
                           scale=list(size) if isinstance(size, tuple) else [size]*3, **properties))

    def solid(key, center, half):
        result.append(dict(id="ref-" + key, name="Riviera | " + key.replace("-", " "),
                           position=center, kind="box", halfExtents=half, blocksMovement=True))

    def stall(key, x, z, wide):
        # The same timber sizes, canopy overhang and detailed fascia as Fiera.
        parts = (160, 161, 162, 163) if wide else (384, 385, 386, 387)
        counter = base[f"obj-{parts[0]:04}"]
        for source, suffix in zip([*(f"obj-{i:04}" for i in parts),
                                   "aur-counter-trim-" + counter["id"],
                                   "fiera-obj-" + f"{parts[-1]:04}"],
                                  ("banco", "ovest", "est", "telo", "legno", "fiera")):
            part = base[source]
            dx, y, dz = part["position"]
            result.append(dict(part, id=f"ref-{key}-{suffix}", name=f"Riviera | {key} {suffix}",
                               position=[round(x+dx-counter["position"][0], 4), y,
                                         round(z+dz-counter["position"][2], 4)]))
        top = sum(o[1] for o in (counter["position"], counter["halfExtents"]))
        if wide:
            # The three baked oil flasks occupy the centre of the north edge.
            mesh(key+"-raccolto", "bottega_market", x-1.14, top, z-.04, -5, .82)
            mesh(key+"-arance", "citrus_crate", x+.29, top, z+.17, 8, .78)
            mesh(key+"-cesto", "lemon_basket", x-.29, top, z+.13, 9, .8)
            mesh(key+"-limoni", "bottega_market", x+1.14, top, z, 178, .84)
        else:
            mesh(key+"-raccolto", "bottega_market", x+.859, top, z-.03, 176, .74)
            mesh(key+"-arance", "citrus_crate", x-.24, top, z-.16, 4, .94)
            mesh(key+"-cesto", "lemon_basket", x-.96, top, z+.17, -9, .86)

    # Offset stands at the two ends of the arcade. Keep both sides of the street open.
    stall("agrumi", -30.15, 9.48, False)
    stall("raccolta", -48.71, 9.83, True)
    # Anchor awnings and cast iron to the positive-Z faces of the two open houses.
    for key, x, z, y, width in [("serra", -38, 4.47, 3.5, 1.08), ("rosa", -52, 3.71, 3.27, .91)]:
        mesh(key+"-sole", "passeggio_tenda", x, y-.67, z+.46, 0, (width,.9,1))
        mesh(key+"-balcone", "palazzo_balcony", x, y+.22, z+.33, 0, (width, .82, 1))
        mesh(key+"-fiori", "logge_gerani", x, y+.92, z+.74, 0, (width, .92, .91))
        mesh(key+"-edera", "passeggio_edera", x+2.6*width, 1.47, z+.038, 0, (.83,1.34,.92))
    mesh("serra-orologio", "logge_orologio", -40.08, 2.71, 5.14)
    mesh("rosa-insegna", "bottega_sign", -50.14, 2.55, 4.07)
    mesh("serra-vaso", "bottega_planter", -35.43, 0, 4.98, 3, .92, blocksMovement=True)

    # The wrought rails sit on their integral stone bases. The linked collision boxes
    # are kept inside the low part of the crest to preserve sight above it.
    for side, x, z, length in [("nord", -68.5, 9.91, .69), ("sud", -65.32, 14.08, .83)]:
        mesh("ferro-"+side, "giardino_bridge_rail", x, .022, z, 90, (.9,.92,length),
             blocksMovement=False)
        solid("ferro-"+side+".collider.1", [x,.481,z], [round(5.71*length,4),.459,.185])
    for key, x, z, yaw, size in [
        ("viale", -62.95, 15.92, 63, 1.17), ("teatro", -71.49, 8.29, -23, .91),
        ("lago", -86.01, -15.75, 99, 1.09)]:
        mesh(key+"-chioma", "arboreto_jacaranda", x, .01, z, yaw, size, blocksMovement=False)
        solid(key+"-chioma.collider.1", [x,1.045,z], [.118,1.03,.118])
    for i, (x,z,model,rot,scale) in enumerate([
        (-62.36,14.94,"arboreto_azalea",20,.99), (-64.39,14.77,"hydrangea",51,1.22),
        (-68.11,14.85,"bosco_ginestra",117,.85), (-70.68,9.21,"hydrangea",70,1.1),
        (-68.07,9.27,"arboreto_azalea",167,.91), (-66.98,9.14,"myrtle",22,.82),
        (-80.72,9.34,"arboreto_azalea",13,1.17), (-81.65,9.11,"bosco_oleandro",173,1.12),
        (-86.32,-6.39,"bosco_ginestra",119,.98), (-91.53,-5.51,"hydrangea",24,1.11),
        (-91.64,-4.63,"arboreto_azalea",95,.89), (-94.18,-8.58,"bosco_oleandro",67,.92),
        (-99.81,-16.13,"arboreto_azalea",-33,.93), (-100.17,-17.05,"hydrangea",42,1.21),
        (-99.73,-19.58,"bosco_ginestra",117,.92), (-99.8,-20.71,"myrtle",33,.69),
        (-105.66,-42.08,"hydrangea",-17,.82), (-107.8,-41.46,"arboreto_azalea",63,.96),
        (-114.37,-42.58,"bosco_ginestra",113,.77), (-115.18,-42.9,"myrtle",173,.59),
        (-121.67,-43.05,"hydrangea",115,.88), (-122.21,-42.27,"arboreto_azalea",10,.91),
    ]):
        mesh(f"giardino-{i+1:02}", model, x, .016, z, rot, scale)
    for i, (x,z,yaw,size) in enumerate([
        (-100.42,-27.58,120,.87), (-100.86,-28.3,25,.76), (-101.04,-30.83,-7,.92),
        (-107.66,-35.29,117,1.08), (-111.55,-36.91,83,.93),
        (-124.49,-34.06,108,.96), (-123.72,-33.39,-72,.73)]):
        mesh(f"ninfea-{i+1:02}", "passeggio_ninfee", x,.048,z,yaw,size)
    # PonteNord: pale stone and sage below the standing sightline. The
    # Belvedere core (riparo.py) is centred at local z=-.08, behind the pivot.
    mesh("riparo-ponte", "riparo_belvedere", -94.1, 0, -39.936,
         size=(.74,.8,.8), blocksMovement=False)
    solid("riparo-ponte.collider.1", [-94.1,.5656,-40], [.9028,.5656,.344])
    return result


def meadow_edges(base):
    """Keep the original roots and footprint on the five worn cross paths.

    The study overlays long meadow tufts on the four-metre mats. Cut the
    understorey lower than the individual tufts and move flowers to the verge.
    """
    cut = (
        240,241,242,243,244,247,248,252,253,257,296,300,301,304,305,306,308,309,312,313,317,319,
        1104,1121,1122,1131,1132,1404,1405,1406,1407,1409,1410,1411,1413,1415,1428,1429,
        1430,1431,1433,1434,1435,1436,1438,1496,1497,1498,1499,1512,1515,1516,1519,1520,
        1521,1522,1525,1540,1542,1543,1600,1604,1608,1610,1628,1629,1652,1653,1659,
        1692,1693,1694,1695,1708,1710,1711,1712,1714,1716,1717,1718,1721,1723,1738,1739,
        1796,1798,1803,1804,1820,1889,1906,1908,1994,1999,2004,2049,2054,2056,2058,
        2104,2106,2111,2112,2116)
    heights = {"env_aur_erba_4m": .16, "env_botany_meadow_mat_1m": .365,
               "env_aur_prato_sentiero": .34, "env_botany_grass_medium_02_a": .49,
               "env_botany_grass_medium_02_c": .33}
    for i in cut:
        plant = base[f"box-{i}"]
        plant["scale"][1] = round(heights[plant["assetId"]] * (.91+.02*(i%9)), 4)
    for i, z in [(265,4.27),(321,7.83),(1440,-25.13),(1443,-21.59),
                 (1545,-33.12),(1547,-36.96),(1743,-41.37)]:
        plant = base[f"box-{i}"]
        if not plant["assetId"].endswith(("urtica","celandine_01_e","vinca","heliophila","fern_02_d")):
            raise ValueError("Unexpected plant identity " + plant["id"])
        plant["position"][2] = z

    # Keep the mat's roots and footprint under the paved stop by the bridge.
    mat = base["aur-erba-sen-52-32"]
    if mat["assetId"] != "env_aur_erba_4m":
        raise ValueError("Unexpected plant identity " + mat["id"])
    mat["scale"][1] = .025


def cook(root):
    raw = (root/BASE).read_bytes()
    study = json.loads(raw)
    base = {o["id"]:o for o in study["objects"]}
    catalog = {o["id"]:o for o in json.loads((root/CATALOG).read_bytes())["assets"]}
    extra = additions(base)
    meadow_edges(base)
    objects = study["objects"] + extra
    if len(objects) >= 8192 or len({o["id"] for o in objects}) != len(objects):
        raise ValueError("Reference exceeds headroom or has conflicting IDs")
    for key in {o[field] for o in objects for field in ("assetId","textureAssetId") if field in o}:
        if not (root/catalog[key]["cooked"]).is_file():
            raise ValueError("Unresolved asset " + key)
    # Keep the presentation ID. GameApp, surface weather and the match loader use it.
    # Explicit mesh collision overrides and linked Studio boxes need schema 4.
    prefix = b'{"schemaVersion":4,"id":"aurelia-study","objects":[\n'
    data = prefix + b",\n".join(json.dumps(o,separators=(",",":")).encode()
                                for o in objects) + b"\n]}\n"
    if json.loads(data) != dict(study, schemaVersion=4, objects=objects):
        raise ValueError("Baseline changed during cook")
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--write", action="store_true", help="Update the reference map only")
    options = parser.parse_args()
    output = options.root/REFERENCE
    data = cook(options.root)
    if options.write:
        if output.is_symlink() or output.exists() and output.samefile(options.root/BASE):
            raise ValueError("Unexpected alias for reference map")
        output.write_bytes(data)
    if output.read_bytes() != data:
        raise SystemExit("Reference map is stale. Review changes before regenerating with --write.")
    print(output, len(json.loads(data)["objects"]), "objects")
