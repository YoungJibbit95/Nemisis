"""Verify the offline Aurelia catalog subset without art tools or network access."""

import argparse
import hashlib
import json
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/cook.py"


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
    require(len(doc["images"]) == 3 and all("bufferView" in i for i in doc["images"]), name)
    require(metadata["runtime_up_axis"] == "Y" and metadata["collision"] == "visual_only", name)
    count = 0
    for primitive in doc["meshes"][0]["primitives"]:
        material = doc["materials"][primitive["material"]]
        pbr = material["pbrMetallicRoughness"]
        refs = (pbr["baseColorTexture"], material["normalTexture"], pbr["metallicRoughnessTexture"])
        require({doc["textures"][r["index"]]["source"] for r in refs} == {0, 1, 2}, name)
        require(material.get("alphaMode", "OPAQUE") == "OPAQUE", name)
        count += doc["accessors"][primitive["indices"]]["count"]
    require(count == 3 * metadata.get("triangles", metadata.get("near_triangles")), name)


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
        require(source["license"] == "CC0-1.0" and source["authors"] and source["files"], key)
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
            require(metadata["id"] == name and metadata["export"] == record["cooked"], name)
            require(metadata["source"] == record["source"] == SCRIPT, name)
            require(metadata["external_assets"] == [source["page"]], name)
            require(all(metadata[k] == source[k] for k in ("authors", "license", "license_url")), name)
            require(len(data) == record["estimated_bytes"] == recipe["bytes"], name)
            require(hashlib.sha256(data).hexdigest() == recipe["sha256"] == metadata["sha256"], name)
            if mesh:
                verify_mesh(data, metadata, name)
            else:
                require(recipe["sha256"] == source["files"][source["basecolor"]]["sha256"], name)
                require(metadata["pixels"] == [2048, 2048] and data.startswith(b"\xff\xd8\xff"), name)
    require(seen and seen == {r["id"] for r in records if r.get("source") == SCRIPT}, "recipe coverage")
    if isinstance(catalog, list) and args.catalog:
        require(seen == set(by_id), "unexpected recipe records")
        print(f"Verified the {len(seen)} isolated Poly Haven exports")
        return
    stone_ids = {"env_aur_fountain", "env_aur_cupola", "env_aur_arch"}
    stone_script = "tools/assets/aurelia/stone.py"
    require(
        stone_ids == {r["id"] for r in records if r.get("source") == stone_script}, "stone coverage"
    )
    for name in sorted(stone_ids):
        record = by_id[name]
        require(
            record["kind"] == "mesh" and record["cooked"] == f"assets/generated/aurelia/{name}.glb",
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
    world = json.loads((args.root / "configs/maps/aurelia-study.world.json").read_bytes())
    objects = world["objects"]
    require(
        world["id"] == "aurelia-study" and len(objects) == len({o["id"] for o in objects}), "world IDs"
    )
    used = {o[k] for o in objects for k in ("assetId", "textureAssetId") if k in o}
    require((stone_ids | seen) <= used <= by_id.keys(), "world references")
    print(
        f"Passed {len(seen)} Aurelia catalog entries from {len(sources)} sources and three original meshes"
    )


if __name__ == "__main__":
    main()
