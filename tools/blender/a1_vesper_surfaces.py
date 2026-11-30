"""Paint the Vesper prop's original field-service markings on the common Nysa trim."""
from pathlib import Path
import sys

ROOT = next(p for p in Path(__file__).resolve().parents if (p / "tools/blender/nysa_vault_surfaces.py").is_file())
sys.path.insert(0, str(ROOT / "tools/blender"))
from nysa_vault_surfaces import PANELS, make as base


def make(directory):
    from PIL import Image, ImageDraw, ImageFont
    base(directory)
    path = directory / "nysa_vault_color.png"
    image = Image.open(path).convert("RGB")
    colors = {"white": (207, 216, 203), "graphite": (42, 56, 61),
              "amber": (246, 173, 65), "aqua": (131, 223, 201)}
    for slot, title, sub, backing, ink in (
        ("header", "VESPER", "FIELD SYSTEMS     /     SERIES 06", "white", "graphite"),
        ("side", "06", "INDUCTION FIELD", "graphite", "white"),
        ("display", "84", "FLUX    |    STABLE", "graphite", "aqua"),
        ("service", "FIELD CELL", "C-06    /    CHARGE", "graphite", "amber"),
    ):
        x0,y0,x1,y1 = PANELS[slot]
        tile=Image.new("RGB",(x1-x0,y1-y0),colors[backing])
        pen=ImageDraw.Draw(tile)
        h=tile.height
        pen.text((8,2),title,font=ImageFont.load_default(size=int(h*.57)),
                 anchor="lt",fill=colors[ink],stroke_width=1)
        pen.text((10,int(h*.72)),sub,font=ImageFont.load_default(size=int(h*.17)),
                 fill=colors[ink],anchor="lt")
        for i in range(3):
            x=tile.width-88+i*22
            pen.polygon([(x,12),(x+12,12),(x-1,35),(x-13,35)],fill=colors["amber"])
        ImageDraw.Draw(image).rectangle((x0-3,y0-3,x1+3,y1+3),fill=colors[backing])
        image.paste(tile,(x0,y0))
    image.save(path)


if __name__ == "__main__":
    make(Path(sys.argv[1]))
