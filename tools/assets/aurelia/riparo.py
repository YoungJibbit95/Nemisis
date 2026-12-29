"""Cook the playable Belvedere planter and paved bypass at the path edge."""

import argparse
from hashlib import sha256
import io
import json
import math
from pathlib import Path
from random import Random
import sys

KEY = "env_aur_riparo_belvedere"
KIT = Path("assets/generated/aurelia")
SCRIPT = "tools/assets/aurelia/riparo.py"
ORIGIN = (-83.,0.,15.)
PAVING_MIN = (-85.5,14.)
PAVING_MAX = (-80.5,17.)
COLLIDER_ID = "riparo-belvedere-core"
CORE = (-83.,.707,14.92)
CORE_HALF = (1.22,.707,.43)
CURB_ID = "rio-bordo-174"
SCAN_PINS = {
    "assets/generated/ambientcg/env_acg_pale_concrete_tile_2m.glb":
        "338e8b3601ad47d0c99c08bce5b24ce1240e433b764681003a47dcd80842bb53",
    "assets/generated/aurelia/env_aur_selva_forrest_ground_01.glb":
        "1fd042ae00c0e2564e3a0509d2882f14201a1ec1384633dea249e700651da634",
}


def compact_json(file, value):
    file.write_bytes((json.dumps(value,indent=2,ensure_ascii=False)+"\n").encode())


def read_scans(root, parse_glb):
    from PIL import Image

    scans, credits = [], []
    for relative, expected in SCAN_PINS.items():
        file = root/relative
        raw = file.read_bytes()
        if sha256(raw).hexdigest() != expected:
            raise ValueError(f"{relative} differs from the pinned CC0 source")
        meta = json.loads(file.with_suffix(".metadata.json").read_bytes())
        if meta["license"] != "CC0-1.0":
            raise ValueError(f"{relative} must retain its CC0 license")
        credits.append(dict(asset=relative,license=meta["license"],
                            attribution=meta.get("attribution"),
                            urls=meta.get("external_assets") or [meta["attribution"]["source"]]))
        glb, buffers = parse_glb(raw)
        material = glb["materials"][0]
        pbr = material["pbrMetallicRoughness"]
        textures = [pbr["baseColorTexture"],pbr["metallicRoughnessTexture"],material["normalTexture"]]
        triplet = []
        for texture in textures:
            image = glb["images"][glb["textures"][texture["index"]]["source"]]
            triplet.append(Image.open(io.BytesIO(buffers[image["bufferView"]])).convert("RGB"))
        scans.append(triplet)
    return scans, credits


def atlas(scans):
    """Keep scan-scale pore relief, with ochre limestone, mineral seams and leaf venation."""
    import numpy as np
    from PIL import Image

    size = 256
    diffuse, arm, nrm = (np.zeros((size*4,size*4,3),dtype=np.uint8) for _ in range(3))
    gen = np.random.default_rng(625970)
    u, v = np.meshgrid((np.arange(size)+.5)/size,(np.arange(size)+.5)/size)

    def grain(w,h):
        image = Image.fromarray(gen.normal(0,1,(h,w)).astype("f"))
        return np.asarray(image.resize((size,size),Image.Resampling.BICUBIC))

    def paste(slot,color,roughness,ao,height,normal=None):
        i,j = divmod(slot,4)
        target = np.s_[i*size:(i+1)*size,j*size:(j+1)*size]
        diffuse[target] = np.clip(color,0,255)
        arm[target] = np.clip(np.stack(np.broadcast_arrays(ao,roughness,0),axis=-1),0,255)
        dy,dx = np.gradient(height)
        surface = np.stack([-dx,-dy,np.ones_like(dx)],axis=-1)
        if normal is not None:
            surface[...,:2] += (normal[...,:2]-127.5)/220
        surface /= np.linalg.norm(surface,axis=-1,keepdims=True)
        nrm[target] = np.clip(127.5*(1+surface),0,255)

    stone = [np.asarray(img.resize((size*2,size*2),Image.Resampling.LANCZOS)).astype("f")
             for img in scans[0]]
    for slot in range(12):
        if slot==8:
            color,packed,normal = [np.asarray(img.resize((size,size),Image.Resampling.LANCZOS)).astype("f")
                                    for img in scans[1]]
            crumbles = grain(83,83)
            paste(slot,color*[.72,.69,.58]+crumbles[...,None]*8,177+7*crumbles,
                  np.maximum(68,.68*packed[...,0]),.26*crumbles,normal)
            continue
        x,y = gen.integers(0,size+1,2)
        sample,packed,normal = [channel[y:y+size,x:x+size] for channel in stone]
        cloud,pits,chips = grain(7,11),grain(97,74),grain(29,38)
        value = sample @ [.2126,.7152,.0722]
        vein = np.exp(-abs(5*np.sin(v*17+u*5+grain(3,8)*.49))**2)
        salted = np.clip(cloud*1.52+chips*.36-1.42,0,.7)
        edge = np.minimum.reduce([u,1-u,v,1-v])
        dirt = np.clip(1-9*edge,0,1)*np.clip(.65+.2*grain(12,16),0,1)
        dark = slot in (7,11)
        hue = ([.82,.76,.62] if slot in (5,10) else [1,.93,.80]) if not dark else [.59,.55,.44]
        base = value*.81+gen.uniform(4,17)+4*cloud+4*pits+chips*3+13*vein+salted*17-19*dirt
        roughness = (188 if dark else 206)+13*pits+12*cloud-24*salted-11*vein
        height = .27*pits+.43*chips+1.07*vein-.74*dirt
        occlusion = 235-38*dirt-8*chips+.10*(packed[...,0]-165)
        if slot==9:
            row=np.floor(v*4)
            course=np.abs(v*4-row-.004)
            seam=(u*4+row*.43+grain(5,5)*.021)%1
            joint=np.clip((.036-np.minimum(course,np.minimum(seam,1-seam)))*30,0,1)
            base -= 44*joint
            height -= 1.8*joint
            occlusion -= 49*joint
        paste(slot,base[...,None]*hue,roughness,occlusion,height,normal)
    for slot,hue in enumerate(((62,81,39),(83,96,44),(112,112,62),(101,124,80)),12):
        fiber,fleck = grain(65,13),grain(33,41)
        vein = np.exp(-((u-.50)*31)**2)
        second = np.exp(-abs(9*np.sin((abs(u-.5)*.8+v)*math.tau*5-.34))**2)
        leaf = np.asarray(hue)+(fiber*7+vein*29+second*5+fleck*2)[...,None]+v[...,None]*[12,14,9]
        paste(slot,leaf,173+12*fiber,240-40*v,.6*vein+.17*fiber)
    output = []
    for pixels,mime,dim in ((diffuse,"JPEG",1024),(arm,"PNG",512),(nrm,"PNG",1024)):
        file = io.BytesIO()
        image = Image.fromarray(pixels)
        if dim != 1024:
            image = image.resize((dim,dim),Image.Resampling.LANCZOS)
        image.save(file,mime,**({"quality":93,"subsampling":0} if mime=="JPEG" else {}))
        output.append(file.getvalue())
    return output


def assemble(Surface,cross,sub,dot):
    surface = Surface()
    rng = Random(606402)

    def face(points,slot,facing,use,mapping=None):
        def between(i,j):
            return sub(points[i],points[j])
        tangent = between(1,0)
        normal = cross(tangent,between(2,0))
        if dot(normal,facing)<0:
            uvs = list(reversed(mapping)) if mapping is not None else None
            return face(list(reversed(points)),slot,facing,use,uvs)
        base = len(surface.vertices)
        if mapping is None:
            width = min(.92,max(.2,math.sqrt(dot(tangent,tangent))*.72))
            e2 = between(-1,0)
            depth = min(.92,max(.21,math.sqrt(dot(e2,e2))*.72))
            u0,v0 = rng.uniform(0,1-width),rng.uniform(0,1-depth)
            mapping = [(u0,v0),(u0+width,v0),(u0+width,v0+depth),(u0,v0+depth)]
        ds,dt = sub(mapping[1],mapping[0])
        es,et = sub(mapping[2],mapping[0])
        determinant = ds*et-es*dt
        edge = between(2,0)
        tangent = tuple((a*et-b*dt)/determinant for a,b in zip(tangent,edge))
        bitangent = tuple((b*ds-a*es)/determinant for a,b in zip(between(1,0),edge))
        hand = 1 if dot(cross(normal,tangent),bitangent)>0 else -1
        row,col = divmod(slot,4)
        for point,(s,t) in zip(points,mapping,strict=True):
            surface.vertex(point,((col+.044+.912*s)/4,(row+.044+.912*t)/4),normal,tangent,hand)
        for lod in use:
            surface.levels[lod].extend((base,base+i,base+i+1) for i in range(1,len(points)-1))

    def ring(x0,x1,z0,z1,corner,y):
        return [(x0+corner,y,z0),(x1-corner,y,z0),(x1,y,z0+corner),(x1,y,z1-corner),
                (x1-corner,y,z1),(x0+corner,y,z1),(x0,y,z1-corner),(x0,y,z0+corner)]

    def band(lo,hi,tile,use):
        for i in range(len(lo)):
            j = (i+1)%len(lo)
            face([lo[i],lo[j],hi[j],hi[i]],tile,(lo[j][2]-lo[i][2],0,lo[i][0]-lo[j][0]),use)

    def cap(points,y,tile,use):
        x0=min(p[0] for p in points); x1=max(p[0] for p in points)
        z0=min(p[2] for p in points); z1=max(p[2] for p in points)
        coords = [(.15+.72*(x-x0)/(x1-x0),.12+.75*(z-z0)/(z1-z0)) for x,_,z in points]
        face([(x,y,z) for x,_,z in points],tile,(0,1,0),use,coords)

    def ashlar(x0,x1,z0,z1,bottom,top,bevel,slot):
        corner = min(.064,(x1-x0)*.20,(z1-z0)*.24)
        low = ring(x0,x1,z0,z1,corner,bottom)
        waist = ring(x0,x1,z0,z1,corner,top-bevel)
        high = ring(x0+bevel,x1-bevel,z0+bevel,z1-bevel,corner*.70,top)
        if top-bevel-bottom>.0001:
            band(low,waist,slot,(0,))
        band(waist,high,slot,(0,))
        cap(high,top,slot,(0,))

    # Bury the base and keep entries at the same grade as the main paving.
    floor = ring(-2.50,2.50,-1.15,2.00,.21,-.055)
    rim = ring(-2.50,2.50,-1.15,2.00,.21,.027)
    shoulder = ring(-2.45,2.45,-1.13,1.96,.21,.039)
    band(floor,rim,7,range(3))
    band(rim,shoulder,4,range(3))
    cap(shoulder,.039,7,range(3))
    rows = [-1.052,-.665,-.221,.275,.804,1.313,1.938]
    for j,(a,b) in enumerate(zip(rows,rows[1:])):
        x = -2.405
        columns = [x]
        while x<1.92:
            stride = rng.uniform(.53,.87) if x>-2.4 else (.37 if j%2 else .65)
            x=min(2.404,x+stride)
            if x>1.92:
                break
            columns.append(x)
        columns.append(2.405)
        for i,(l,r) in enumerate(zip(columns,columns[1:])):
            top = .049+rng.uniform(-.002,.003)+.012*(j==0)
            corner = .12 if j in (0,5) and i in (0,len(columns)-2) else 0
            l+=corner if i==0 else .009
            r-=corner if i==len(columns)-2 else .008
            slot = rng.choice((0,1,2,2,3,4,5))
            ashlar(l,r,a+.007,b-.009,.034,top,.009,slot)
            deck = ring(l,r,a+.007,b-.009,.025,top-.004)
            cap(deck,top-.004,slot,(1,2))

    # The unbroken stone body contains the gameplay core at each detail level.
    footing = ring(-1.315,1.315,-.608,.448,.071,.016)
    sill = ring(-1.315,1.315,-.608,.448,.071,.136)
    plinth = ring(-1.271,1.271,-.569,.409,.06,.190)
    band(footing,sill,10,range(3))
    band(sill,plinth,4,range(3))
    trunk = ring(-1.271,1.271,-.558,.398,.068,1.246)
    band(plinth,trunk,6,(0,1))
    for i in range(len(plinth)):
        j=(i+1)%len(plinth)
        facing=(plinth[j][2]-plinth[i][2],0,plinth[i][0]-plinth[j][0])
        face([plinth[i],plinth[j],trunk[j],trunk[i]],9 if i in (0,4) else 6,
             facing,(2,),[(0,1),(1,1),(1,0),(0,0)])
    for course,(y0,y1) in enumerate(((.160,.477),(.481,.784),(.788,1.061),(1.065,1.249))):
        seams = [-1.272,-.706+.17*(course%2),-.09-.15*(course%2),.61-.065*(course%2),1.272]
        for n,(first,last) in enumerate(zip(seams,seams[1:])):
            slot = (3,4,5,6,10)[(n+course*2)%5]
            for z in (-.574,.414):
                sign=1 if z>0 else -1
                middle=[(first+.008,y0,z),(last-.008,y0,z),
                        (last-.014,y1,z+sign*.012),(first+.012,y1,z+sign*.012)]
                face(middle,slot,(0,0,sign),(0,1))
                face([(first+.004,y0-.012,z-sign*.014),(last-.004,y0-.014,z-sign*.014),
                      middle[1],middle[0]],7,(0,-1,sign),(0,))
        for sign in (-1,1):
            high=1.285*sign; low=1.273*sign
            face([(low,y0,-.478),(low,y0,.323),(high,y1,.320),(high,y1,-.474)],
                 4+(course+int(sign>0))%3,(sign,0,0),(0,1))
    under = ring(-1.312,1.312,-.621,.461,.068,1.232)
    coping = ring(-1.327,1.327,-.633,.473,.085,1.430)
    crown = ring(-1.300,1.300,-.606,.446,.060,1.462)
    inside = ring(-1.08,1.08,-.385,.225,.040,1.456)
    soil = ring(-1.08,1.08,-.385,.225,.040,1.425)
    band(trunk,under,10,range(3))
    band(under,coping,4,range(3))
    band(coping,crown,3,range(3))
    for i in range(len(crown)):
        j=(i+1)%len(crown)
        face([crown[i],crown[j],inside[j],inside[i]],3,(0,1,0),range(3))
        face([inside[i],inside[j],soil[j],soil[i]],7,
             (inside[i][2]-inside[j][2],0,inside[j][0]-inside[i][0]),range(3))
    cap(soil,1.425,8,range(3))
    for tile in range(1,5):
        x=-1.24+tile*.50+.047*rng.uniform(-1,1)
        for near,far in ((-.598,-.385),(.225,.440)):
            face([(x-.004,1.463,near),(x+.006,1.463,near),(x+.005,1.463,far),
                  (x-.004,1.463,far)],11,(0,1,0),(0,1))

    # The restrained sage silhouette leaves a standing view and both end openings.
    for tuft in range(16):
        x0 = -.98+(tuft+.5)*1.96/16+rng.uniform(-.026,.028)
        z0 = rng.uniform(-.26,.14)
        for k in range(13):
            turn = k*2.399963+rng.uniform(-.26,.26)
            cs,sn=math.cos(turn),math.sin(turn)
            span,up,half = rng.uniform(.075,.17),rng.uniform(.075,.203),rng.uniform(.015,.031)
            a=(x0,1.417,z0)
            axis=(x0+cs*span*.42,1.437+up*.64,z0+sn*span*.42)
            b=(axis[0]-sn*half,axis[1]-.010,axis[2]+cs*half)
            c=(axis[0]+sn*half,axis[1]-.010,axis[2]-cs*half)
            d=(x0+cs*span,1.425+up,z0+sn*span)
            slot=12+(k*3+tuft)%4
            lods=(0,1,2) if k in (0,7) else (0,1) if k%3==0 else (0,)
            face([a,b,d],slot,(0,1,0),lods,[(.5,1),(.1,.55),(.5,0)])
            face([a,d,c],slot,(0,1,0),lods,[(.5,1),(.5,0),(.9,.55)])
    return surface


def make_delta(root, product):
    world = json.loads((root/"configs/maps/aurelia-study.world.json").read_bytes())["objects"]
    curb, = [o for o in world if o["id"]==CURB_ID]
    if curb["assetId"] == "env_aur_rione_cordolo" and abs(curb["position"][0]+88.4)<.001:
        return dict(rows=[product],add=[],replace={},remove=[])
    if curb["assetId"]!="env_aur_portici_bordo2" or abs(curb["position"][2]-14)>.001:
        raise ValueError("Expected the two-module Belvedere curb from R60 B")
    if any(o["id"].startswith("riparo-") for o in world):
        raise ValueError("Use the R60 B sources for an unapplied patch")
    # Retain the western piece at its exact old transform. The eastern half becomes the entrance.
    west = curb["position"][0]-2*curb["scale"][0]
    replacement = dict(curb,position=[west,*curb["position"][1:]],
                       name="Parco | Cordolo e caditoia",assetId="env_aur_rione_cordolo")
    visual = dict(id="riparo-belvedere",name="Riparo | Sosta del Belvedere",kind="mesh",
                  assetId=KEY,position=list(ORIGIN),rotationDegrees=[0,0,0],scale=[1,1,1])
    cover = dict(id=COLLIDER_ID,name="Riparo | Vasca in pietra",kind="box",
                 position=list(CORE),halfExtents=list(CORE_HALF),blocksMovement=True,
                 textureAssetId="tex_acg_limestone_check_basecolor",textureTiling=2)
    return dict(rows=[product],add=[visual,cover],replace={CURB_ID:replacement},remove=[])


def cook(root, output):
    sys.path.insert(0,str(root/"tools/assets/aurelia"))
    from approdo import pack
    from approdo_geometry import Surface,cross,sub,dot
    from verify_giardino import parse_glb

    scans,credits = read_scans(root,parse_glb)
    images = atlas(scans)
    pbr = dict(baseColorTexture={"index":0},metallicRoughnessTexture={"index":1},metallicFactor=0)
    material = dict(name="Riparo | Calcare, terra e salvia",doubleSided=True,
                    pbrMetallicRoughness=pbr,normalTexture={"index":2},occlusionTexture={"index":1})
    spec = dict(materials=[material],textures=[{"source":i} for i in range(3)],
                images=[dict(mimeType="image/jpeg" if i==0 else "image/png",bufferView=i)
                        for i in range(3)])
    surface = assemble(Surface,cross,sub,dot)
    glb,dimensions = pack(KEY,spec,images,[surface])
    asset = KIT/(KEY+".glb")
    counts = [len(t) for t in surface.levels]
    if not (counts[0]<9000 and counts[1]<4000 and counts[2]<1200 and counts[0]>counts[1]>counts[2]):
        raise ValueError(f"Unexpected geometry cost {counts}")
    meta = dict(id=KEY,source=SCRIPT,export=asset.as_posix(),category="environment",
                scale_meters=True,runtime_up_axis="Y",gameplay_forward_axis="+Z",
                origin="centre of the terrace at existing grade",dimensions_m=dimensions,
                collision="visual_only",sockets=[],triangles=counts[0],
                lods=[KEY+f"_lod{i}" for i in range(3)],index_lod_triangles=counts,
                texture_sizes=[[1024,1024],[512,512],[1024,1024]],license="CC0-1.0",
                attribution=credits,external_assets=[url for c in credits for url in c["urls"]],
                input_sha256=SCAN_PINS,sha256=sha256(glb).hexdigest())
    row = dict(id=KEY,kind="mesh",source=SCRIPT,cooked=asset.as_posix(),streamable=True,
               priority=47,estimated_bytes=len(glb),tags=["environment","aurelia","cc0","pbr",
               "object:Furniture","category:Architecture/Furniture"])
    delta=make_delta(root,row)
    (output/KIT).mkdir(parents=True,exist_ok=True)
    (output/asset).write_bytes(glb)
    compact_json((output/asset).with_suffix(".metadata.json"),meta)
    compact_json(output/"delta.json",delta)
    print(KEY,counts,dimensions,len(glb),meta["sha256"])


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source-root",required=True,type=Path)
    cli.add_argument("--output-root",required=True,type=Path)
    args=cli.parse_args()
    cook(args.source_root.resolve(),args.output_root.resolve())
