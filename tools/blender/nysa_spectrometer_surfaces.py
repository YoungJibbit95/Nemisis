"""Author the Nysa field spectrometer's enamel, mineral, display and light atlas."""
import math
from pathlib import Path

from nysa_vault_surfaces import PANELS, SIZE, make as base_atlas, swatch


def make(directory):
    import numpy as np
    from PIL import Image, ImageDraw, ImageFont

    base_atlas(directory)
    color = Image.open(directory / "nysa_vault_color.png").convert("RGB")
    light = Image.new("RGB", (SIZE, SIZE))
    ink, ivory = (17, 43, 46), (219, 224, 202)
    teal, mint, ochre = (58, 102, 101), (146, 235, 221), (244, 170, 68)
    for slot, frame in PANELS.items():
        x, y, r, b = frame
        w, h = r-x, b-y
        bg = (12, 35, 39) if slot in ("display", "service", "tray3") else ivory
        tile = Image.new("RGB", (w, h), bg)
        d = ImageDraw.Draw(tile)

        def label(at, words, size, fill=ink):
            d.text(at, words, font=ImageFont.load_default(size=size), fill=fill, anchor="lt")

        if slot == "header":
            for j in range(3):
                d.polygon([(7+j*20,66),(38+j*20,20),(50+j*20,20),(19+j*20,66)],fill=teal)
            label((90, 15), "STRATA", 59)
            label((325, 18), "FIELD OPTICS", 19)
            label((325, 53), "NYSA    /    04", 19)
        elif slot == "display":
            d.rectangle((0,0,w-1,41), fill=(26,71,74))
            label((13,9), "CORE SECTION   /   0047", 22, mint)
            label((407,12), "LIVE", 17, ochre)
            # Cross-section through a cut mineral sample with displaced strata.
            cx, cy = 80, 123
            for j in range(55, 1, -1):
                shade = (74+j, 117+j, 116+j)
                d.ellipse((cx-j,cy-j,cx+j,cy+j), fill=shade)
            for j in range(17):
                points=[]
                for i in range(-51,52,2):
                    z=-48+j*6+i*.31 + 3*math.sin(i*.095+j*.3)
                    if i*i+z*z < 51**2: points.append((cx+i,cy+z))
                if len(points)>1: d.line(points,fill=ink if j%3 else ochre,width=2)
            for j in range(5):
                d.line((161,73+j*20,472,73+j*20), fill=(39,75,77))
            for j in range(9):
                d.line((160+j*38,69,160+j*38,160),fill=(34,63,65))
            def intensity(u):
                return sum(a*math.exp(-((u-c)/s)**2) for c,s,a in
                           ((.19,.036,.29),(.32,.018,.88),(.48,.085,.42),(.71,.025,.59),(.81,.034,.27)))
            d.line([(161+i,157-82*intensity(i/311)-2*math.sin(i*.31)) for i in range(312)],fill=mint,width=3)
            label((166,50),"SPECTRAL RESPONSE",13,ivory)
            label((163,177),"415 nm",14,mint)
            label((370,177),"SCAN   086%",16,ochre)
        elif slot == "badge":
            label((12,15),"04",96)
            label((158,23),"SAMPLE ANALYSIS",29)
            d.line((161,71,465,71), fill=teal,width=4)
            label((161,87),"GEOLOGY  /  FIELD UNIT",19)
        elif slot in ("tray1","tray2"):
            num = "A" if slot=="tray1" else "B"
            label((12,9),num,44)
            d.line((58,8,58,64),fill=teal,width=3)
            label((76,9),"CORE CASSETTES" if num=="A" else "CALIBRATION",24)
            label((77,42),"SEALED STORAGE   /   NYSA RESEARCH",13)
        elif slot == "tray3":
            label((8,12),"FIELD RETURN   /   04",32,ivory)
            for j in range(12):
                d.rectangle((368+j*8,11,371+j*8,56),fill=mint if j%3 else ochre)
        elif slot == "service":
            # Cylindrical mineral atlas. A periodic field across the seam gives
            # the cut rock alternating mica, rust and quartz, all rough at grazing angles.
            yy,xx=np.mgrid[:h,:w]
            a=yy*math.tau/(h-1)
            warp=xx*.103+2.7*np.sin(xx*.017+np.cos(a)*1.5)+1.8*np.cos(a)+.6*np.cos(3*a+xx*.063)
            mica=np.sin(warp)+.5*np.cos(warp*2.3+np.cos(a))
            rust=np.exp(-((np.sin(warp*.38+.6*np.sin(a)))/.24)**2)
            seam=np.exp(-((np.sin(warp*.68+1.4*np.cos(a)))/.085)**2)
            random=np.random.default_rng(47)
            grain=random.normal(0,9,(h,w))
            data=np.array([109,109,95])+mica[:,:,None]*np.array([23,18,14])
            data+=rust[:,:,None]*np.array([49,10,-18])+seam[:,:,None]*np.array([79,76,60])
            data+=grain[:,:,None]
            tile=Image.fromarray(np.uint8(np.clip(data,0,255)))
            rough=np.uint8(np.clip(176+mica*18+grain,120,238))
            orm=np.stack((np.full_like(rough,255),rough,np.zeros_like(rough)),axis=2)
            dy,dx=np.gradient(mica*8+rust*6+seam*12+grain*.4)
            normal=np.uint8(np.clip(np.stack((128-dx*1.3,128-dy*1.3,np.full_like(dx,255)),axis=2),0,255))
            for channel,patch in (("orm",orm),("normal",normal)):
                dest=directory/f"nysa_vault_{channel}.png"
                image=Image.open(dest).convert("RGB")
                image.paste(Image.fromarray(patch),(x,y))
                image.save(dest)
        elif slot == "side":
            label((14,10),"N / 04",65)
            label((19,98),"S T R A T A    F I E L D   O P T I C S",21)
            for j in range(4):
                d.polygon([(330+j*31,75),(368+j*31,22),(381+j*31,22),(343+j*31,75)],fill=ochre)
        ImageDraw.Draw(color).rectangle((x-3,y-3,r+3,b+3),fill=bg)
        color.paste(tile,(x,y))
        if slot == "display":
            light.paste(tile.point(lambda v: int(v*.72)),(x,y))
    l,t,r,b=swatch("ice")
    ImageDraw.Draw(light).rectangle((l-3,t-3,r+3,b+3),fill=(107,177,169))
    color.save(directory/"nysa_vault_color.png")
    light.save(directory/"field_emission.png")


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    make(parser.parse_args().directory)
