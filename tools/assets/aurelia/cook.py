"""Reproduce the curated Aurelia study from pinned, external Poly Haven files."""

import argparse
import importlib.util
import json
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/cook.py"
KIT = Path("assets/generated/aurelia")


def write_json(path, value):
    path.write_text(
        json.dumps(value, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )


def load_cooker(tools, name):
    spec = importlib.util.spec_from_file_location(name, tools / name / "cook.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def orient_rigid_nodes(source, contents, architecture, industrial):
    # The source contains independently transformed chairs and shrub variants.
    # Preserve the industrial cooker's glTF quaternion convention before handing
    # each rigid part to the architecture or botany cooker's base-centering step.
    doc, buffer = architecture.source_document({"model": source["geometry"]}, contents)
    binary = bytearray(buffer)
    written = set()
    for node in doc["nodes"]:
        if set(node) - {"name", "mesh", "rotation", "translation"}:
            raise ValueError(f"Unsupported rigid transform on {node['name']}")
        parts = industrial.parts(doc, contents, [node])
        primitives = doc["meshes"][node["mesh"]]["primitives"]
        for (_, vertices, _), primitive in zip(parts, primitives, strict=True):
            for key, values in [
                ("POSITION", vertices[:, :3]),
                ("NORMAL", vertices[:, 3:6]),
            ]:
                index = primitive["attributes"][key]
                if index in written:
                    raise ValueError(
                        "Shared rigid accessor requires an explicit instance bake"
                    )
                industrial.accessor(doc, binary, index)[:] = values
                written.add(index)
        node.pop("rotation", None)
        node.pop("translation", None)
    contents[doc["buffers"][0]["uri"]] = bytes(binary)
    contents[source["geometry"]] = json.dumps(doc).encode()
    return doc, binary


def cook_prop(source, recipe, doc, binary, contents, architecture):
    data, triangles, dims, sizes = architecture.pack(recipe, doc, binary, contents)
    metadata = {
        "id": recipe["id"],
        "source": SCRIPT,
        "export": "",
        "category": "environment",
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "base_center",
        "dimensions_m": dims,
        "target_dimensions_m": dims,
        "collision": "visual_only",
        "sockets": [],
        "lods": [],
        "triangles": triangles,
        "texture_sizes": sizes,
        "license": source["license"],
        "external_assets": [source["page"]],
        "source_nodes": recipe["nodes"],
        "sha256": architecture.digest(data),
    }
    return data, metadata


def cook_shrub(source, recipe, contents, source_root, output_root, botany):
    if "canopy_size" in recipe:
        from parco import plant_channels

        contents = plant_channels(source, recipe, contents, botany)
    # The existing silhouette cutter writes to its own kit path. Isolate that
    # temporary product so the original botany catalog can never be overwritten.
    with TemporaryDirectory(dir=output_root) as tmp:
        temp = Path(tmp)
        (temp / "assets/generated/botany").mkdir(parents=True)
        metadata = botany.cook(source, recipe, contents, source_root, temp)
        payload = (temp / metadata["export"]).read_bytes()
        if recipe.get("index_lods"):
            from parco_lods import bake

            tiers = HERE / "parco_recipes" / (recipe["id"] + ".indices.zlib")
            payload, lod_metadata = bake(payload, tiers, temp)
            metadata.update(lod_metadata)
        return payload, metadata


def cook_color(source, recipe, source_root, download, terrain):
    name = source["basecolor"]
    cache = source_root / source["source_key"]
    data = terrain.verified_source(
        {"file": name, **source["files"][name]}, cache, download
    )
    with Image.open(cache / name, formats=["JPEG"]) as image:
        if image.mode != "RGB" or image.size != (2048, 2048):
            raise ValueError(f"{name} must be a 2K RGB base color")
        image.verify()
    metadata = {
        "id": recipe["id"],
        "source": SCRIPT,
        "export": "",
        "category": "environment",
        "license": source["license"],
        "license_url": source["license_url"],
        "authors": source["authors"],
        "external_assets": [source["page"]],
        "pixels": [2048, 2048],
        "color_space": "sRGB",
        "channel": "basecolor",
        "sha256": terrain.digest(data),
    }
    return data, metadata


def export(source, recipe, data, metadata, output_root, digest):
    name = recipe["id"]
    mesh = "geometry" in source
    path = KIT / (name + ".glb") if mesh else KIT / "textures" / (name + ".jpg")
    if len(data) != recipe["bytes"] or digest(data) != recipe["sha256"]:
        raise ValueError(
            f"Cooked output changed for {name}. Check pinned input and cook dependencies."
        )
    metadata.update(
        source=SCRIPT,
        export=path.as_posix(),
        license_url=source["license_url"],
        authors=source["authors"],
    )
    output = output_root / path
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(data)
    write_json(output.with_suffix(".metadata.json"), metadata)
    resolution = "1k" if recipe.get("canopy_size") == 1024 else "2k"
    tags = ["environment", "aurelia", "polyhaven", "cc0", resolution, *recipe["tags"]]
    entry = {
        "id": name,
        "kind": "mesh" if mesh else "texture",
        "source": SCRIPT,
        "cooked": path.as_posix(),
    }
    if mesh:
        entry.update(streamable=True, priority=42)
    else:
        tags.extend(["surface", "basecolor"])
    entry.update(
        estimated_bytes=len(data), tags=[*tags, "category:" + recipe["category"]]
    )
    return entry


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, required=True)
    parser.add_argument("--records", type=Path, required=True)
    parser.add_argument(
        "--surface-layers", action="store_true",
        help="Cook PBR box surfaces from the 15 extra pinned JPEGs in the source cache",
    )
    parser.add_argument("--tools-root", type=Path, default=HERE.parent)
    parser.add_argument(
        "--download", action="store_true", help="Acquire missing pinned sources only"
    )
    args = parser.parse_args()
    architecture, industrial, botany, terrain = (
        load_cooker(args.tools_root, kit)
        for kit in ["architecture", "industrial", "botany", "terrain_hd"]
    )
    botany.cv2.setNumThreads(1)
    args.output_root.mkdir(parents=True, exist_ok=True)
    manifest = json.loads((HERE / "sources.json").read_bytes())
    records = []
    for source in manifest["sources"]:
        key = source["source_key"]
        if (
            source["license"] != "CC0-1.0"
            or source["page"] != "https://polyhaven.com/a/" + key
        ):
            raise ValueError(f"Unexpected asset rights or origin for {key}")
        if "geometry" in source:
            contents = architecture.files(
                dict(source, key=key), args.source_root, args.download
            )
            doc, binary = orient_rigid_nodes(source, contents, architecture, industrial)
        for recipe in source["exports"]:
            if "basecolor" in source:
                data, metadata = cook_color(
                    source, recipe, args.source_root, args.download, terrain
                )
            elif "alpha" in source:
                data, metadata = cook_shrub(
                    source, recipe, contents, args.source_root, args.output_root, botany
                )
            else:
                data, metadata = cook_prop(
                    source, recipe, doc, binary, contents, architecture
                )
            records.append(
                export(
                    source,
                    recipe,
                    data,
                    metadata,
                    args.output_root,
                    architecture.digest,
                )
            )
    if args.surface_layers:
        from surface_layers import export_layers

        layered = export_layers(args.source_root, args.output_root)
        for record in records:
            if record["id"] in layered:
                record["tags"].insert(-1, "surface-pbr")
    write_json(args.records, records)
    print(
        f"{len(records)} verified Aurelia assets, {sum(r['estimated_bytes'] for r in records):,} bytes"
    )


if __name__ == "__main__":
    main()
