"""Cook linear 1K companions for the existing Aurelia 2K base colours.

Run from the game root with Pillow 11.3.0 (libjpeg-turbo 3.1.1) and NumPy 2.3.1.
The source root contains the original Poly Haven JPEGs under each source key.
No downloads, generated base colours, new catalog IDs or colour transforms.
"""

import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
KIT = Path("assets/generated/aurelia/textures")
METADATA = KIT / "surface_layers.metadata.json"
SIZE = 1024
MIP_BYTES = sum(4 * (SIZE >> i) ** 2 for i in range(SIZE.bit_length()))

# The matching base-colour hashes, licensing and attribution live in sources.json.
# Each tuple pins a 2K OpenGL normal, ambient occlusion and roughness, in that order.
CHANNELS = ("nor_gl", "ao", "rough")
HASHES = {
    "patterned_cobblestone_02": (
        "cc6cb8304fd70f13c673d593af91211190599587bbd195ea15873053d5da277c",
        "1709d9ab92b2480b6a64486c3c4e8339d5880a2cbd8426a15c6ea44934576301",
        "52f30d65bc1d86714d6538684abfe8ebdd542cab853f7c78605848ea0af4c8c4",
    ),
    "clay_plaster": (
        "126f8d299022ed26fa70e0fa213d2b34db58e1f9aced1ee571902b575dced754",
        "374987244b6599abc3ed1a672e9ac43254186ffa661a9d2f1a6dcf309082ef8f",
        "56bb3e5a38f5d58227d53bde1b7423a72169511d491f2c057b5d6be153bef51a",
    ),
    "marble_mosaic_tiles": (
        "c64bbabdfc0e14b519f8a4c6882751f2b31f01c1cdb71c30969f2f605eeca29a",
        "570fba3595cc3953f71b6d695ab12ad33feb3b593cad276fc0825f723ba44d25",
        "fd7aaa733a510cadf27c0c0b347a50970a88f30d4aa4999c7df67cf766590798",
    ),
    "old_stone_wall_02": (
        "1d48b89ad413e1f3b1fb3a5941d0b8fcbd896930aa289a6373013305d2814d66",
        "3883141d33059d019a63fa514d6e7677e9d761a1673508c76de65e8ff4e163f0",
        "59cc58af7591ec1f9aa598277b6a7a9d23ef48d92be7c4260a90acbc5d86e871",
    ),
    "broken_brick_wall": (
        "fe0c21fadac6afc91585964f968d49e7b4c3c13a35104ae8c167895a2cbcbbb4",
        "d54ff22e19ba538e873f1c1341b38b5d0f228427defa582c9ffb363560374438",
        "f85c1e0ca3c0a9cd9d30db0cbaf069c7c9cafd13091538fe35c97b3bbba3ad9e",
    ),
}


def sources():
    entries = json.loads((HERE / "sources.json").read_bytes())["sources"]
    for key in HASHES:
        (source,) = [s for s in entries if s["source_key"] == key]
        (recipe,) = source["exports"]
        if (source["license"] != "CC0-1.0" or not source["authors"]
                or source["basecolor"] != f"{key}_diff_2k.jpg"
                or recipe["id"] != f"tex_thd_aur_{key}_basecolor"):
            raise ValueError(f"Unexpected Aurelia base colour or attribution for {key}")
        yield source, recipe


def read_layer(raw, key, channel):
    import numpy as np
    from PIL import Image

    path = raw / key / f"{key}_{channel}_2k.jpg"
    data = path.read_bytes()
    if sha256(data).hexdigest() != HASHES[key][CHANNELS.index(channel)]:
        raise ValueError(f"Source SHA-256 mismatch for {path.name}")
    with Image.open(BytesIO(data), formats=["JPEG"]) as image:
        mode = "RGB" if channel == "nor_gl" else "L"
        if image.mode != mode or image.size != (2048, 2048):
            raise ValueError(f"Expected a 2K {mode} JPEG for {path.name}")
        return np.asarray(image)


def cook(raw, key):
    import numpy as np
    from PIL import Image

    def sums(channel):
        texels = read_layer(raw, key, channel)
        blocks = texels.reshape(SIZE, 2, SIZE, 2, *texels.shape[2:])
        return blocks.sum(axis=(1, 3), dtype=np.int32)

    # Each footprint covers the original 2x2 texels at the same UV. The
    # OpenGL source already has glTF's green axis. Decode before normalizing.
    direction = sums("nor_gl") - 4 * 127.5
    if (direction[:, :, 2] <= 0).any():
        raise ValueError(f"Invalid tangent-space normal in {key}")
    direction /= np.linalg.norm(direction, axis=2, keepdims=True)
    normal = np.rint(127.5 * (direction + 1)).astype(np.uint8)
    orm = np.zeros_like(normal)  # all five surfaces are dielectrics
    orm[:, :, 0] = (sums("ao") + 2) // 4
    orm[:, :, 1] = (sums("rough") + 2) // 4
    for kind, pixels in (("normal", normal), ("orm", orm)):
        stream = BytesIO()
        Image.fromarray(pixels).save(stream, "PNG", compress_level=6)
        yield kind, stream.getvalue()


def describe(source, recipe, images):
    key = source["source_key"]
    entry = {
        "id": recipe["id"],
        "basecolor_sha256": recipe["sha256"],
        "page": source["page"],
        "authors": source["authors"],
        "license": source["license"],
        "license_url": source["license_url"],
        "inputs": {},
    }
    for channel, digest in zip(CHANNELS, HASHES[key], strict=True):
        name = f"{key}_{channel}_2k.jpg"
        url = f"https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{key}/{name}"
        entry["inputs"][channel] = {"url": url, "sha256": digest}
    for kind, data in images.items():
        entry[kind] = {
            "export": (KIT / f"{recipe['id']}.{kind}.png").as_posix(),
            "bytes": len(data),
            "sha256": sha256(data).hexdigest(),
        }
    return entry


def metadata(records):
    return {
        "source": "tools/assets/aurelia/surface_layers.py",
        "pixels": [SIZE, SIZE],
        "color_space": "linear",
        "normal": "RGB tangent XYZ, OpenGL +Y",
        "orm": "RGB occlusion, roughness, metallic (zero)",
        "rgba8_full_mip_bytes_per_image": MIP_BYTES,
        "surfaces": records,
    }


def export_layers(source_root, output_root):
    records, outputs = [], {}
    for source, recipe in sources():
        images = dict(cook(source_root, source["source_key"]))
        entry = describe(source, recipe, images)
        records.append(entry)
        for kind, data in images.items():
            outputs[entry[kind]["export"]] = data
    # Validate all inputs before publishing anything. The output tree can
    # be an empty staging directory, independent of the catalog checkout.
    (output_root / KIT).mkdir(parents=True, exist_ok=True)
    for path, data in outputs.items():
        (output_root / path).write_bytes(data)
    (output_root / METADATA).write_text(
        json.dumps(metadata(records), indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8", newline="\n",
    )
    print(f"{len(outputs)} Aurelia layers, {sum(map(len, outputs.values())):,} PNG bytes")
    return {entry["id"] for entry in records}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True, type=Path)
    parser.add_argument("--output-root", required=True, type=Path)
    args = parser.parse_args()
    export_layers(args.source_root, args.output_root)
