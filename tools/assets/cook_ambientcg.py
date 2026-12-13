"""Cook the pinned ambientCG kit with the same GLB writer as Frontier Yard.

Use Python, Pillow and NumPy. Supply a cache of verified 1K-JPG archives, or
opt into fetching missing archives with --download (requires curl). The main catalog is
never rewritten here. --records emits the entries for comparison or review.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import subprocess
import zipfile

from PIL import Image

from cook_frontier_kit import GROUND, Mesh, SPEC, write_mesh

ROOT = Path(__file__).resolve().parents[2]
KIT = Path("assets/generated/ambientcg")
SOURCE = "tools/assets/cook_ambientcg.py"
SIZE = (1024, 1024)


def verified_zip(item, cache, download):
    name = item["asset"] + "_1K-JPG.zip"
    path = cache / name
    if not path.exists() and download:
        if item["download"] != "https://ambientcg.com/get?file=" + name:
            raise ValueError(f"{name}: unexpected source URL")
        payload = subprocess.check_output([
            "curl", "--disable", "--fail", "--silent", "--show-error", "--location",
            "--proto", "=https", "--proto-redir", "=https", "--max-redirs", "4",
            "--max-time", "60", "--max-filesize", str(item["bytes"]), item["download"],
        ])
    else:
        payload = path.read_bytes()
    if len(payload) != item["bytes"] or hashlib.sha256(payload).hexdigest() != item["sha256"]:
        raise ValueError(f"{name}: upstream archive changed, review before recooking")
    if not path.exists():
        cache.mkdir(parents=True, exist_ok=True)
        path.write_bytes(payload)
    return zipfile.ZipFile(io.BytesIO(payload))


def encode(image, quality=None):
    stream = io.BytesIO()
    if quality is None:
        image.save(stream, "PNG")
        return stream.getvalue(), "image/png"
    image.save(stream, "JPEG", quality=quality, subsampling=0)
    return stream.getvalue(), "image/jpeg"


def cook_images(item, archive):
    def read(channel, mode="L"):
        name = f"{item['asset']}_1K-JPG_{channel}.jpg"
        with archive.open(name) as stream, Image.open(stream, formats=["JPEG"]) as image:
            if image.size != SIZE:
                raise ValueError(f"{name}: expected 1024 x 1024")
            return image.convert(mode)

    # Linear ORM matches the glTF occlusion and metallic-roughness slots.
    # Preserve exact zero metal and full AO on materials without those maps.
    ao = read("AmbientOcclusion") if item["occlusion"] else Image.new("L", SIZE, 255)
    metal = read("Metalness") if item["metalness"] else Image.new("L", SIZE, 0)
    orm = Image.merge("RGB", (ao, read("Roughness"), metal))
    return [encode(read("Color", "RGB"), 90), encode(read("NormalGL", "RGB"), 94), encode(orm)]


def tile():
    # Metres, Y up. Place the base at the grid origin with one repeat per 2 m.
    mesh = Mesh(bevels=False)
    mesh.box(GROUND, 0, .05, 0, 2, .1, 2)
    uvs = mesh.batches[GROUND][2]
    uvs[:] = [(2 * u, 2 * v) for u, v in uvs]  # YardMesh defaults to 4 m.
    return mesh


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8", newline="\n")


def cook(item, images, output):
    slug = item["slug"]
    mesh_id = "env_acg_" + slug + "_tile_2m"
    tex_id = "tex_acg_" + slug + "_basecolor"
    glb = KIT / (mesh_id + ".glb")
    texture = KIT / "textures" / (tex_id + ".jpg")
    (output / texture).write_bytes(images[0][0])
    write_mesh(output / glb, tile(), SPEC, {GROUND: images}, occlusion_surfaces={GROUND})
    write_json((output / glb).with_suffix(".metadata.json"), dict(
        id=mesh_id, source=SOURCE, export=glb.as_posix(), category="environment",
        scale_meters=True, runtime_up_axis="Y", gameplay_forward_axis="+Z",
        sockets=[], collision="visual_only", lods=[], license="CC0-1.0",
        origin="base_center", dimensions_m=[2, .1, 2], target_dimensions_m=[2, .1, 2],
        external_assets=[item["page"]], sha256=hashlib.sha256((output / glb).read_bytes()).hexdigest(),
        basecolor_sha256=hashlib.sha256(images[0][0]).hexdigest()))
    tags = ["environment", "ambientcg", item["tag"], *slug.split("_")]
    tags = list(dict.fromkeys(tags))
    return [
        dict(id=mesh_id, kind="mesh", source=SOURCE, cooked=glb.as_posix(),
             streamable=True, priority=44, estimated_bytes=(output / glb).stat().st_size,
             tags=tags + ["tile", "pbr"]),
        dict(id=tex_id, kind="texture", source=SOURCE, cooked=texture.as_posix(),
             estimated_bytes=len(images[0][0]), tags=tags + ["surface", "basecolor"]),
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build/ambientcg-cache")
    parser.add_argument("--download", action="store_true")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--records", type=Path)
    args = parser.parse_args()
    sources = json.loads(Path(__file__).with_name("ambientcg_sources.json").read_text(encoding="utf-8"))
    (args.output_root / KIT / "textures").mkdir(parents=True, exist_ok=True)
    records = []
    for item in sources["sources"]:
        with verified_zip(item, args.cache, args.download) as archive:
            images = cook_images(item, archive)
        pair = cook(item, images, args.output_root)
        records.extend(pair)
        print(item["asset"], pair[0]["id"], sum(r["estimated_bytes"] for r in pair))
    if args.records:
        write_json(args.records, records)


if __name__ == "__main__":
    main()
