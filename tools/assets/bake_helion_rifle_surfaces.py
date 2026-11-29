"""Bake the service finish and OpenGL tangent normals for the first-person rifle."""

import io
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image


def bake():
    root = Path(__file__).resolve().parents[2]
    source = root / "assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"
    output = root / "assets/generated/helion_rifle"
    output.mkdir(parents=True, exist_ok=True)
    data = source.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + size])
    body = memoryview(data)[28 + size :]

    def image(name):
        descriptor = next(entry for entry in doc["images"] if entry["name"] == name)
        view = doc["bufferViews"][descriptor["bufferView"]]
        start = view.get("byteOffset", 0)
        return Image.open(io.BytesIO(body[start : start + view["byteLength"]]))

    # The original asset references a one-channel height scan in the glTF normal slot.
    height = image("M4A1_Height").convert("L").resize((1024, 1024), Image.Resampling.LANCZOS)
    dy, dx = np.gradient(np.asarray(height, dtype=np.float32) / 255.0)
    normal = np.stack((-3.0 * dx, 3.0 * dy, np.ones_like(height, dtype=np.float32)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    Image.fromarray(np.rint((normal + 1.0) * 127.5).astype(np.uint8)).save(output / "rifle_normal.png")

    # Helion's graphite coating retains the authored grain, grooves and edge wear.
    base = np.asarray(image("M4A1_Base_Color").convert("RGB"), dtype=np.float32) / 255.0
    graphite = (0.065 + 0.85 * np.power(base, 0.65)) * [0.93, 0.99, 1.04]
    Image.fromarray(np.rint(255 * np.clip(graphite, 0, 1)).astype(np.uint8)).save(
        output / "rifle_graphite.jpg", quality=93, subsampling=0)


if __name__ == "__main__":
    bake()
