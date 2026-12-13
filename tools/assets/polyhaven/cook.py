"""Cook the curated Poly Haven environment models with Python bpy 5.1.2.

Example from Nemisis root:
  python tools/assets/polyhaven/cook.py --source-root assets/source/polyhaven --output-root build/polyhaven-near --report build/polyhaven-cook.json

Use a separate source cache and --download to retrieve missing, pinned files.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import tempfile
import urllib.request

import bpy
from PIL import Image

MANIFEST = Path(__file__).with_name("provenance.json")


def source_path(root, ident, info, download):
    for name, item in info["source_files"].items():
        source = root / ident / name
        if not source.resolve().is_relative_to((root / ident).resolve()):
            raise ValueError(f"Outside asset folder: {name}")
        if download and not source.exists():
            if not item["url"].startswith("https://dl.polyhaven.org/file/ph-assets/Models/"):
                raise ValueError(f"Unexpected download host for {name}")
            req = urllib.request.Request(item["url"], headers={"User-Agent":"Nemisis-NovaCore/1.0 (offline environment cook)"})
            with urllib.request.urlopen(req, timeout=60) as response:
                raw = response.read(item["size"] + 1)
        else:
            raw = source.read_bytes()
        if len(raw) != item["size"] or hashlib.sha256(raw).hexdigest() != item["sha256"]:
            raise ValueError(f"Unexpected source bytes: {source}")
        if not source.exists():
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_bytes(raw)
    return root / ident / (ident + "_1k.gltf")


def import_source(path, ident):
    if ident != "quiver_tree_01":
        return bpy.ops.import_scene.gltf(filepath=str(path.resolve()), import_pack_images=True)
    # The leaf uses BLEND but has no alpha data. Verify the actual material
    # before normalizing this one source in an isolated copy for the opaque pin.
    with tempfile.TemporaryDirectory() as tmp:
        target = Path(tmp) / ident
        shutil.copytree(path.parent, target)
        path = target / path.name
        doc = json.loads(path.read_text(encoding="utf-8"))
        leaf = doc["materials"][1]
        pbr = leaf["pbrMetallicRoughness"]
        uri = doc["images"][doc["textures"][pbr["baseColorTexture"]["index"]]["source"]]["uri"]
        with Image.open(target / uri) as image:
            if (image.format != "JPEG" or image.getbands() != ("R", "G", "B")
                    or pbr.get("baseColorFactor", [1, 1, 1, 1])[3] != 1
                    or any("COLOR_0" in p["attributes"] for mesh in doc["meshes"] for p in mesh["primitives"])):
                raise ValueError("Leaf surface is not fully opaque")
        leaf["alphaMode"] = "OPAQUE"
        path.write_text(json.dumps(doc), encoding="utf-8")
        return bpy.ops.import_scene.gltf(filepath=str(path), import_pack_images=True)


def main():
    metadata = {x["id"]: x for x in json.loads(MANIFEST.read_text(encoding="utf-8"))}
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source-root',type=Path,required=True)
    p.add_argument('--output-root',type=Path,required=True)
    p.add_argument('--report',type=Path,required=True)
    p.add_argument('--ids', nargs='+', choices=metadata, default=list(metadata))
    p.add_argument('--download', action='store_true', help='Fetch missing sources and verify hashes')
    args=p.parse_args()
    if bpy.app.version[:2]!=(5,1):
        raise RuntimeError(f'This cook was audited with Blender 5.1, got {bpy.app.version_string}')
    args.output_root.mkdir(parents=True,exist_ok=True)
    records=[]
    for ident in args.ids:
        path = source_path(args.source_root, ident, metadata[ident], args.download)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        result = import_source(path, ident)
        if 'FINISHED' not in result: raise RuntimeError(f'Import failed {ident}')
        objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
        if not objs: raise ValueError(f'No meshes in {ident}')
        for obj in bpy.context.selected_objects: obj.select_set(False)
        for obj in objs: obj.select_set(True)
        bpy.context.view_layer.objects.active=objs[0]
        if len(objs)>1: bpy.ops.object.join()
        obj=bpy.context.view_layer.objects.active
        bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
        obj.data.calc_loop_triangles()
        before=len(obj.data.loop_triangles)
        if before>16000:
            bpy.ops.object.mode_set(mode='EDIT')
            bpy.ops.mesh.select_all(action='SELECT')
            bpy.ops.mesh.remove_doubles(threshold=0.000001)
            bpy.ops.object.mode_set(mode='OBJECT')
            modifier=obj.modifiers.new('Offline triangle budget','DECIMATE')
            modifier.ratio=12500/before
            modifier.use_collapse_triangulate=True
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        obj.data.calc_loop_triangles()
        after=len(obj.data.loop_triangles)
        if not 0<after<=18000 or not obj.data.uv_layers:
            raise ValueError(f'Invalid geometry or missing UVs for {ident}')
        points=[obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
        bounds=[[min(v[i] for v in points) for i in range(3)],
                [max(v[i] for v in points) for i in range(3)]]
        bpy.context.scene.cursor.location=((bounds[0][0]+bounds[1][0])/2,
            (bounds[0][1]+bounds[1][1])/2,bounds[0][2])
        bpy.ops.object.origin_set(type='ORIGIN_CURSOR',center='MEDIAN')
        obj.location=(0,0,0)
        obj.name='env_ph_'+ident
        output=args.output_root/('env_ph_'+ident+'.glb')
        result=bpy.ops.export_scene.gltf(filepath=str(output),export_format='GLB',
            export_apply=True,export_animations=False,export_yup=True,export_image_format='AUTO')
        if 'FINISHED' not in result: raise RuntimeError(f'Export failed {ident}')
        near_sha = hashlib.sha256(output.read_bytes()).hexdigest()
        expected = metadata[ident].get("near_sha256", metadata[ident]["output_sha256"])
        if near_sha != expected:
            raise ValueError(f"Review changed near mesh before using any LOD recipe: {ident}")
        records.append({'id':ident,'before_triangles':before,'after_triangles':after,
            'vertices':len(obj.data.vertices),'source_bounds_blender_m':bounds,
            'uv_layers':len(obj.data.uv_layers),'materials':[m.name for m in obj.data.materials if m],
            'output':output.name,'sha256':hashlib.sha256(output.read_bytes()).hexdigest(),
            'bytes':output.stat().st_size,'blender_version':bpy.app.version_string})
        print('COOKED',ident,before,after,flush=True)
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(records,indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':main()