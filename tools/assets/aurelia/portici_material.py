"""Lime plaster, painted limewood, stone, antique glass and ceramic in one PBR atlas."""
import io
import numpy as np
from PIL import Image


def atlas(size=1024):
    rng = np.random.default_rng(600914)
    n = 256
    y, x = (np.indices((n, n), dtype=np.float32) + .5) / n
    edge = np.minimum.reduce([x, y, 1-x, 1-y])
    maps = [np.zeros((n*4, n*4, 3), dtype=np.uint8) for _ in range(3)]

    def noise(w, h):
        src = Image.fromarray(rng.normal(size=(h, w)).astype("f"))
        return np.asarray(src.resize((n, n), Image.Resampling.BICUBIC))

    def tile(index, color, height, roughness, occlusion=244):
        r, c = divmod(index, 4)
        section = np.s_[r*n:(r+1)*n, c*n:(c+1)*n]
        gy, gx = np.gradient(height)
        normal = np.stack([-gx, -gy, np.ones_like(gx)], 2)
        normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
        maps[0][section] = np.clip(color, 0, 255)
        maps[1][section] = normal * 127 + 128
        maps[2][section] = np.stack(np.broadcast_arrays(occlusion, np.clip(roughness, 25, 255), 0), 2)

    # Patched intonaco. The bottom of each panel collects dust and rain marks.
    for i, base in enumerate([(200, 145, 103), (189, 167, 127), (168, 97, 72)]):
        grit = noise(n, n)
        salt = noise(32, 32)
        stain = noise(6, 9) + salt*.35 + .5*noise(16, 15)
        weather = np.clip((stain-1.6)*2, 0, 1)
        streak = np.maximum(0, noise(48, 3)+.2)*np.maximum(0, .32-y)
        wash = 7*stain + 6*grit + salt*4 - weather*18 - streak*45
        tile(i, base+wash[..., None], .09*grit+.29*salt-.31*weather, 216+grit*9)

    for i, base in [(3, (223, 201, 168)), (4, (159, 136, 108)), (5, (81, 57, 39))]:
        grain = noise(86, 6) if i == 5 else noise(37, 28)
        pits = noise(n, n)
        mottling = grain*7 + noise(10, 4)*5 + pits*6
        step = np.minimum(1, edge*35)
        tile(i, base+(mottling+23*(step-1))[..., None], .13*grain+.08*pits+step*1.35,
             178+grain*16)
    for i, base in [(6, (46, 89, 84)), (7, (85, 95, 70)), (8, (103, 55, 39))]:
        plank = noise(72, 4)
        slat = (y*24) % 1
        rail = (x < .112) | (x > .888) | (np.abs(y-.5) < .024) | (edge < .065)
        slant = np.where(rail, .6, slat)
        paint = base + (plank*4 + noise(n, n)*3 + (slant-.5)*53)[..., None]
        wear = (np.abs(plank) + np.maximum(0, .05-edge)*18 + noise(84, 36)*.3) > 2.45
        paint[wear] = [147, 120, 84]
        for strip in (.145, .855):
            paint[(np.abs(y-strip)<.012) & (x<.49)] = [41, 38, 35]
        tile(i, paint, slant*1.55+rail*2+.09*plank, 161+18*plank)
    for i, base in [(9, (50, 74, 84)), (10, (68, 79, 81)), (11, (49, 55, 57))]:
        frame = (edge < .095) | (np.abs(x-.5)<.022) | (np.abs((y*3)%1-.5)>.466)
        sheer = (np.abs(x-.5) > .21+.2*np.sin(3.14*y)) & (i != 11)
        sky = (1-y)*26 + 6*noise(12, 4) + 10*np.sin((x+y*.52)*6)
        glass = base + sky[..., None]
        glass[sheer] += 28
        glass[frame] = (([91, 62, 42] if i != 10 else [165, 146, 113])+noise(54, 6)[..., None]*8)[frame]
        tile(i, glass, frame*1.7+.05*noise(9, 6), np.where(frame, 174, 53),
             np.where(frame, 216, 248))
    grout = ((x*4)%1 < .018) | (y < .035) | (y > .965)
    diamond = abs((x*4)%1-.5)+abs(y-.5)
    enamel = np.where((diamond<.36)[..., None], [177, 108, 48], [45, 99, 108])
    enamel[(diamond<.145) | (diamond>.69)] = [228, 209, 157]
    enamel[grout] = [123, 108, 82]
    tile(12, enamel+noise(n, n)[..., None]*8, 1-grout*1.2, 91+grout*84)
    tile(13, [41, 44, 43]+noise(n, n)[..., None]*6, .13*noise(37, 8), 90+x*24)
    joints = ((y*4)%1 < .036) | ((x*2+np.floor(y*4)*.5)%1 < .017)
    cut = noise(24, 21)*8+noise(n, n)*8
    tile(14, [173, 151, 123]+(cut-36*joints)[..., None], .013*cut-1.6*joints, 190+cut)
    tile(15, [78, 80, 68]+noise(25, 5)[..., None]*5, noise(16, 5)*.11, 120+y*42)
    out = []
    for i, pixels in enumerate(maps):
        buf = io.BytesIO()
        Image.fromarray(pixels).resize((size, size), Image.Resampling.LANCZOS).save(
            buf, "PNG" if i else "JPEG", quality=94, subsampling=0)
        out.append(buf.getvalue())
    return out
