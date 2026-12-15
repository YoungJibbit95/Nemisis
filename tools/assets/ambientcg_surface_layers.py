"""Verify five ambientCG surface pairs using only Python's standard library.

Use --cook to rebuild from the tracked tile GLBs with Pillow 11.3.0
(libjpeg-turbo 3.1.1) and NumPy 2.3.1. No source downloads or catalog edits.
"""

import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[2]
KIT = Path("assets/generated/ambientcg")
TEXTURES = KIT / "textures"
METADATA = TEXTURES / "surface_layers.metadata.json"
SLUGS = ("black_brick", "limestone_check", "wood_parquet", "damaged_plaster", "dark_gravel")
SIZE = 512
MIP_BYTES = sum(4 * (SIZE >> i) ** 2 for i in range(SIZE.bit_length()))


def require(condition, label):
    if not condition:
        raise ValueError(f"Invalid ambientCG surface: {label}")


def tile_images(data, name):
    """Follow glTF material references, including the shared AO and MR slot."""
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", data)
    require((magic, version, length, kind) == (b"glTF", 2, len(data), b"JSON"), name)
    doc = json.loads(data[20:20 + size])
    binary_size, kind = struct.unpack_from("<I4s", data, 20 + size)
    binary = data[28 + size:]
    require(kind == b"BIN\0" and len(binary) == binary_size, name)
    (material,) = doc["materials"]
    pbr = material["pbrMetallicRoughness"]
    require(material["occlusionTexture"] == pbr["metallicRoughnessTexture"], name + " packed ORM")

    def image(slot, mime):
        require(slot.get("texCoord", 0) == 0 and not slot.get("extensions"), name + " UV set")
        source = doc["textures"][slot["index"]]["source"]
        record = doc["images"][source]
        view = doc["bufferViews"][record["bufferView"]]
        require(record["mimeType"] == mime and view["buffer"] == 0, name + " image")
        start = view.get("byteOffset", 0)
        end = start + view["byteLength"]
        require(0 <= start < end <= len(binary), name + " image bounds")
        return binary[start:end]

    return {
        "basecolor": image(pbr["baseColorTexture"], "image/jpeg"),
        "normal": image(material["normalTexture"], "image/jpeg"),
        "orm": image(material["occlusionTexture"], "image/png"),
    }


def load_pair(item, catalog, require_tag):
    slug = item["slug"]
    name = f"tex_acg_{slug}_basecolor"
    mesh = f"env_acg_{slug}_tile_2m"
    tile = KIT / (mesh + ".glb")
    base = TEXTURES / (name + ".jpg")
    (asset,) = [a for a in catalog if a["id"] == name]
    require(asset["kind"] == "texture" and asset["cooked"] == base.as_posix(), name)
    if require_tag:
        require("surface-pbr" in asset["tags"], name + " material activation")
    meta = json.loads((ROOT / tile.with_suffix(".metadata.json")).read_bytes())
    require(meta["id"] == mesh and meta["export"] == tile.as_posix(), name + " tile")
    require(meta["license"] == "CC0-1.0" and meta["external_assets"] == [item["page"]], name + " license")
    require(meta["source"] == "tools/assets/cook_ambientcg.py", name + " NormalGL source")
    data = (ROOT / tile).read_bytes()
    require(sha256(data).hexdigest() == meta["sha256"], name + " GLB hash")
    inputs = tile_images(data, name)
    require(inputs["basecolor"] == (ROOT / base).read_bytes(), name + " base colour alignment")
    require(sha256(inputs["basecolor"]).hexdigest() == meta["basecolor_sha256"], name + " colour hash")
    return {
        "id": name,
        "page": item["page"],
        "archive_sha256": item["sha256"],
        "tile": tile.as_posix(),
        "tile_sha256": meta["sha256"],
        "embedded_sha256": {k: sha256(v).hexdigest() for k, v in inputs.items()},
        "authored_occlusion": item["occlusion"],
    }, inputs


def cook(kind, data, authored_occlusion):
    import numpy as np
    from PIL import Image

    with Image.open(BytesIO(data), formats=["JPEG" if kind == "normal" else "PNG"]) as image:
        require(image.mode == "RGB" and image.size == (1024, 1024), kind + " input")
        src = np.asarray(image)
    # Match the original base colour footprint without changing UV orientation.
    blocks = src.reshape(SIZE, 2, SIZE, 2, 3).sum(axis=(1, 3), dtype=np.int32)
    if kind == "normal":
        direction = blocks - 4 * 127.5
        require((direction[:, :, 2] > 0).all(), "normal hemisphere")
        direction /= np.linalg.norm(direction, axis=2, keepdims=True)
        reduced = np.rint(127.5 * (direction + 1))
    else:
        require(not src[:, :, 2].any(), "unexpected metal in a dielectric")
        require(authored_occlusion or (src[:, :, 0] == 255).all(), "missing AO must be neutral")
        reduced = (blocks + 2) // 4
    out = BytesIO()
    Image.fromarray(reduced.astype(np.uint8)).save(out, "PNG", compress_level=6)
    return out.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cook", action="store_true", help="Write companion images and metadata")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--require-tag", action="store_true", help="Require surface-pbr in the game catalog")
    args = parser.parse_args()
    catalog = json.loads((ROOT / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
    sources = json.loads(Path(__file__).with_name("ambientcg_sources.json").read_bytes())
    require(sources["provider"] == "ambientCG" and sources["license"] == "CC0-1.0", "kit license")
    records, outputs = [], {}
    for slug in SLUGS:
        (item,) = [s for s in sources["sources"] if s["slug"] == slug]
        entry, inputs = load_pair(item, catalog, args.require_tag)
        for kind in ("normal", "orm"):
            path = TEXTURES / f"{entry['id']}.{kind}.png"
            if args.cook:
                data = cook(kind, inputs[kind], item["occlusion"])
            else:
                data = (args.output_root / path).read_bytes()
            header = struct.pack(">I4sIIBBBBB", 13, b"IHDR", SIZE, SIZE, 8, 2, 0, 0, 0)
            require(data.startswith(b"\x89PNG\r\n\x1a\n" + header), path.name)
            require(data[37:41] == b"IDAT" and data.endswith(b"IEND\xaeB\x60\x82"), path.name)
            entry[kind] = {"export": path.as_posix(), "bytes": len(data), "sha256": sha256(data).hexdigest()}
            outputs[path] = data
        records.append(entry)
    disk = sum(map(len, outputs.values()))
    resident = len(outputs) * MIP_BYTES
    require(len(outputs) == 10 and disk <= 5 * 1024**2 and resident <= 14 * 1024**2, "kit budget")
    manifest = {
        "source": "tools/assets/ambientcg_surface_layers.py",
        "license": sources["license"],
        "license_url": sources["license_url"],
        "license_source": sources["license_source"],
        "pixels": [SIZE, SIZE],
        "color_space": "linear",
        "normal": "RGB tangent XYZ, OpenGL +Y",
        "orm": "RGB occlusion, roughness, metallic (zero)",
        "rgba8_full_mip_bytes_per_image": MIP_BYTES,
        "surfaces": records,
    }
    metadata = args.output_root / METADATA
    if args.cook:
        metadata.parent.mkdir(parents=True, exist_ok=True)
        for path, data in outputs.items():
            (args.output_root / path).write_bytes(data)
        metadata.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    else:
        require(manifest == json.loads(metadata.read_bytes()), "layer hashes or tile provenance")
    print(f"Five ambientCG pairs, {disk:,} PNG bytes, {resident:,} RGBA8 bytes with mips")


if __name__ == "__main__":
    main()
