"""Verify the offline Aurelia catalog subset without art tools or network access."""

import argparse
import hashlib
import json
import math
import shutil
import struct
import subprocess
import sys
from itertools import product
from pathlib import Path
from tempfile import TemporaryDirectory

from verify_fiera import verify_fiera
from verify_scorcio import verify_scorcio
from verify_approdo import verify_approdo
from verify_arboreto import verify_arboreto
from verify_botteghe import verify_botteghe
from verify_canopies import verify_canopies
from verify_contrada import verify_contrada
from verify_galleria import verify_galleria
from verify_giardino import verify_giardino
from verify_lago import verify_lago
from verify_logge import verify_logge
from verify_vetrate import verify_vetrate
from verify_parco import verify_parco
from verify_prato import verify_prato
from verify_selva import verify_selva
from verify_citrus import verify_citrus
from verify_column import verify_column
from verify_garden_canopy import verify_garden_canopy
from verify_isolato import verify_isolato
from verify_vicoli import verify_houses, verify_walks
from verify_casa import verify_casa
from verify_passeggio import verify_passeggio
from verify_bosco import verify_bosco
from verify_erba import verify_erba
from verify_rione import verify_rione
from verify_riva import verify_riva
from verify_sentieri import verify_sentieri
from verify_belvedere import verify_belvedere
from verify_fornace import verify_fornace
from verify_market_detail import verify_market_detail
from verify_palazzo import verify_palazzo
from vegetation_lods import PLANTS, SCRIPT as VEGETATION_LOD_SCRIPT, vegetation_paths, verify_variant

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/cook.py"
STONE_SCRIPT = Path("tools/assets/aurelia/stone.py")
LIMESTONE = Path(
    "assets/generated/ambientcg/textures/tex_acg_limestone_check_basecolor.jpg"
)


def require(condition, label):
    if not condition:
        raise ValueError(f"Invalid Aurelia asset or catalog entry: {label}")


def verify_mesh(data, metadata, name):
    magic, version, size, head, kind = struct.unpack_from("<4sIII4s", data)
    require((magic, version, size, kind) == (b"glTF", 2, len(data), b"JSON"), name)
    doc = json.loads(data[20 : 20 + head])
    chunk_size, chunk_type = struct.unpack_from("<I4s", data, 20 + head)
    require(chunk_type == b"BIN\0" and chunk_size == len(data) - 28 - head, name)
    require(len(doc["meshes"]) == len(doc["nodes"]) == 1, name)
    require(
        len(doc["images"]) == 3 and all("bufferView" in i for i in doc["images"]), name
    )
    require(
        metadata["runtime_up_axis"] == "Y" and metadata["collision"] == "visual_only",
        name,
    )
    count = 0
    for primitive in doc["meshes"][0]["primitives"]:
        material = doc["materials"][primitive["material"]]
        pbr = material["pbrMetallicRoughness"]
        refs = (
            pbr["baseColorTexture"],
            material["normalTexture"],
            pbr["metallicRoughnessTexture"],
        )
        require(
            {doc["textures"][r["index"]]["source"] for r in refs} == {0, 1, 2}, name
        )
        require(material.get("alphaMode", "OPAQUE") == "OPAQUE", name)
        indices = doc["accessors"][primitive["indices"]]["count"]
        count += indices
        if "index_lod_triangles" in metadata:
            levels = primitive["extras"]["novacoreIndexLods"]
            require(len(levels) == 2 and len(doc["meshes"][0]["primitives"]) == 1, name)
            medium, far = [doc["accessors"][level] for level in levels]
            require(
                0 < far["count"] < medium["count"] < indices
                and all(
                    a["count"] % 3 == 0 and a["type"] == "SCALAR" for a in (medium, far)
                ),
                name,
            )
            require(
                metadata["index_lod_triangles"]
                == [indices // 3, medium["count"] // 3, far["count"] // 3],
                name,
            )
    require(
        count == 3 * metadata.get("triangles", metadata.get("near_triangles")), name
    )


def verify_stone_generator(root, cooked_paths):
    with TemporaryDirectory(prefix="aurelia-stone-") as temp:
        source = Path(temp) / "source"
        script = source / STONE_SCRIPT
        script.parent.mkdir(parents=True)
        shutil.copyfile(HERE / STONE_SCRIPT.name, script)
        limestone = source / LIMESTONE
        limestone.parent.mkdir(parents=True)
        shutil.copyfile(root / LIMESTONE, limestone)
        generated = source / "assets/generated/aurelia"
        subprocess.run(
            [sys.executable, "-B", "-c", "import stone"], cwd=script.parent, check=True
        )
        require(not generated.exists(), "importing stone created a cook directory")

        output = Path(temp) / "cook"
        subprocess.run(
            [sys.executable, "-B", str(script), "--output-root", str(output)],
            cwd=source,
            check=True,
        )
        require(not generated.exists(), "isolated cook wrote to the source directory")
        for relative in cooked_paths:
            staged = output / relative
            require(staged.is_file(), f"isolated cook missing {relative.as_posix()}")
            staged_meta = json.loads(staged.with_suffix(".metadata.json").read_bytes())
            tracked_meta = json.loads(
                (root / relative).with_suffix(".metadata.json").read_bytes()
            )
            payload = staged.read_bytes()
            require(payload[:4] == b"glTF", relative.as_posix())
            require(
                staged_meta.pop("sha256") == hashlib.sha256(payload).hexdigest(),
                relative.as_posix(),
            )
            # Geometry uses the platform math library. Check the digest against each
            # recook and the remaining metadata against the committed asset.
            tracked_meta.pop("sha256")
            require(
                staged_meta == tracked_meta,
                f"isolated cook changed metadata for {relative.name}",
            )


def box_bounds(box):
    return tuple((p - r, p + r) for p, r in zip(box["position"], box["halfExtents"]))


def mesh_bounds(data):
    head = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + head])
    positions = [
        doc["accessors"][p["attributes"]["POSITION"]]
        for p in doc["meshes"][0]["primitives"]
    ]
    return tuple(
        (min(p["min"][axis] for p in positions), max(p["max"][axis] for p in positions))
        for axis in range(3)
    )


def placed_bistro_bounds(obj, bounds):
    pitch, yaw, roll = obj.get("rotationDegrees", (0, 0, 0))
    scale = obj.get("scale", (1, 1, 1))
    corners = [
        [value * factor for value, factor in zip(point, scale)]
        for point in product(*bounds)
    ]
    # The scene renderer applies roll, pitch and yaw before translation.
    for angle, a, b in ((roll, 0, 1), (pitch, 1, 2), (yaw, 2, 0)):
        radians = math.radians(angle)
        sine, cosine = math.sin(radians), math.cos(radians)
        for corner in corners:
            u, v = corner[a], corner[b]
            corner[a], corner[b] = cosine * u - sine * v, sine * u + cosine * v
    return tuple(
        (p + min(axis), p + max(axis))
        for p, axis in zip(obj["position"], zip(*corners))
    )


def verify_market_clearances(root, objects, by_id):
    bistro = {"env_aur_bistro_chair", "env_aur_bistro_table"}
    bounds = {
        name: mesh_bounds((root / by_id[name]["cooked"]).read_bytes())
        for name in bistro
    }
    solid_boxes = [
        obj
        for obj in objects
        if obj["kind"] == "box" and obj.get("blocksMovement", True)
    ]
    solids = {obj["id"]: box_bounds(obj) for obj in solid_boxes}
    planters = {
        obj["id"]: solids[obj["id"]]
        for obj in solid_boxes
        if obj["name"] == "Piazza | Planter"
    }
    overlaps = []
    for obj in objects:
        asset = obj.get("assetId")
        if asset in bistro:
            occupied = placed_bistro_bounds(obj, bounds[asset])
            obstacles = planters
        elif obj["name"] == "Mercato | Herb bed":
            occupied = box_bounds(obj)
            obstacles = solids
        else:
            continue
        for key, box in obstacles.items():
            if key != obj["id"] and all(
                min(b, d) - max(a, c) > 1e-5 for (a, b), (c, d) in zip(occupied, box)
            ):
                overlaps.append(f"{obj['id']} / {key}")
    require(not overlaps, "market placements overlap: " + ", ".join(overlaps))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=HERE.parents[2])
    parser.add_argument("--catalog", type=Path)
    args = parser.parse_args()
    path = args.catalog or args.root / "configs/assets/nemisis_assets.json"
    catalog = json.loads(path.read_bytes())
    records = catalog if isinstance(catalog, list) else catalog["assets"]
    by_id = {r["id"]: r for r in records}
    require(len(records) == len(by_id), "duplicate catalog ID")
    sources = json.loads((HERE / "sources.json").read_bytes())["sources"]
    seen = set()
    for source in sources:
        key = source["source_key"]
        require(source["page"] == "https://polyhaven.com/a/" + key, key)
        require(
            source["license"] == "CC0-1.0" and source["authors"] and source["files"],
            key,
        )
        for recipe in source["exports"]:
            name = recipe["id"]
            require(name not in seen and name in by_id, name)
            seen.add(name)
            record = by_id[name]
            mesh = "geometry" in source
            expected = (name + ".glb") if mesh else ("textures/" + name + ".jpg")
            require(record["kind"] == ("mesh" if mesh else "texture"), name)
            require(record["cooked"] == "assets/generated/aurelia/" + expected, name)
            groups = [tag for tag in record["tags"] if tag.startswith("category:")]
            require(groups == ["category:" + recipe["category"]], name)
            cooked = args.root / record["cooked"]
            data = cooked.read_bytes()
            metadata = json.loads(cooked.with_suffix(".metadata.json").read_bytes())
            require(
                metadata["id"] == name and metadata["export"] == record["cooked"], name
            )
            require(metadata["source"] == record["source"] == SCRIPT, name)
            require(metadata["external_assets"] == [source["page"]], name)
            require(
                all(
                    metadata[k] == source[k]
                    for k in ("authors", "license", "license_url")
                ),
                name,
            )
            require(len(data) == record["estimated_bytes"] == recipe["bytes"], name)
            require(
                hashlib.sha256(data).hexdigest()
                == recipe["sha256"]
                == metadata["sha256"],
                name,
            )
            if mesh:
                require(
                    bool(recipe.get("index_lods"))
                    == ("index_lod_triangles" in metadata),
                    name,
                )
                verify_mesh(data, metadata, name)
                if recipe.get("index_lods"):
                    profile = "parco_recipes/" + name + ".indices.zlib"
                    require(
                        metadata["index_lod_recipe"]
                        == "tools/assets/aurelia/" + profile,
                        name,
                    )
                    require(
                        metadata["index_lod_recipe_sha256"]
                        == hashlib.sha256((HERE / profile).read_bytes()).hexdigest(),
                        name,
                    )
                if "canopy_size" in recipe:
                    sizes = metadata["texture_dimensions"].values()
                    require(
                        sorted(sizes) == [[512, 512], [1024, 1024], [1024, 1024]], name
                    )
                    require("1k" in record["tags"] and "2k" not in record["tags"], name)
                    require(
                        metadata["near_triangles"] <= recipe["triangle_budget"], name
                    )
                    require(
                        metadata["cutout_checks"][0][
                            "retained_triangle_centroid_coverage"
                        ]
                        >= 0.96,
                        name,
                    )
            else:
                require(
                    recipe["sha256"] == source["files"][source["basecolor"]]["sha256"],
                    name,
                )
                require(
                    metadata["pixels"] == [2048, 2048]
                    and data.startswith(b"\xff\xd8\xff"),
                    name,
                )
    require(
        seen and seen == {r["id"] for r in records if r.get("source") == SCRIPT},
        "recipe coverage",
    )
    if isinstance(catalog, list) and args.catalog:
        require(seen == set(by_id), "unexpected recipe records")
        print(f"Verified the {len(seen)} isolated Poly Haven exports")
        return
    stone_ids = {"env_aur_fountain", "env_aur_cupola", "env_aur_arch"}
    stone_script = STONE_SCRIPT.as_posix()
    require(
        stone_ids == {r["id"] for r in records if r.get("source") == stone_script},
        "stone coverage",
    )
    for name in sorted(stone_ids):
        record = by_id[name]
        require(
            record["kind"] == "mesh"
            and record["cooked"] == f"assets/generated/aurelia/{name}.glb",
            name,
        )
        cooked = args.root / record["cooked"]
        data = cooked.read_bytes()
        meta = json.loads(cooked.with_suffix(".metadata.json").read_bytes())
        require(
            meta["id"] == name
            and meta["source"] == stone_script
            and meta["export"] == record["cooked"],
            name,
        )
        require(data[:4] == b"glTF" and len(data) == record["estimated_bytes"], name)
        require(hashlib.sha256(data).hexdigest() == meta["sha256"], name)
        material = (args.root / by_id[meta["material_asset"]]["cooked"]).read_bytes()
        require(hashlib.sha256(material).hexdigest() == meta["material_sha256"], name)
    world = json.loads(
        (args.root / "configs/maps/aurelia-study.world.json").read_bytes()
    )
    objects = world["objects"]
    require(
        world["id"] == "aurelia-study"
        and len(objects) == len({o["id"] for o in objects}),
        "world IDs",
    )
    used = {o[k] for o in objects for k in ("assetId", "textureAssetId") if k in o}
    require((stone_ids | seen) <= used <= by_id.keys(), "world references")
    verify_approdo(args.root, objects, by_id)
    verify_scorcio(args.root, objects, by_id)
    verify_fiera(args.root, objects, by_id, verify_mesh)
    verify_market_clearances(args.root, objects, by_id)
    verify_stone_generator(
        args.root, [Path(by_id[name]["cooked"]) for name in sorted(stone_ids)]
    )
    verify_canopies(args.root, objects, by_id, verify_mesh)
    verify_citrus(args.root)
    verify_palazzo(args.root)
    verify_column(args.root)
    verify_garden_canopy(args.root, by_id, used)
    for plant, height, budget in (
        ("myrtle", (0.85, 1.25), 22000),
        ("cypress", (8.0, 9.0), 11016),
        ("cypress_aria", (8.0, 9.0), 11016),
        ("cypress_riva", (8.0, 9.0), 11016),
    ):
        name = "env_aur_" + plant
        record = by_id[name]
        near, cooked = vegetation_paths(plant)
        path = cooked.as_posix()
        require(
            name in used and record["kind"] == "mesh" and record["cooked"] == path, name
        )
        mesh = args.root / path
        data = mesh.read_bytes()
        meta = json.loads(mesh.with_suffix(".metadata.json").read_bytes())
        require(meta["id"] == name and meta["export"] == path, name)
        require(meta["source"] == record["source"] == VEGETATION_LOD_SCRIPT, name)
        near_glb = args.root / near
        source_hash = hashlib.sha256(near_glb.read_bytes()).hexdigest()
        require(meta["near_export"] == near.as_posix() and meta["near_sha256"] == source_hash == PLANTS[plant][0], name)
        require(meta["license"] == "Original Nemisis artwork", name)
        require(height[0] <= meta["dimensions_m"][1] <= height[1], name)
        require(
            0 < meta["triangles"] <= budget and len(data) == record["estimated_bytes"],
            name,
        )
        require(meta["sha256"] == hashlib.sha256(data).hexdigest(), name)
        verify_mesh(data, meta, name)
        verify_variant(plant, near_glb, mesh)
        if plant.startswith("cypress"):
            require(meta["dimensions_m"] == [1.79839, 8.60817, 1.88756], name)
            require(all(n <= limit for n, limit in zip(meta["index_lod_triangles"],
                        (11016, 7992, 7056), strict=True)), name)
            require("collision-box" not in record["tags"] and "tree" in record["tags"], name)
    verify_market_detail(args.root)
    verify_isolato(args.root)
    verify_houses(objects, by_id)
    verify_walks(objects)
    verify_belvedere(args.root, objects, by_id, verify_mesh)
    verify_fornace(args.root, objects, by_id, verify_mesh)
    verify_sentieri(objects)
    verify_rione(args.root, objects, by_id, verify_mesh)
    verify_casa(args.root)
    verify_passeggio(args.root)
    verify_bosco(args.root)
    verify_erba(args.root)
    verify_botteghe(args.root, objects, by_id)
    verify_contrada(args.root)
    verify_logge(args.root, objects, by_id)
    verify_galleria(args.root)
    verify_giardino(args.root)
    verify_lago(args.root)
    verify_riva(args.root, objects, by_id)
    verify_vetrate(args.root)
    require(
        {"env_aur_lago_acqua", "env_aur_vetrate_libreria"} <= used,
        "pond and shopfront must be present in the authored study",
    )
    verify_arboreto(args.root)
    verify_selva(args.root)
    verify_prato(args.root)
    verify_parco(objects, by_id)
    print(
        f"Verified Aurelia with {len(objects)} objects and {len(used)} asset references"
    )


if __name__ == "__main__":
    main()
