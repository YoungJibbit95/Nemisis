"""Verify the shipped Aurelia pairs offline, optionally comparing all texels with the raw JPEGs."""

import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct

import surface_layers as layers


def require(condition, label):
    if not condition:
        raise ValueError(f"Invalid Aurelia surface layer: {label}")


def verify_image(path):
    data = path.read_bytes()
    # Staged assets must be ordinary non-interlaced RGB8 PNGs without colour
    # profiles, gamma correction or an extra alpha channel.
    require(data[:8] == b"\x89PNG\r\n\x1a\n", path.name)
    require(data[8:29] == struct.pack(">I4sIIBBBBB", 13, b"IHDR", 1024, 1024, 8, 2, 0, 0, 0), path.name)
    pos = 33
    while data[pos + 4:pos + 8] == b"IDAT":
        pos += 12 + struct.unpack_from(">I", data, pos)[0]
    require(pos > 33 and data[pos:] == b"\0\0\0\0IEND\xaeB\x60\x82", path.name)
    return data


def verify_texels(raw, key, images):
    import numpy as np
    from PIL import Image

    def average(channel):
        source = layers.read_layer(raw, key, channel).astype(np.float64)
        return (source[::2, ::2] + source[1::2, ::2]
                + source[::2, 1::2] + source[1::2, 1::2]) * 0.25

    with Image.open(BytesIO(images["normal"])) as normal:
        decoded = np.asarray(normal) / 127.5 - 1
    target = average("nor_gl") / 127.5 - 1
    target /= np.linalg.norm(target, axis=2, keepdims=True)
    require(np.max(np.abs(decoded - target)) <= 1 / 255 + 1e-12, key + " tangent direction or UV")
    require((decoded[:, :, 2] > 0).all(), key + " normal hemisphere")
    with Image.open(BytesIO(images["orm"])) as orm:
        packed = np.asarray(orm)
    for channel, name in enumerate(("ao", "rough")):
        expected = np.floor(average(name) + 0.5)
        require(np.array_equal(packed[:, :, channel], expected), key + " " + name)
    require(not packed[:, :, 2].any(), key + " metallic")


def verify(output, raw):
    catalog = json.loads((layers.ROOT / "configs/assets/nemisis_assets.json").read_bytes())["assets"]
    records = []
    for source, recipe in layers.sources():
        name = recipe["id"]
        (asset,) = [a for a in catalog if a["id"] == name]
        base = layers.KIT / (name + ".jpg")
        require(asset["kind"] == "texture" and asset["cooked"] == base.as_posix(), name)
        require("surface-pbr" in asset["tags"], name + " material activation")
        digest = sha256((layers.ROOT / base).read_bytes()).hexdigest()
        require(digest == recipe["sha256"] == source["files"][source["basecolor"]]["sha256"], name)
        images = {
            kind: verify_image(output / layers.KIT / f"{name}.{kind}.png")
            for kind in ("normal", "orm")
        }
        records.append(layers.describe(source, recipe, images))
        if raw is not None:
            verify_texels(raw, source["source_key"], images)

    manifest = json.loads((output / layers.METADATA).read_bytes())
    require(len(records) == 5 and manifest == layers.metadata(records), "pairs, hashes or provenance")
    disk = sum(r[k]["bytes"] for r in records for k in ("normal", "orm"))
    resident = len(records) * 2 * manifest["rgba8_full_mip_bytes_per_image"]
    require(disk <= 18 * 1024**2 and resident <= 54 * 1024**2, "disk or full-mip RGBA8 budget")
    mode = "all texels" if raw is not None else "manifest and PNG headers"
    print(f"Verified five Aurelia pairs ({mode}), {disk:,} PNG bytes, {resident:,} RGBA8 bytes with mips")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, default=layers.ROOT)
    parser.add_argument("--source-root", type=Path, help="Compare against original files with Pillow and NumPy")
    options = parser.parse_args()
    verify(options.output_root, options.source_root)
