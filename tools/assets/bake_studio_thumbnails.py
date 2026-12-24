"""Bake the Studio thumbnail sidecar from the catalog's actual GLBs and images.

Run with Python, NumPy and Pillow. Use --check to verify committed output.
"""
import argparse
import io
import json
from pathlib import Path
import struct
import numpy as np
from PIL import Image, ImageDraw, ImageOps

ROOT = Path(__file__).resolve().parents[2]
TILE = 40
TYPES = {5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
SIZE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def transform(node):
    if "matrix" in node:
        return np.array(node["matrix"]).reshape(4, 4).T
    x, y, z, w = node.get("rotation", [0, 0, 0, 1])
    rot = np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
                    [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
                    [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
    result = np.eye(4)
    result[:3, :3] = rot * node.get("scale", [1, 1, 1])
    result[:3, 3] = node.get("translation", [0, 0, 0])
    return result


def mesh_tile(path):
    data = path.read_bytes()
    length, = struct.unpack_from("<I", data, 12)
    model = json.loads(data[20:20+length])
    binary = memoryview(data)[28+length:]

    def accessor(index):
        acc = model["accessors"][index]
        view = model["bufferViews"][acc["bufferView"]]
        dtype = np.dtype(TYPES[acc["componentType"]])
        cols = SIZE[acc["type"]]
        return np.ndarray((acc["count"], cols), dtype, binary,
                          view.get("byteOffset", 0) + acc.get("byteOffset", 0),
                          (view.get("byteStride", cols * dtype.itemsize), dtype.itemsize))

    textures = {}
    points, colors = [], []
    def visit(index, parent):
        node = model["nodes"][index]
        matrix = parent @ transform(node)
        if "mesh" in node:
            for prim in model["meshes"][node["mesh"]]["primitives"]:
                if prim.get("mode", 4) != 4:
                    continue
                attrs = prim["attributes"]
                verts = accessor(attrs["POSITION"]) @ matrix[:3, :3].T + matrix[:3, 3]
                ids = accessor(prim["indices"]).reshape(-1, 3) if "indices" in prim else np.arange(len(verts)).reshape(-1, 3)
                tri = verts[ids]
                normals = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
                light = (.48 + .52 * np.abs(normals @ [.32, .85, .41]) /
                         np.maximum(1e-12, np.linalg.norm(normals, axis=1))).clip(0, 1)
                mat = model["materials"][prim["material"]] if "material" in prim else {}
                pbr = mat.get("pbrMetallicRoughness", {})
                # glTF material factors are linear; display RGB is approximately sRGB.
                color = np.sqrt(np.array(pbr.get("baseColorFactor", [1, 1, 1, 1])[:3]))[None, :] * light[:, None]
                tex = pbr.get("baseColorTexture")
                if tex and (uvkey := "TEXCOORD_"+str(tex.get("texCoord", 0))) in attrs:
                    src = model["textures"][tex["index"]]["source"]
                    image = model["images"][src]
                    if "bufferView" in image:
                        if src not in textures:
                            view = model["bufferViews"][image["bufferView"]]
                            off = view.get("byteOffset", 0)
                            with Image.open(io.BytesIO(binary[off:off+view["byteLength"]])) as image_file:
                                textures[src] = np.asarray(image_file.convert("RGB").resize((64,64), Image.Resampling.BOX))
                        uv = (accessor(attrs[uvkey])[ids].mean(axis=1) % 1 * 64).astype(int).clip(0, 63)
                        color *= textures[src][uv[:, 1], uv[:, 0]] / 255.
                points.append(tri)
                colors.append(np.rint(color.clip(0, 1) * 255).astype("u1"))
        for child in node.get("children", []):
            visit(child, matrix)

    for node in model["scenes"][model.get("scene", 0)]["nodes"]:
        visit(node, np.eye(4))
    tri, rgb = np.concatenate(points), np.concatenate(colors)
    # Orthographic three-quarter view. The camera looks along the depth axis.
    right = np.array([.819152, 0, -.573576])
    up = np.array([-.242404, .906308, -.346189])
    depth = np.cross(right, up)
    uv = np.stack((tri @ right, -tri @ up), axis=-1)
    lo, hi = uv.min(axis=(0, 1)), uv.max(axis=(0, 1))
    render_size = TILE * 3
    scale = (render_size - 10) / max(1e-9, max(hi-lo))
    xy = ((uv - (lo+hi)/2) * scale + render_size/2).round().astype(int)
    # Subpixel triangles can be skipped at thumbnail scale.
    a, b = xy[:,1] - xy[:,0], xy[:,2] - xy[:,0]
    visible = np.flatnonzero(a[:,0]*b[:,1] != a[:,1]*b[:,0])
    order = visible[np.argsort((tri[visible].mean(axis=1) @ depth), kind="stable")]
    image = Image.new("RGB", (render_size, render_size), (32, 38, 44))
    draw = ImageDraw.Draw(image)
    for coords, color in zip(xy[order].reshape(-1,6).tolist(), rgb[order].tolist()):
        draw.polygon(coords, tuple(color))
    return image.resize((TILE,TILE), Image.Resampling.LANCZOS)


def material_tile(path):
    """Show the source material's linear base color, roughness and metallic tint."""
    material = json.loads(path.read_text(encoding="utf-8"))
    color = np.asarray(material["base_color"][:3])
    metal = material.get("metallic", 0)
    rough = material.get("roughness", 1)
    y, x = np.mgrid[0:TILE*3, 0:TILE*3] / (TILE*1.5) - 1
    radius = (x*x + y*y) / .81
    z = np.sqrt(np.maximum(0, 1-radius))
    diffuse = .2 + .75 * np.maximum(0, .76*z - .45*x - .52*y)
    gloss = np.clip(.93*z - .25*x - .27*y, 0, 1) ** (4 + 56*(1-rough))
    rgb = color * diffuse[..., None] + (.15 + metal*color) * gloss[..., None]
    pixels = np.rint(255*np.sqrt(rgb.clip(0, 1))).astype("u1")
    pixels[radius > 1] = (32, 38, 44)
    return Image.fromarray(pixels).resize((TILE, TILE), Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=ROOT/"configs/assets/nemisis_assets.json")
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    output = args.manifest.with_suffix(".thumbnails")
    records = sorted(json.loads(args.manifest.read_text(encoding="utf-8"))["assets"], key=lambda a:a["id"])
    if len(records) > 1024:
        raise SystemExit("Studio supports up to 1024 thumbnails per atlas")
    payload = bytearray(b"NCTH1\n")
    for item in records:
        path = args.root / item.get("cooked", "")
        # A panorama is viewed from its center. Use the same exposure as the
        # embedded emissive texture, not the unlit exterior of its sphere.
        if item["kind"] == "mesh" and "panorama" in item.get("tags", []):
            with Image.open(path.with_suffix(".jpg")) as image:
                tile = ImageOps.fit(image.convert("RGB"), (TILE, TILE), method=Image.Resampling.LANCZOS)
        elif item["kind"] == "texture" and path.suffix.lower() in {".png", ".jpg", ".jpeg"}:
            with Image.open(path) as image:
                tile = ImageOps.fit(image.convert("RGB"), (TILE, TILE), method=Image.Resampling.LANCZOS)
        elif item["kind"] == "material" and item.get("source", "").lower().endswith(".json"):
            tile = material_tile(args.root / item["source"])
        elif item["kind"] in {"mesh", "scene"} and path.suffix.lower() == ".glb":
            tile = mesh_tile(path)
        else:
            raise SystemExit(f"No thumbnail source for {item['id']}")
        payload.extend(item["id"].encode("ascii") + b"\n" + tile.tobytes())
    if args.check:
        if output.read_bytes() != payload:
            raise SystemExit("Studio thumbnails are stale")
    else:
        output.write_bytes(payload)
    print(f"{output.name}: {len(payload):,} bytes")


if __name__ == "__main__":
    main()
