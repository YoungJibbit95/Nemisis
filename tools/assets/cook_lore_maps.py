"""Cook concept maps from the authored metric layouts into the native Nemisis asset paths."""

import sys
import json
import struct
import re
from io import BytesIO
from PIL import Image
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent / "lore_maps"))
from layouts import worlds
import salvage_kit
import field_kit
from scenic_traffic import scenic_mesh, nysa_interceptor
from nysa_wreck import wreck
import nysa_leaf_sprays
import nysa_hinterland
from dressing import dress
from interiors import furnish
from station_equipment import place as place_equipment, plate_textures
from practicals import fixtures
from metal_surfaces import industrial_maps
from horizon import dome
from props import prop_mesh, PLACEMENTS
from geometry import write_mesh, make_materials
from surfaces import (
    HULL,
    GROUND,
    SIGN,
    SIGNAL,
    DECK,
    SKY,
    LEAF,
    BARK,
    ALLOY,
    EQUIPMENT_PLATE,
    surface,
    organic_surface,
    signage,
    encode,
    ROOT,
)


def metadata(path):
    with path.open("rb") as stream:
        stream.seek(12)
        length, _ = struct.unpack("<II", stream.read(8))
        doc = json.loads(stream.read(length))
    prims = doc["meshes"][0]["primitives"]
    positions = [doc["accessors"][p["attributes"]["POSITION"]] for p in prims]
    triangles = sum(doc["accessors"][p["indices"]]["count"] // 3 for p in prims)
    source = "tools/assets/cook_lore_maps.py"
    desc = dict(
        id=path.stem,
        source=source,
        export=path.relative_to(ROOT).as_posix(),
        category="environment",
        scale_meters=True,
        runtime_up_axis="Y",
        gameplay_forward_axis="+Z",
        origin="local base"
        if path.stem.endswith(("_near", "_far"))
        else "camera centered unit sphere"
        if "_sky" in path.stem
        else "local flight origin"
        if path.stem.endswith(("_atmos", "_interceptor"))
        else "world origin",
        collision="none",
        lods=[path.stem],
        license="original_project_asset",
        external_assets=False,
        generated_by=source,
        sockets=[],
        stats=dict(
            mesh_objects=1,
            triangles_estimate=triangles,
            material_batches=len(prims),
            embedded_images=len(doc.get("images", [])),
            min=[min(p["min"][i] for p in positions) for i in range(3)],
            max=[max(p["max"][i] for p in positions) for i in range(3)],
        ),
    )
    path.with_suffix(".metadata.json").write_text(
        json.dumps(desc, indent=2) + "\n", encoding="utf-8"
    )


def numbers(seq):
    return " ".join(f"{v:.5f}".rstrip("0").rstrip(".") or "0" for v in seq)


def refresh_catalog(slugs=None, group=None):
    """Touch generated entries only. Keep unrelated manual formatting and records."""
    path = ROOT / "configs/assets/nemisis_assets.json"
    with path.open(encoding="utf-8", newline="") as f:
        text = f.read()
    newline = "\r\n" if "\r\n" in text else "\n"
    records = {item["id"]: item for item in json.loads(text)["assets"]}
    additions = []
    for model in sorted((ROOT / "assets/generated/lore_maps").glob("*.glb")):
        ident = model.stem
        _, slug, layer = ident.split("_", 2)
        if slugs and slug not in slugs:
            continue
        if group and layer != group and not layer.startswith(group + "_"):
            continue
        size = model.stat().st_size
        if ident in records:
            if records[ident]["cooked"] != model.relative_to(ROOT).as_posix():
                raise ValueError(f"Asset ID already in use: {ident}")
            pat = (
                r'("id"\s*:\s*"'
                + re.escape(ident)
                + r'"[^{}]*?"estimated_bytes"\s*:\s*)\d+'
            )
            text, count = re.subn(pat, lambda m: m.group(1) + str(size), text)
            if count != 1:
                raise ValueError(f"Unexpected registry record: {ident}")
        else:
            record = dict(
                id=ident,
                kind="mesh",
                source="tools/assets/cook_lore_maps.py",
                cooked=model.relative_to(ROOT).as_posix(),
                streamable=True,
                priority=51 if layer == "core" else 48,
                estimated_bytes=size,
                tags=["environment", "lore_map", slug, layer],
            )
            additions.append(
                "    " + json.dumps(record, indent=2).replace("\n", "\n    ") + ",\n"
            )
    if additions:
        offset = text.index("    {", text.index('"assets"'))
        text = text[:offset] + "".join(additions).replace("\n", newline) + text[offset:]
    with path.open("w", encoding="utf-8", newline="") as f:
        f.write(text)


def cook_sky(spec):
    slug = spec["slug"]
    for suffix in ("", "_night"):
        source = ROOT / f"assets/source/lore_skies/{slug}{suffix}.jpg"
        path = ROOT / f"assets/generated/lore_maps/map_{slug}_sky{suffix}.glb"
        path.parent.mkdir(parents=True, exist_ok=True)
        write_mesh(path, dome(), spec, {SKY: (source.read_bytes(), "image/jpeg")})
        metadata(path)
        print(path.stem, path.stat().st_size, "bytes", flush=True)


def cook(w, group=None):
    dress(w)
    furnish(w)
    place_equipment(w)
    if w.slug == "nysa":
        nysa_leaf_sprays.build(w)
        nysa_hinterland.build(w.core)
    lights, night = fixtures(w)
    s = w.s
    slug = w.slug
    if slug == "nysa":
        lights.append(wreck(w))
    directory = ROOT / "assets/generated/lore_maps"
    directory.mkdir(parents=True, exist_ok=True)
    folder = ROOT / "assets/maps/prototypes"
    folder.mkdir(parents=True, exist_ok=True)
    mats = make_materials(s)
    lines = [
        "bounds " + numbers((s["size"][0] / 2, 52, s["size"][1] / 2)),
        "spawn " + numbers(s["spawn"]),
        "sky " + numbers(s["sky"]),
    ]
    lines.extend("light " + numbers(item) for item in lights)
    lines.extend(f"model {asset} " + numbers((*pivot, yaw)) for asset, pivot, yaw in w.models)
    kits = []
    if slug == "nysa":
        kits.append(("interceptor", nysa_interceptor()))
    for name, kit in (("salvage", salvage_kit), ("field", field_kit)):
        sites = kit.placements(slug)
        if not sites:
            continue
        width, height, depth = kit.bounds(slug)
        for idx, (x, y, z) in enumerate(sites):
            lines.append(f"model {name} " + numbers((x, y, z)))
            w.collider(
                f"{name}_{idx}",
                HULL,
                x,
                y + height / 2,
                z,
                width,
                height,
                depth,
                "cover",
            )
        kits.extend(
            [
                (name + "_near", kit.build(slug, True)),
                (name + "_far", kit.build(slug, False)),
            ]
        )
    for i, (x, y, z) in enumerate(PLACEMENTS[slug]):
        lines.append("prop " + numbers((x, y, z)))
        w.collider(f"instrument_{i}", HULL, x, y + 1.05, z, 0.98, 2.1, 0.98, "cover")
    for key, kind, *rest in w.boxes:
        *bounds, m = rest
        lines.append(f"box {key} {kind} " + numbers(bounds + list(mats[m][1])) + " 1")
    (folder / f"{slug}.map").write_text("\n".join(lines) + "\n", encoding="ascii")
    textures = {}
    occlusion_surfaces = set()
    for m, name in (
        (HULL, "cladding"),
        (GROUND, "substrate"),
        (SIGNAL, "enamel"),
        (DECK, "service_deck"),
        (ALLOY, "machined"),
    ):
        if m == GROUND and slug in ("kairon", "boreas", "khepra", "nysa"):
            maps = surface(slug, mats[m][1], 0.08, True)
        else:
            maps = industrial_maps("service_deck" if m == GROUND else name, mats[m][1])
            occlusion_surfaces.add(m)
        textures[m] = [(encode(im, True), "image/jpeg") for im in maps]
    textures[SIGN] = (
        encode(signage(s["labels"], tuple(c / 255 for c in s["light"]))),
        "image/png",
    )
    if slug in ("nysa", "helion"):
        textures[EQUIPMENT_PLATE] = [(encode(im), "image/png") for im in plate_textures(slug)]
        occlusion_surfaces.add(EQUIPMENT_PLATE)
        for m in (LEAF, BARK):
            textures[m] = [
                (encode(im, True), "image/jpeg") for im in organic_surface(m == BARK)
            ]
    if slug == "nysa":
        from surfaces import CANOPY, FOREST_STAND, PUDDLE, RAIN_CONCRETE, RAIN_SPRAY, natural_material, nysa_ground_surfaces, rainwater
        textures[FOREST_STAND] = [(encode(im, True), "image/jpeg") for im in nysa_leaf_sprays.textures(FOREST_STAND)]
        textures[PUDDLE] = [(encode(im), "image/png") for im in rainwater()]
        textures[CANOPY] = [(encode(im, True), "image/jpeg")
                            for im in natural_material("nysa_canopy", .78, .75)]
        textures[RAIN_SPRAY] = [(encode(im, True), "image/jpeg") for im in nysa_leaf_sprays.textures()]
        textures[RAIN_CONCRETE] = [(encode(im, True), "image/jpeg")
                                   for im in natural_material("nysa_rain_concrete", .75, .83)]
        for material, maps in nysa_ground_surfaces().items():
            textures[material] = [(encode(im, True), "image/jpeg") for im in maps]

    def small_texture(entry):
        data, mime = entry
        with Image.open(BytesIO(data)) as image:
            image.thumbnail((128, 128), Image.Resampling.LANCZOS)
            return encode(image, mime == "image/jpeg"), mime

    far_textures = {
        m: (
            [small_texture(im) for im in entry]
            if isinstance(entry, list)
            else small_texture(entry)
        )
        for m, entry in textures.items()
    }
    for layer, mesh in (
        ("core", w.core),
        ("detail", w.detail),
        ("prop_near", prop_mesh(slug, True)),
        ("prop_far", prop_mesh(slug, False)),
        ("night_lights", night),
        ("atmos", scenic_mesh(slug)),
        *kits,
    ):
        if group and layer != group and not layer.startswith(group + "_"):
            continue
        path = directory / f"map_{slug}_{layer}.glb"
        distant = layer.endswith("_far") or (slug == "nysa" and layer in ("atmos", "interceptor"))
        count = write_mesh(
            path, mesh, s, far_textures if distant else textures,
            occlusion_surfaces=occlusion_surfaces,
        )
        metadata(path)
        print(slug, layer, count, "triangles", path.stat().st_size, "bytes", flush=True)
    return s, w.rooms


if __name__ == "__main__":
    import argparse
    from layouts import SPECS

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", nargs="*", metavar="MAP")
    parser.add_argument("--skies-only", action="store_true")
    parser.add_argument("--layer", "--model-kit", dest="model_kit", choices=("core", "field", "salvage", "prop"))
    args = parser.parse_args()
    unknown = set(args.maps) - {s[0] for s in SPECS}
    if unknown:
        parser.error("Unknown map: " + ", ".join(sorted(unknown)))
    for arena in worlds():
        if not args.maps or arena.slug in args.maps:
            if not args.skies_only:
                cook(arena, args.model_kit)
            if not args.model_kit:
                cook_sky(arena.s)
    refresh_catalog(args.maps, args.model_kit)
