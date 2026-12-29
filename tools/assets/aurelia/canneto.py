"""Cook a walkable northern shore from the baked lake rim and two existing CC0 scans."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from approdo import pack
from canneto_geometry import Bank, mesh
from riva import SOIL, POND, INPUTS
from verify_giardino import KIT, parse_glb
from verify_riva import stream

NAME = "env_aur_canneto_nord"
SCRIPT = "tools/assets/aurelia/canneto.py"
FLOOR = "env_aur_selva_forrest_ground_01"
PINS = {**INPUTS, FLOOR:"1fd042ae00c0e2564e3a0509d2882f14201a1ec1384633dea249e700651da634"}
ANCHOR_ID = "aur-prato_riva-035"


def cook(root, output):
    from canneto_material import atlas

    inputs = {}
    credits = []
    for key,pin in PINS.items():
        path = root/KIT/(key+".glb")
        raw = path.read_bytes()
        if sha256(raw).hexdigest() != pin:
            raise ValueError(f"{key} changed, check the rim and material sources")
        inputs[key] = parse_glb(raw)
        if key != POND:
            meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
            source = meta["attribution"]
            if meta["license"] != "CC0-1.0" or source["license"] != meta["license"]:
                raise ValueError(key)
            credits.append(source)
    doc,views = inputs[POND]
    index = doc["meshes"][0]["primitives"][0]["attributes"]["POSITION"]
    water = stream(doc,views,index,"3f")
    rim,parts,contacts = mesh(water)
    images = atlas([inputs[SOIL],inputs[FLOOR]],Bank(water).grid(),contacts)
    pbr = dict(baseColorTexture={"index":0},metallicRoughnessTexture={"index":1},metallicFactor=0)
    material = dict(name="Canneto | Ghiaia, scisto e carici",pbrMetallicRoughness=pbr,
                    normalTexture={"index":2},occlusionTexture={"index":1},doubleSided=True)
    spec = dict(materials=[material],textures=[{"source":i} for i in range(3)],
                images=[dict(mimeType="image/png" if i else "image/jpeg",bufferView=i) for i in range(3)])
    raw,span = pack(NAME,spec,images,[rim])
    file = KIT/(NAME+".glb")
    (output/KIT).mkdir(parents=True,exist_ok=True)
    (output/file).write_bytes(raw)
    counts = [len(q) for q in rim.levels]
    meta = dict(id=NAME,source=SCRIPT,export=file.as_posix(),category="environment",
                scale_meters=True,runtime_up_axis="Y",gameplay_forward_axis="+Z",
                origin="North bank, planting anchor "+ANCHOR_ID,dimensions_m=span,
                collision="visual_only",sockets=[],triangles=counts[0],
                lods=[NAME+f"_lod{i}" for i in range(3)],index_lod_triangles=counts,
                end_offsets_vertices_and_triangles=parts,
                texture_sizes=[[2048,1024],[512,256],[1024,512]],
                license="CC0-1.0",attribution=credits,external_assets=[s["source"] for s in credits],
                input_sha256=PINS,sha256=sha256(raw).hexdigest())
    (output/file).with_suffix(".metadata.json").write_bytes((json.dumps(meta,indent=2)+"\n").encode())
    row = dict(id=NAME,kind="mesh",source=SCRIPT,cooked=file.as_posix(),streamable=True,
               priority=47,estimated_bytes=len(raw),tags=["environment","aurelia","cc0","pbr",
               "object:Terrain","category:Nature/Ground"])
    (output/"canneto-row.json").write_bytes((json.dumps(row,indent=2)+"\n").encode())
    print(NAME,counts,span,len(raw),meta["sha256"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root",required=True,type=Path)
    parser.add_argument("--output-root",required=True,type=Path)
    args = parser.parse_args()
    cook(args.source_root,args.output_root)
