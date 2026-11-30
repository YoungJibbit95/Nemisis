"""Package the PBR bitmaps actually referenced by the runtime models for DCC use."""

from io import BytesIO
from pathlib import Path
from zipfile import ZipFile, ZipInfo
import json
import struct
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / "assets/generated/lore_maps"
PAGES = ROOT / "docs/map_concepts"


def textures(path, names):
    raw = path.read_bytes()
    length, kind = struct.unpack_from("<II", raw, 12)
    assert kind == 0x4E4F534A
    doc = json.loads(raw[20 : 20 + length])
    binary = memoryview(raw)[28 + length :]
    for mat in doc["materials"]:
        if mat["name"] not in names:
            continue
        pbr = mat["pbrMetallicRoughness"]
        for channel, key in [
            ("basecolor", pbr["baseColorTexture"]),
            ("normal", mat["normalTexture"]),
            ("orm", pbr["metallicRoughnessTexture"]),
        ]:
            img = doc["images"][doc["textures"][key["index"]]["source"]]
            view = doc["bufferViews"][img["bufferView"]]
            start = view.get("byteOffset", 0)
            ext = "jpg" if img["mimeType"] == "image/jpeg" else "png"
            yield (
                mat["name"],
                channel,
                ext,
                binary[start : start + view["byteLength"]].tobytes(),
            )


def export(slug):
    labels = {
        "cladding": "Fassade",
        "substrate": "Untergrund",
        "service-floor": "Wartungsdeck",
        "industrial-enamel": "Gerätelack",
        "machined-edge": "Metall",
        "leaf-shadow": "Laub",
        "bark": "Rinde",
        "equipment-data-plate": "Geräteschild",
        "wet-mud": "Nassboden",
        "forest-gravel": "Waldkies",
        "rain-concrete": "Regenbeton",
        "rain-leaf-spray": "Laubzweig",
        "forest-canopy": "Waldkrone",
        "forest-stand": "Waldkulisse",
        "rain-puddle": "Regenpfütze",
    }
    entries = list(textures(MODELS / f"map_{slug}_core.glb", set(labels)))
    present = {item[0] for item in entries}
    rowkeys = [name for name in labels if name in present]
    if len(rowkeys) < 5 or len(entries) != 3 * len(rowkeys):
        raise ValueError(f"Incomplete surface library for {slug}")
    paper = Image.new("RGB", (1120, 125 + 211 * len(rowkeys)), "#172027")
    draw = ImageDraw.Draw(paper)
    font_path = ROOT / "assets/ui/fonts/SpaceGrotesk-Bold.otf"
    title = ImageFont.truetype(str(font_path), 30)
    small = ImageFont.truetype(str(font_path), 18)
    draw.text(
        (30, 20), slug.upper() + "   /   PBR-MATERIALIEN", font=title, fill="#e8e6dd"
    )
    columns = ["Basisfarbe · sRGB", "Tangenten-Normale", "AO / Rauheit / Metall"]
    for i, caption in enumerate(columns):
        draw.text((214 + i * 294, 76), caption, font=small, fill="#c9c3b6")
    for i, name in enumerate(rowkeys):
        draw.text((30, 184 + i * 211), labels[name], font=small, fill="white")
    dest = PAGES / slug
    with ZipFile(dest / "pbr-texturen.zip", "w") as archive:
        for name, channel, ext, data in entries:
            arcname = f"{slug}/{name}/{channel}.{ext}"
            # A fixed timestamp keeps exported packages reproducible.
            archive.writestr(ZipInfo(arcname), data)
            with Image.open(BytesIO(data)) as src:
                tile = src.convert("RGB").resize((278, 190), Image.Resampling.LANCZOS)
                paper.paste(
                    tile,
                    (
                        214 + ["basecolor", "normal", "orm"].index(channel) * 294,
                        109 + rowkeys.index(name) * 211,
                    ),
                )
    paper.save(dest / "pbr-materialien.jpg", quality=92)


if __name__ == "__main__":
    for path in sorted(MODELS.glob("map_*_core.glb")):
        export(path.stem.split("_")[1])
