"""Overlay laboratory architectural markings on the shared Nysa alloy and enamel palette."""
from pathlib import Path
import sys

ROOT = next(path for path in Path(__file__).resolve().parents
            if (path / "tools/blender/make_nysa_sample_vault.py").is_file())
sys.path.insert(0, str(ROOT / "tools/blender"))
from nysa_vault_surfaces import PANELS, make as make_base


def make(directory):
    from PIL import Image, ImageDraw, ImageFont

    make_base(directory)
    path = directory / "nysa_vault_color.png"
    atlas = Image.open(path).convert("RGB")
    ink, paint = (22, 48, 49), (221, 224, 208)
    gold, aqua = (241, 176, 71), (149, 221, 203)
    for slot, (x0, y0, x1, y1) in PANELS.items():
        w, h = x1 - x0, y1 - y0
        surface = paint if slot in ("badge", "side") else ink
        tile = Image.new("RGB", (w, h), surface)
        pen = ImageDraw.Draw(tile)

        def lettering(x, y, line, size, fill, stroke=0):
            pen.text((x, y), line, font=ImageFont.load_default(size=size), fill=fill,
                     anchor="lt", stroke_width=stroke)

        if slot == "header":
            lettering(8, 10, "SAMPLE LAB", 72, paint, 1)
        elif slot == "badge":
            for j in range(3):
                dx = j * 36
                pen.polygon([(9+dx,81),(55+dx,21),(78+dx,21),(32+dx,81)],fill=ink)
            lettering(145, 26, "NYSA", 56, ink, 1)
            lettering(16, 110, "FIELD SYSTEMS  /  BIOMATERIALS", 21, ink)
        elif slot == "display":
            pen.line((15, 16, 477, 16), fill=aqua, width=5)
            lettering(17, 32, "ACCESS", 57, paint)
            lettering(20, 111, "CLEAN AIR ACTIVE", 30, aqua)
            for j in range(12):
                pen.rectangle((20+j*38,173,47+j*38,190),fill=aqua if j<10 else (63,90,84))
        elif slot == "service":
            lettering(14, 9, "INTAKE  /  02", 42, gold)
            lettering(17, 67, "FILTER SERVICE", 20, paint)
        elif slot == "tray1":
            lettering(8, 7, "DECONTAMINATION", 43, paint)
        elif slot == "tray2":
            lettering(10, 10, "AIR CURTAIN   /   NW", 40, aqua)
        elif slot == "tray3":
            lettering(10, 11, "PRESSURE BALANCED", 34, paint)
        elif slot == "side":
            lettering(10, 10, "S  /  02", 82, ink, 1)
            lettering(16, 111, "COLONY RESEARCH", 21, ink)
        ImageDraw.Draw(atlas).rectangle((x0-3,y0-3,x1+3,y1+3),fill=surface)
        atlas.paste(tile, (x0,y0))
    atlas.save(path)


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    make(parser.parse_args().directory)
