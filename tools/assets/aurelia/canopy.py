"""Cook striped, open-sided Aurelia market roofs with the architecture packer."""

import argparse
import hashlib
import io
from pathlib import Path

import numpy as np
from cook import KIT, load_cooker, write_json
from PIL import Image

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/canopy.py"
DYES = {"red": (180, 59, 39), "ochre": (207, 135, 44)}


def textiles(dye):
    """One repeating 1K atlas. The bottom quarter carries the timber grain."""
    y, x = np.indices((1024, 1024), dtype=np.float32) + 0.5
    u, v = x / 1024, y / 1024
    tau = 2 * np.pi
    stripe = (u * 4) % 1
    colored = (u * 4).astype(int) % 2 == 0
    base = np.where(colored[..., None], dye, (240, 225, 187))
    seam = np.minimum(stripe, 1 - stripe)
    rolls = np.sin(tau * (u * 12 + 0.2 * np.sin(v * 16)))
    dust = np.cos(tau * (3 * u - 2 * v)) * np.sin(tau * (7 * u + 8 * v))
    weave = np.cos(tau * x / 4) * np.sin(tau * y / 5)
    shade = 0.94 + 0.044 * weave + 0.026 * rolls + 0.035 * dust
    shade -= 0.18 * np.exp(-(seam**2) * 1200)
    # Twill stripe selvedges, then a sewn piping line following each scallop.
    piping = (np.abs(seam - 0.043) < 0.008) | (np.abs(v - 0.708) < 0.006)
    fabric = np.where(piping[..., None], (133, 80, 36), base) * shade[..., None]
    stitch = ((x % 10) < 6) & (np.abs(v - 0.721) < 0.0015)
    fabric[stitch] = (241, 220, 181)
    grain = np.sin(y * 0.88 + 3 * np.sin(2 * tau * u + v * 60) + dust)
    timber = (0.90 + 0.11 * grain + 0.09 * dust)[..., None] * (142, 91, 52)
    albedo = np.where((v > 0.75)[..., None], timber, fabric)

    # Linear tangent-space normal and packed roughness. Downsample height
    # before differentiation to keep the fine threads out of distant highlights.
    height = 0.15 * rolls + 0.08 * weave - 0.50 * np.exp(-(seam**2) * 1100)
    height = np.where(v > 0.75, 0.25 * grain, height + 0.25 * piping)
    roughness = np.where(v > 0.75, 179 + 24 * grain, 217 + 12 * dust + 13 * rolls)

    def quarter(a):
        return a.reshape(256, 4, 256, 4).mean(axis=(1, 3))

    h = quarter(height)
    dx = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * 0.5
    normal = np.stack((-dx, -np.gradient(h, axis=0), np.ones_like(h)), axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    mr = np.zeros_like(normal)
    mr[:, :, 0] = 255
    mr[:, :, 1] = quarter(roughness)

    def encode(pixels, fmt, **options):
        with io.BytesIO() as data:
            image = Image.fromarray(np.uint8(np.clip(pixels + 0.5, 0, 255)))
            image.save(data, format=fmt, **options)
            return data.getvalue()

    return {
        "cloth.jpg": encode(albedo, "JPEG", quality=94, subsampling=0),
        "surface.png": encode(mr, "PNG"),
        "normal.png": encode((normal + 1) * 127.5, "PNG"),
    }


def canopy_geometry():
    """Metres, Y up. Set the crossbeam's underside on the two post tops."""
    vertices, triangles = [], []

    def panel(points, texcoords, flip=False):
        rows, cols = points.shape[:2]
        along, across = np.gradient(points, axis=(0, 1))
        normals = np.cross(along, across)
        normals /= np.linalg.norm(normals, axis=2, keepdims=True)
        a = np.arange(rows * cols).reshape(rows, cols)[:-1, :-1] + len(vertices)
        b, c, d = a + cols, a + 1, a + cols + 1
        faces = np.stack((a, b, c, c, b, d), axis=2).reshape(-1, 3)
        if flip:
            normals *= -1
            faces = faces[:, ::-1]
        vertices.extend(np.concatenate((points, normals, texcoords), axis=2).reshape(-1, 8))
        triangles.extend(faces)

    # Both slopes share the ridge. Fold amplitudes vanish at the ridge and
    # sewn eave so there is no gap between the canopy and the hanging trim.
    x = np.linspace(-2.2, 2.2, 61)
    u = (x + 2.2) / 1.76
    for side in (-1, 1):
        for inside in (False, True):
            # Keep all 61 scallop samples and the continuous seam. Three spans
            # describe the shallow sag, with one ruled strip below the eave.
            t = np.linspace(0, 1, 4)[:, None]
            span = np.broadcast_to(x, (len(t), len(x)))
            ripple = np.sin(8 * np.pi * u + side * t * 1.8)
            sag = (0.017 * ripple - 0.036 * np.cos(x * 0.9) ** 2) * np.sin(np.pi * t)
            y = 0.64 - 0.34 * t + sag - 0.006 * inside
            z = side * (1.4 - 0.006 * inside) * t + np.zeros_like(span)
            roof = np.stack((span, y, z), axis=2)
            uv = np.stack(np.broadcast_arrays(u, 0.02 + 0.61 * t), axis=2)
            panel(roof, uv, (side < 0) != inside)

            t = np.linspace(0, 1, 2)[:, None]
            span = np.broadcast_to(x, (len(t), len(x)))
            drop = 0.161 + 0.085 * np.abs(np.sin(4 * np.pi * u))
            y = 0.30 - t * drop - 0.006 * inside
            swing = t * (0.023 + 0.021 * np.sin(8 * np.pi * u + side * 0.48))
            z = side * (1.4 + swing - 0.006 * inside)
            trim = np.stack((span, y, z), axis=2)
            uv = np.stack(np.broadcast_arrays(u, 0.63 + 0.10 * t), axis=2)
            panel(trim, uv, (side < 0) != inside)

    def beam(start, end, width):
        # A separate UV island for each timber face keeps the grain parallel
        # to the beam, including the two inclined rafters at each end.
        a, b = np.array(start), np.array(end)
        axis = b - a
        length = np.linalg.norm(axis)
        axis /= length
        right = np.cross(axis, [0, 0, 1] if abs(axis[0]) > 0.5 else [1, 0, 0])
        right /= np.linalg.norm(right)
        up = np.cross(axis, right)
        mid = (a + b) * 0.5
        axes = [axis * length * 0.5, right * width * 0.5, up * width * 0.5]
        for i in range(3):
            offset = axes[i]
            along, across = (axes[idx] for idx in range(3) if idx != i)
            uv = np.array([[[0, v], [max(0.06, np.linalg.norm(along)), v]] for v in (0.80, 0.95)])
            for sign in (-1, 1):
                center = mid + offset * sign
                corners = np.array(
                    [[center + p * along + q * across for p in (-1, 1)] for q in (-1, 1)]
                )
                panel(corners, uv, np.dot(np.cross(across, along), offset) * sign < 0)

    beam((-2.04, 0.06, 0.0), (2.04, 0.06, 0.0), 0.12)
    beam((-2.18, 0.58, 0.0), (2.18, 0.58, 0.0), 0.08)
    for z in (-1.366, 1.366):
        beam((-2.18, 0.27, z), (2.18, 0.27, z), 0.056)
    for x in (-1.75, 1.75):
        beam((x, 0.12, 0.0), (x, 0.54, 0.0), 0.105)
        for side in (-1, 1):
            beam((x, 0.54, 0.0), (x, 0.24, side * 1.34), 0.058)
            beam((x, 0.13, 0.0), (x, 0.33, side * 0.80), 0.053)
    return np.array(vertices, dtype="<f4"), np.array(triangles, dtype="<u2")


def pack(
    architecture, name, images, vertices, triangles, *, material_name="Woven canvas on timber", metallic_factor=0,
    double_sided=False, texcoords1=None,
):
    """Pass an in-memory glTF through the same tangent and GLB path as the furniture."""
    binary = bytearray()
    views, accessors = [], []

    def stream(array, kind, component=5126):
        key = len(views)
        views.append({"buffer": 0, "byteOffset": len(binary), "byteLength": array.nbytes})
        binary.extend(array.tobytes())
        accessors.append(
            {"bufferView": key, "componentType": component, "count": len(array), "type": kind}
        )
        return key

    primitive = {
        "attributes": {
            "POSITION": stream(vertices[:, :3], "VEC3"),
            "NORMAL": stream(vertices[:, 3:6], "VEC3"),
            "TEXCOORD_0": stream(vertices[:, 6:], "VEC2"),
        },
        "indices": stream(triangles.ravel(), "SCALAR", 5123),
        "material": 0,
    }
    if texcoords1 is not None:
        if texcoords1.shape != (len(vertices), 2):
            raise ValueError("Secondary UVs must cover every vertex")
        primitive["attributes"]["TEXCOORD_1"] = stream(texcoords1.astype("<f4"), "VEC2")
    doc = {
        "nodes": [{"name": name, "mesh": 0}],
        "meshes": [{"primitives": [primitive]}],
        "accessors": accessors,
        "bufferViews": views,
        "images": [{"uri": filename} for filename in images],
        "textures": [{"source": i} for i in range(len(images))],
        "materials": [
            {
                "name": material_name,
                "pbrMetallicRoughness": {
                    "baseColorTexture": {"index": 0},
                    "metallicRoughnessTexture": {"index": 1},
                    "metallicFactor": metallic_factor,
                },
                "normalTexture": {"index": 2},
            }
        ],
    }
    if double_sided:
        doc["materials"][0]["doubleSided"] = True
    return architecture.pack({"id": name, "nodes": [name]}, doc, binary, images)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    args = parser.parse_args()
    architecture = load_cooker(HERE.parent, "architecture")
    vertices, triangles = canopy_geometry()
    (args.output_root / KIT).mkdir(parents=True, exist_ok=True)
    for variant, dye in DYES.items():
        name = f"env_aur_canopy_{variant}"
        relative = KIT / f"{name}.glb"
        payload, faces, dimensions, sizes = pack(
            architecture, name, textiles(dye), vertices, triangles
        )
        path = args.output_root / relative
        path.write_bytes(payload)
        write_json(
            path.with_suffix(".metadata.json"),
            {
                "id": name,
                "source": SCRIPT,
                "export": relative.as_posix(),
                "category": "environment",
                "scale_meters": True,
                "runtime_up_axis": "Y",
                "gameplay_forward_axis": "+Z",
                "origin": "base_center",
                "dimensions_m": dimensions,
                "collision": "visual_only",
                "sockets": [],
                "lods": [],
                "triangles": faces,
                "texture_sizes": sizes,
                "license": "Original Nemisis artwork",
                "sha256": hashlib.sha256(payload).hexdigest(),
            },
        )
        print(name, dimensions, faces, "triangles", len(payload), "bytes")


if __name__ == "__main__":
    main()
