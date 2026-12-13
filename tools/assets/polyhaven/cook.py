"""Cook the curated Poly Haven environment models with Python bpy 5.1.2.

Example from Nemisis root:
  python tools/assets/polyhaven/cook.py --source-root assets/source/polyhaven --output-root assets/generated/polyhaven --report build/polyhaven-cook.json

The source root contains each original glTF and its referenced files.
"""
import argparse
import hashlib
import json
from pathlib import Path
import bpy

IDS=('boulder_01','concrete_road_barrier','old_military_crate','dead_tree_trunk','potted_plant_04')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source-root',type=Path,required=True)
    p.add_argument('--output-root',type=Path,required=True)
    p.add_argument('--report',type=Path,required=True)
    p.add_argument('--ids',nargs='+',choices=IDS,default=IDS)
    args=p.parse_args()
    if bpy.app.version[:2]!=(5,1):
        raise RuntimeError(f'This cook was audited with Blender 5.1, got {bpy.app.version_string}')
    args.output_root.mkdir(parents=True,exist_ok=True)
    manifest=json.loads((Path(__file__).parent/'provenance.json').read_text(encoding='utf-8'))
    metadata={x['id']:x for x in manifest}
    records=[]
    for ident in args.ids:
        for name, item in metadata[ident]['source_files'].items():
            source=args.source_root/ident/name
            if hashlib.sha256(source.read_bytes()).hexdigest()!=item['sha256']:
                raise ValueError(f'Source hash mismatch: {source}')
        bpy.ops.wm.read_factory_settings(use_empty=True)
        path=args.source_root/ident/(ident+'_1k.gltf')
        result=bpy.ops.import_scene.gltf(filepath=str(path),import_pack_images=True)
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
        records.append({'id':ident,'before_triangles':before,'after_triangles':after,
            'vertices':len(obj.data.vertices),'source_bounds_blender_m':bounds,
            'uv_layers':len(obj.data.uv_layers),'materials':[m.name for m in obj.data.materials if m],
            'output':output.name,'sha256':hashlib.sha256(output.read_bytes()).hexdigest(),
            'bytes':output.stat().st_size,'blender_version':bpy.app.version_string})
        print('COOKED',ident,before,after,flush=True)
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(records,indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':main()