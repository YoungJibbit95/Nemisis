"""Procedural color, normal and roughness tiles for the Iris game props."""

import math
import struct
import zlib

TEXTURE_SIZE = 64
# Linear base RGB, authored roughness, metallic, tangent-normal strength.
FINISH = {
    "Metal_Black": ((0.042, 0.049, 0.055), 0.46, 0.65, 0.30),
    "Metal_Grey": ((0.108, 0.122, 0.131), 0.43, 0.73, 0.34),
    "Steel": ((0.29, 0.32, 0.35), 0.39, 1.0, 0.24),
    "Rubber_Black": ((0.018, 0.021, 0.023), 0.90, 0.0, 0.35),
    "Polymer_Black": ((0.028, 0.031, 0.035), 0.69, 0.0, 0.39),
    "Slot": ((0.008, 0.009, 0.011), 0.94, 0.0, 0.22),
}


def texcoords(positions):
    # One continuous oblique projection supplies UVs to bevels and long sides.
    tile = 0.037
    return [
        ((0.8 * x + 0.6 * z) / tile, (0.3 * x + 0.866 * y - 0.4 * z) / tile)
        for x, y, z in positions
    ]


def write_png(pixels):
    def chunk(kind, payload):
        return (
            struct.pack(">I", len(payload))
            + kind
            + payload
            + struct.pack(">I", zlib.crc32(kind + payload))
        )

    size = TEXTURE_SIZE
    scanlines = b"".join(b"\0" + bytes(row) for row in pixels)
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(scanlines, level=9))
        + chunk(b"IEND", b"")
    )


def texture_tiles():
    """Three seamlessly tiled RGB images, shared by every opaque finish."""
    size = TEXTURE_SIZE

    def grain(x, y):
        key = ((x % size) + 1) * 0x85EBCA6B ^ ((y % size) + 1) * 0xC2B2AE35
        key = ((key ^ (key >> 15)) * 0x27D4EB2D) & 0xFFFFFFFF
        return ((key >> 16) & 255) / 255.0 - 0.5

    def srgb(value):
        return round(
            255
            * (
                12.92 * value
                if value < 0.0031308
                else 1.055 * value ** (1 / 2.4) - 0.055
            )
        )

    height = [
        [
            0.022 * grain(x, y) + 0.014 * grain(x, y - 1) + 0.008 * grain(x, y + 1)
            for x in range(size)
        ]
        for y in range(size)
    ]
    color_rows, roughness_rows, normal_rows = [], [], []
    for y in range(size):
        color, roughness, normal = [], [], []
        for x in range(size):
            u, v = x / size * math.tau, y / size * math.tau
            grain_value = grain(x, y)
            # Narrow brushed streaks and broad worn mottles stay visible
            # in highlights without bright, repeating chips on every face.
            patina = (
                0.5
                + 0.21 * math.sin(3 * u + 2 * math.sin(v))
                + 0.16 * math.cos(2 * v - u)
            )
            brush = 0.5 + 0.5 * math.sin(19 * u + 0.65 * math.sin(3 * v))
            color_value = srgb(0.88 + 0.10 * patina + 0.04 * grain_value)
            color.extend((color_value, color_value, color_value))
            green = round(
                255 * (0.72 + 0.13 * patina + 0.09 * brush + 0.08 * grain_value)
            )
            roughness.extend((255, green, 255))
            dx = height[y][(x - 1) % size] - height[y][(x + 1) % size]
            dy = height[(y - 1) % size][x] - height[(y + 1) % size][x]
            length = math.hypot(dx, dy, 1.0)
            normal.extend(round(127.5 + 127.5 * n / length) for n in (dx, dy, 1.0))
        color_rows.append(color)
        roughness_rows.append(roughness)
        normal_rows.append(normal)
    return {
        "color": write_png(color_rows),
        "roughness": write_png(roughness_rows),
        "normal": write_png(normal_rows),
    }


def add_finish(writer):
    doc = writer.doc
    doc["samplers"] = [
        {"magFilter": 9729, "minFilter": 9987, "wrapS": 10497, "wrapT": 10497}
    ]
    doc["textures"], doc["images"] = [], []
    maps = {}
    for kind, data in texture_tiles().items():
        writer.binary.extend(b"\0" * (-len(writer.binary) % 4))
        doc["bufferViews"].append(
            {"buffer": 0, "byteOffset": len(writer.binary), "byteLength": len(data)}
        )
        writer.binary.extend(data)
        index = len(doc["images"])
        doc["images"].append(
            {
                "name": f"Iris_Finish_{kind}",
                "mimeType": "image/png",
                "bufferView": len(doc["bufferViews"]) - 1,
            }
        )
        doc["textures"].append({"sampler": 0, "source": index})
        maps[kind] = index

    for material in doc["materials"]:
        name = material["name"]
        if name == "Glass":
            continue
        pbr = material["pbrMetallicRoughness"]
        pbr["metallicRoughnessTexture"] = {"index": maps["roughness"]}
        if name == "Reticle_Red":
            continue
        color, roughness, metallic, scale = FINISH[name]
        pbr.update(
            baseColorFactor=[*color, 1.0],
            roughnessFactor=roughness,
            metallicFactor=metallic,
            baseColorTexture={"index": maps["color"]},
        )
        material["normalTexture"] = {"index": maps["normal"], "scale": scale}
