"""Bake static, inward-facing 2K panoramic backgrounds from verified Poly Haven HDRs.

Run with bpy 5.1, Pillow and NumPy. These meshes supply the visible background
only. They do not replace the Vulkan sky light, sun, reflections or exposure.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import urllib.request

import bpy
import numpy as np
from PIL import Image

from static_prop_lods import encode

ROOT = Path(__file__).resolve().parents[2]
KIT = Path("assets/generated/panoramas")
RADIUS = 64


def jpeg(path):
    image = bpy.data.images.load(str(path.resolve()))
    try:
        if tuple(image.size) != (2048, 1024) or image.channels != 4:
            raise ValueError(f"Unexpected Radiance dimensions or channel count in {path}")
        pixels = np.empty(2048 * 1024 * 4, dtype=np.float32)
        image.pixels.foreach_get(pixels)
        rgb = pixels.reshape(1024, 2048, 4)[::-1, :, :3]
        if not np.isfinite(rgb).all() or np.min(rgb) < 0:
            raise ValueError("Invalid radiance")
        # Expose for the sky, excluding the ground and isolated sun pixels.
        white = np.percentile(rgb[:460] @ np.array([.2126, .7152, .0722]), 90)
        if white <= 0:
            raise ValueError("Empty sky")
        x = rgb * (0.95 / white)
        y = np.clip((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14), 0, 1)
        srgb = np.where(y < .0031308, 12.92*y, 1.055*y**(1/2.4)-.055)
        stream = io.BytesIO()
        Image.fromarray(np.rint(srgb*255).astype('uint8')).save(stream, 'JPEG', quality=94, subsampling=0)
        return stream.getvalue()
    finally:
        bpy.data.images.remove(image)


def dome(data):
    cols, rows = 64, 32
    u, v = np.meshgrid(np.linspace(0, 1, cols+1), np.linspace(0, 1, rows+1))
    az, el = (u-.5)*2*np.pi, (.5-v)*np.pi
    normal = np.stack([np.sin(az)*np.cos(el), np.sin(el), np.cos(az)*np.cos(el)], -1)
    normal[:, -1] = normal[:, 0]
    normal[0], normal[-1] = (0, 1, 0), (0, -1, 0)
    indices = []
    for row in range(rows):
        for col in range(cols):
            a = row*(cols+1) + col
            c = a + cols+1
            if row:
                indices.extend([a, a+1, c])
            if row != rows-1:
                indices.extend([c, a+1, c+1])
    points = normal.reshape(-1, 3)*RADIUS
    a, b, c = points[np.array(indices).reshape(-1, 3)].transpose(1, 0, 2)
    if np.any((np.cross(b-a, c-a)*a).sum(axis=1) >= 0):
        raise ValueError("Panorama must face inward")
    arrays = [points.astype("<f4"), -normal.astype("<f4").reshape(-1,3),
              np.stack([u,v],-1).astype("<f4").reshape(-1,2), np.array(indices,dtype="<u2")]
    views, accessors, payload = [], [], bytearray()
    for i, arr in enumerate(arrays):
        views.append(dict(buffer=0, byteOffset=len(payload), byteLength=arr.nbytes))
        payload.extend(arr.tobytes())
        accessors.append(dict(bufferView=i, count=len(arr), componentType=5123 if i==3 else 5126,
                              type=["VEC3", "VEC3", "VEC2", "SCALAR"][i]))
    accessors[0].update(min=[-RADIUS]*3, max=[RADIUS]*3)
    views.append(dict(buffer=0, byteOffset=len(payload), byteLength=len(data)))
    payload.extend(data)
    mat = dict(pbrMetallicRoughness=dict(baseColorFactor=[0,0,0,1], metallicFactor=0, roughnessFactor=1),
               emissiveTexture=dict(index=0), emissiveFactor=[1,1,1])
    prim = dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2), indices=3, material=0)
    return encode(dict(asset=dict(version="2.0"), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0)],
                       meshes=[dict(primitives=[prim])], materials=[mat], textures=[dict(source=0)],
                       images=[dict(bufferView=4, mimeType="image/jpeg")], buffers=[{}],
                       bufferViews=views, accessors=accessors), bytes(payload))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT/"build/sky-cache")
    parser.add_argument("--download", action="store_true")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    args = parser.parse_args()
    output = args.output_root / KIT
    output.mkdir(exist_ok=True, parents=True)
    for item in json.loads(Path(__file__).with_name("skies.json").read_text(encoding="utf-8")):
        path = args.cache / (item["id"]+"_2k.hdr")
        if not path.exists() and args.download:
            if item["url"] != "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/2k/"+path.name:
                raise ValueError("Invalid HDR URL")
            request = urllib.request.Request(item["url"], headers={"User-Agent":"Nemisis-NovaCore/1.0 (offline environment cook)"})
            with urllib.request.urlopen(request, timeout=60) as response:
                data = response.read(item["size"]+1)
        else:
            data = path.read_bytes()
        if len(data)!=item["size"] or hashlib.sha256(data).hexdigest()!=item["sha256"]:
            raise ValueError(f"Unexpected source bytes in {path}")
        if not path.exists():
            args.cache.mkdir(exist_ok=True, parents=True)
            path.write_bytes(data)
        name = "sky_ph_"+item["slug"]
        image = jpeg(path)
        (output/(name+".jpg")).write_bytes(image)
        (output/(name+".glb")).write_bytes(dome(image))
        print(name, len(image))


if __name__ == "__main__":
    main()
