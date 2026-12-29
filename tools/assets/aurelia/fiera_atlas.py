"""Original woven citrus emblem, hand-drawn market lettering and worn surfaces."""
from io import BytesIO

import numpy as np
from PIL import Image, ImageDraw


def atlas():
    # 4 x 4 islands, the bottom-left three form the town sign.
    palette = [(30, 106, 105), (164, 52, 33), (235, 213, 168), (206, 132, 38),
               (129, 76, 43), (81, 46, 26), (184, 130, 66), (63, 66, 54),
               (191, 44, 22), (245, 163, 35), (77, 114, 40), (231, 205, 157),
               (24, 76, 77), (24, 76, 77), (24, 76, 77), (39, 68, 47)]
    canvas = Image.new("RGB", (1024, 1024))
    draw = ImageDraw.Draw(canvas)
    for i, rgb in enumerate(palette):
        x, y = (i % 4)*256, (i//4)*256
        draw.rectangle((x, y, x+255, y+255), fill=rgb)
    gold, linen, ink = (235, 170, 61), (247, 225, 178), (22, 65, 63)
    for x in (0, 256, 512, 768):
        edge = ink if x >= 512 else linen
        for pad, width in ((9, 3), (16, 1), (23, 2)):
            draw.rectangle((x+pad, pad, x+255-pad, 255-pad), outline=edge, width=width)
        for i in range(32, 235, 12):
            for j in (20, 236):
                draw.line((x+i, j, x+i+5, j), fill=gold, width=2)
        if x < 512:
            for a in range(33, 225, 24):
                draw.polygon([(x+a, 33), (x+a+6, 39), (x+a, 45), (x+a-6, 39)], fill=gold)
            # Citrus seal and two leaves, cut like a block print.
            draw.ellipse((x+54, 60, x+202, 208), outline=linen, width=4)
            draw.ellipse((x+63, 69, x+193, 199), outline=gold, width=2)
            draw.polygon([(x+126, 111), (x+143, 88), (x+167, 90), (x+151, 105)], fill=linen)
            draw.polygon([(x+126, 112), (x+120, 81), (x+96, 91), (x+107, 104)], fill=linen)
            draw.ellipse((x+86, 108, x+171, 183), fill=gold, outline=linen, width=3)
            draw.arc((x+96, 118, x+154, 174), start=176, end=248, fill=linen, width=4)
        else:
            for a in range(39, 240, 32):
                draw.line((x+a, 25, x+a, 230), fill=(164, 72, 39), width=4)
                draw.line((x+a+6, 25, x+a+6, 230), fill=linen, width=2)
    for pad, col, width in ((7, gold, 6), (19, linen, 2), (23, gold, 1)):
        draw.rectangle((pad, 768+pad, 767-pad, 1023-pad), outline=col, width=width)
    glyphs = {
        "M": [[(0, 1), (0, 0), (.5, .61), (1, 0), (1, 1)]],
        "E": [[(1, 0), (0, 0), (0, 1), (1, 1)], [(0, .48), (.82, .48)]],
        "R": [[(0, 1), (0, 0), (.72, 0), (1, .12), (1, .38), (.72, .5), (0, .5)],
              [(.42, .5), (1, 1)]],
        "C": [[(1, .16), (.77, 0), (.24, 0), (0, .2), (0, .8), (.24, 1), (.77, 1), (1, .84)]],
        "A": [[(0, 1), (.46, 0), (.54, 0), (1, 1)], [(.19, .64), (.81, .64)]],
        "T": [[(0, 0), (1, 0)], [(.5, 0), (.5, 1)]],
        "O": [[(.24, 0), (.76, 0), (1, .18), (1, .82), (.76, 1),
               (.24, 1), (0, .82), (0, .18), (.24, 0)]],
    }
    for i, letter in enumerate("MERCATO"):
        for stroke in glyphs[letter]:
            for dy, col in ((5, (120, 65, 25)), (0, linen)):
                draw.line([(58+i*98+65*x, 835+119*y+dy) for x, y in stroke],
                          fill=col, width=13, joint="curve")
    y, x = np.indices((1024, 1024), dtype=float)
    u, v = (x % 256)/256., (y % 256)/256.
    rng = np.random.default_rng(57024)
    noise = rng.normal(0, 1, x.shape)
    age = np.sin(x*.087+y*.04)*np.cos(y*.11)+.54*np.sin(.29*x-.38*y)
    grain = np.sin(y*.56+2.6*np.cos(.048*x+np.sin(.06*y))+.52*age)
    thread = np.cos(1.63*x)*np.sin(1.73*y)
    knot = np.sin(45*np.hypot((u-.24)*.67, v-.65)+age*.6)
    abrasion = np.clip(np.abs(v-.5)*12-4.9, 0, 1)*np.clip(.6+.5*age+noise*.32, 0, 1)
    wood = (y >= 256) & (y < 512) & (x < 768)
    cloth = (y < 256) | (y > 768)
    edge = np.sin(y*.049+np.cos(.081*x))
    relief = np.where(wood, .23*grain+.077*knot-.4*abrasion,
                      np.where(cloth, .115*thread+.061*edge, .035*age))+.04*noise
    color = np.asarray(canvas, dtype=float)
    tint = .954+relief*.58+.05*age+.026*noise+.035*edge
    rgb = color*tint[..., None]+np.where(wood, 43, 16)[..., None]*abrasion[..., None]
    rough = np.where(cloth, 219, np.where(wood, 184, 152))+12*age+6*noise
    metal = (y >= 256) & (y < 512) & (x >= 768)
    rough = np.where(metal, 129+age*21, rough)
    def down(field):
        return field.reshape(256, 4, 256, 4).mean(axis=(1, 3))
    dy, dx = np.gradient(down(relief))
    normals = np.stack((-dx, -dy, np.ones_like(dx)), axis=2)
    normals /= np.linalg.norm(normals, axis=2, keepdims=True)
    orm = np.stack((down(242+9*relief), down(rough), down(metal*178)), axis=2)

    def encode(data, kind):
        stream = BytesIO()
        opts = {"quality": 94, "subsampling": 0} if kind == "JPEG" else {}
        Image.fromarray(np.clip(np.rint(data), 0, 255).astype("uint8")).save(stream, kind, **opts)
        return stream.getvalue()
    return [encode(rgb, "JPEG"), encode(127.5*(normals+1), "PNG"), encode(orm, "PNG")]
