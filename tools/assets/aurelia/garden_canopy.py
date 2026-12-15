"""Produce 1K color and 512 data maps from cataloged CC0 Mint vegetation."""

import argparse
import hashlib
import io
import json
import struct
from pathlib import Path

from PIL import Image

ASSETS = [
    ("undergrowth/env_under_mint_japanese_maple", "env_aur_maple", "Trees"),
    ("undergrowth/env_under_mint_autumn_birch", "env_aur_birch", "Trees"),
    ("mint_green/prop_mint_hydrangea", "env_aur_hydrangea", "Shrubs"),
]


def sha(b):
    return hashlib.sha256(b).hexdigest()


def cook(root, out):
    rows = []
    for src, name, category in ASSETS:
        source = root / "assets/generated" / f"{src}.glb"
        raw = source.read_bytes()
        meta = json.loads(source.with_suffix(".metadata.json").read_bytes())
        if meta["license"] != "CC0-1.0" or sha(raw) != meta["sha256"]:
            raise ValueError("source rights or checksum")
        n = struct.unpack_from("<I", raw, 12)[0]
        doc = json.loads(raw[20 : 20 + n])
        binary = raw[28 + n :]
        (mat,) = doc["materials"]
        color = doc["textures"][
            mat["pbrMetallicRoughness"]["baseColorTexture"]["index"]
        ]["source"]
        images = {v["bufferView"]: i for i, v in enumerate(doc["images"])}
        buf = bytearray()
        dimensions = {}
        for i, view in enumerate(doc["bufferViews"]):
            v = binary[
                view.get("byteOffset", 0) : view.get("byteOffset", 0)
                + view["byteLength"]
            ]
            if i in images:
                side = 1024 if images[i] == color else 512
                with Image.open(io.BytesIO(v)) as im:
                    im = im.convert("RGB").resize(
                        (side, side), Image.Resampling.LANCZOS
                    )
                    data = io.BytesIO()
                    im.save(data, format="JPEG", quality=95, subsampling=0)
                    v = data.getvalue()
                dimensions[str(images[i])] = [side, side]
            buf.extend(b"\0" * (-len(buf) % 4))
            view["byteOffset"] = len(buf)
            view["byteLength"] = len(v)
            buf.extend(v)
        buf.extend(b"\0" * (-len(buf) % 4))
        doc["buffers"][0]["byteLength"] = len(buf)
        header = json.dumps(doc, separators=(",", ":"), ensure_ascii=True).encode()
        header += b" " * (-len(header) % 4)
        result = (
            struct.pack("<4sII", b"glTF", 2, 28 + len(header) + len(buf))
            + struct.pack("<I4s", len(header), b"JSON")
            + header
            + struct.pack("<I4s", len(buf), b"BIN\0")
            + buf
        )
        path = out / "assets/generated/aurelia" / f"{name}.glb"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(result)
        meta.update(
            id=name,
            source="tools/assets/aurelia/garden_canopy.py",
            generated_by="tools/assets/aurelia/garden_canopy.py",
            derived_generator=meta.get("generated_by", meta["source"]),
            export=path.relative_to(out).as_posix(),
            derived_from=src + ".glb",
            derived_source_sha256=sha(raw),
            sha256=sha(result),
            bytes=len(result),
            texture_dimensions=dimensions,
            rgba8_full_mip_upper_mib=8.0,
        )
        if meta["lods"]:
            meta["lods"] = [f"{name}_lod{i}" for i in range(len(meta["lods"]))]
        meta.setdefault(
            "license_url", "https://creativecommons.org/publicdomain/zero/1.0/"
        )
        meta.setdefault("authors", {"Mint Modeler": "Model"})
        path.with_suffix(".metadata.json").write_text(
            json.dumps(meta, indent=2, ensure_ascii=False) + "\n", encoding="utf8"
        )
        rows.append(
            {
                "id": name,
                "kind": "mesh",
                "source": meta["source"],
                "cooked": meta["export"],
                "streamable": True,
                "priority": 42,
                "estimated_bytes": len(result),
                "tags": [
                    "environment",
                    "aurelia",
                    "botany",
                    "mint",
                    "cc0",
                    "1k",
                    "category:Nature/" + category,
                ],
            }
        )
        print(name, len(result), sha(result))
    (out / "stage").mkdir(exist_ok=True)
    (out / "stage/catalog-rows.json").write_text(json.dumps(rows, indent=2) + "\n")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--source-root", type=Path, required=True)
    p.add_argument("--output-root", type=Path, required=True)
    a = p.parse_args()
    cook(a.source_root, a.output_root)
