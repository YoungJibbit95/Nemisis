"""Cook the market façades and reusable runs of two to four Rione curb modules."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from approdo import pack
from approdo_geometry import Surface
from portici_geometry import build, geranium
from verify_giardino import KIT, parse_glb
from verify_riva import stream

SCRIPT = "tools/assets/aurelia/portici.py"
PREFIX = "env_aur_portici_"
BLOCKS = ("fondaco", "stampa", "ottica")
BAYS = ("perimetro", "insula2", "insula3", "insula4")
BORDERS = ("bordo2", "bordo3", "bordo4")
POTS = ("corallo", "avorio")
CURB = "c42dab96fcb5b2d498661d767e262094d5a67b132601b32732f0b182a58c69d9"


def border(root, count):
    data = (root/KIT/"env_aur_rione_cordolo.glb").read_bytes()
    if sha256(data).hexdigest() != CURB:
        raise ValueError("Check original curb topology and 4 m spacing")
    doc, views = parse_glb(data)
    p, = doc["meshes"][0]["primitives"]
    a = p["attributes"]
    columns = [stream(doc, views, a[semantic], fmt) for semantic, fmt in
               (("POSITION","3f"), ("NORMAL","3f"), ("TEXCOORD_0","2f"), ("TANGENT","4f"))]
    indices = [i for i, in stream(doc, views, p["indices"], "H")]
    surface = Surface()
    for i in range(count):
        base = len(surface.vertices)
        offset = 4*i-2*(count-1)
        for (x,y,z), n, uv, tangent in zip(*columns, strict=True):
            surface.vertices.append(((x+offset,y,z), n, uv, tangent))
        # One cap and four bevelled sides per block. Collapse each side to a
        # single quad, then keep the outside skirts and tops at distance.
        for j in range(0, len(indices), 54):
            faces = [tuple(base+t for t in indices[k:k+3]) for k in range(j, j+54, 3)]
            surface.levels[0].extend(faces)
            for level in (1, 2):
                surface.levels[level].extend(faces[:2])
                for side in range(4):
                    if level==2 and side in (0,2):
                        continue
                    a0 = base+(j//54)*28 + 4+side*6
                    x,y,z = [surface.vertices[t][0] for t in (a0,a0+2,a0+3)]
                    if x[1] > .0001 or y[1] < .02 or z[1] > .0001:
                        raise ValueError("Unexpected curb strip")
                    surface.levels[level].extend([(a0,a0+2,a0+3), (a0+3,a0+2,a0+5)])
    return doc, views, surface


def cook(root, output):
    from portici_material import atlas
    from fiera_atlas import atlas as market_atlas

    (output/KIT).mkdir(parents=True, exist_ok=True)
    full, small = atlas(), atlas(512)
    garden = market_atlas()
    rows = []
    for model in (*BLOCKS,*BAYS,*BORDERS,*POTS):
        key = PREFIX+model
        if model in BORDERS:
            doc, images, mesh = border(root, int(model[-1]))
            sizes = [[256,256],[512,512]]
        else:
            if model in POTS:
                mesh, images = geranium(model), garden
                sizes = [[1024,1024],[256,256],[256,256]]
            else:
                large = model in BLOCKS
                mesh, images = build(model), full if large else small
                sizes = [[1024,1024]] if large else [[512,512]]
            pbr = dict(baseColorTexture={"index":0}, metallicRoughnessTexture={"index":2}, metallicFactor=0)
            mat = dict(name="Portici | Intonaco e persiane", pbrMetallicRoughness=pbr,
                       normalTexture={"index":1}, occlusionTexture={"index":2})
            if model in POTS:
                mat.update(name="Portici | Terracotta e gerani", doubleSided=True)
            doc = dict(materials=[mat], textures=[{"source":i} for i in range(3)],
                       images=[dict(mimeType="image/png" if i else "image/jpeg", bufferView=i)
                               for i in range(3)])
        raw, span = pack(key, doc, images, [mesh])
        counts = list(map(len,mesh.levels))
        if not counts[0]>counts[1]>counts[2]>0:
            raise ValueError(key)
        path = KIT/(key+".glb")
        (output/path).write_bytes(raw)
        meta = dict(id=key, source=SCRIPT, export=path.as_posix(), category="environment",
                    scale_meters=True, runtime_up_axis="Y", gameplay_forward_axis="+Z",
                    origin="street level on wall" if model in BAYS else "base_center",
                    dimensions_m=span, collision="visual_only", sockets=[],
                    lods=[key+"_lod"+str(i) for i in range(3)], triangles=counts[0],
                    index_lod_triangles=counts, texture_sizes=sizes,
                    license="Original Nemisis artwork", sha256=sha256(raw).hexdigest())
        (output/path).with_suffix(".metadata.json").write_bytes((json.dumps(meta,indent=2)+"\n").encode())
        tag = "Paving" if model in BORDERS else "Planters" if model in POTS else "Facades"
        rows.append(dict(id=key,kind="mesh",source=SCRIPT,cooked=path.as_posix(),streamable=True,
                         priority=54, estimated_bytes=len(raw),tags=["environment","aurelia","original",
                         "pbr","object:"+tag,"category:Architecture/"+tag]))
        print(model, counts, len(raw), span)
    (output/"portici-rows.json").write_bytes((json.dumps(rows,indent=2)+"\n").encode())


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root",required=True,type=Path)
    parser.add_argument("--output-root",required=True,type=Path)
    args = parser.parse_args()
    cook(args.source_root,args.output_root)
