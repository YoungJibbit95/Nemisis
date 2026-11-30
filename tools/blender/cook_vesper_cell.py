"""Author the detachable field cell and cook its two rigid, independently drawable meshes."""
import argparse
import json
import math
from pathlib import Path
import shutil
import struct
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Euler, Matrix, Quaternion, Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
import make_vesper_field_kit as field
from nysa_vault_surfaces import SIZE, swatch
from static_prop_lods import attach, encode, generate, open_glb

CELL='VesperCell'
FRAME='VesperReceiver'
ACTION='vesper_field_cell_exchange'
CONTROL='Vesper cell | exchange control'
TO_BLENDER=Quaternion((1,0,0),math.pi/2)
CELL_PARTS=('Cell spine','Cobalt phase reservoir','Phase indicator','Recovery shoe','Cell ceramic bezel')
CUPS=('VesperIndexCup','VesperLittleCup')


def author_cup():
    # Local XYZ in each glove proximal joint. The two independent poses were
    # fitted against the submitted digital skin while holding the detached cell.
    for name,angles in zip(CUPS,((14.,0.,0.),(8.5,-1.,-1.))):
        ctrl=bpy.data.objects.new(name,None);bpy.context.scene.collection.objects.link(ctrl)
        ctrl.rotation_mode='QUATERNION'
        delta=Euler(tuple(map(math.radians,angles)),'XYZ').to_quaternion()
        for frame,weight in ((0,0.),(38,0.),(49,.55),(56,1.),(69,1.),(77,.62),(84,0.),(100,0.)):
            ctrl.rotation_quaternion=Quaternion().slerp(delta,weight)
            ctrl.keyframe_insert(data_path='rotation_quaternion',frame=frame,group='Glove contact')
        ctrl.animation_data.action.name=name+' | detached contact'
    # A single continuous end shoe retains its protective lip with a shallower
    # edge where the ring finger meets it during seating.
    previous=bpy.data.objects['Recovery shoe | oblique heel']
    model=field.base.Model.__new__(field.base.Model)
    model.finish=previous.data.materials[0];model.collection=previous.users_collection[0];model.objects=[]
    bpy.data.objects.remove(previous,do_unlink=True)
    shoe=field.moulded_insert(model,'Recovery shoe | oblique heel',(-6.89,-124.02,173.22),
        (30.27,15.12,24.82),(-19.37,20.60,-30.50),((6.5,.5,-3.5,0.),(1.5,4.5,0.,-3.),(-8.5,2.5,4.,2.5)),'amber')
    shoe.parent=bpy.data.objects[CONTROL]
    bpy.context.scene.frame_set(0)

def finish_field_fit():
    # Reuse the packed surface atlas. Both faces of the extracted reservoir
    # carry the same amber finish as its protected end shoe.
    a=swatch('petrol');b=swatch('amber')
    for obj in bpy.context.scene.objects:
        if obj.name.startswith('Cobalt phase reservoir'):
            for loop in obj.data.uv_layers.active.data:
                u,v=loop.uv
                loop.uv=(u+(b[0]-a[0])/SIZE,v-(b[3]-a[3])/SIZE)
        if not obj.name.startswith(('Palm swell','Grip overmould band','Field input strip |')):continue
        inverse=obj.matrix_world.inverted()
        for v in obj.data.vertices:
            p=obj.matrix_world@v.co
            if obj.name.startswith(('Palm swell','Grip overmould band')):
                web=max(0.,min(1.,(p.z+.065)/.045))
                p.x=-.003+(p.x+.003)*(.92-.24*web)
                p.y=p.y*.88+.002
            elif 'overmould' in obj.name:
                p.y=-.087+(p.y+.087)*.50
            else:
                p.y-=.030
            v.co=inverse@p
    # These two authored camera-relative mounts are only consulted for this
    # field variant. A compact cross-body carry exposes the sprint lane.
    scene=bpy.context.scene
    anchors=json.loads(scene['semantic_nodes']);marker_root=anchors.pop()
    for name,pos,yaw,pitch,roll in [
        ('socket_field_sprint',(-.19,-.353,.49),64.,12.,-4.),
        ('socket_field_exchange',(-.27,.01,.59),52.,5.,20.)]:
        q=Quaternion((0,1,0),math.radians(yaw))@Quaternion((1,0,0),math.radians(pitch))@Quaternion((0,0,1),math.radians(roll))
        q=Quaternion((0,1,0),math.pi)@q
        node=dict(name=name,translation=[-pos[0],pos[1],-pos[2]],rotation=[q.x,q.y,q.z,q.w])
        marker_root['children'].append(len(anchors));anchors.append(node)
        o=bpy.data.objects.new(name,None);scene.collection.objects.link(o)
        o.parent=bpy.data.objects[field.base.ASSET];field.place_reference(o,node)
        o.empty_display_size=.02
    anchors.append(marker_root)
    scene['semantic_nodes']=json.dumps(anchors,separators=(',',':'))
    scene['field_fit_revision']=2


def author():
    ctrl=bpy.data.objects.new(CONTROL,None)
    bpy.context.scene.collection.objects.link(ctrl)
    for obj in bpy.context.scene.objects:
        if obj.type=='MESH' and obj.name.startswith(CELL_PARTS):
            frame=obj.matrix_world.copy()
            obj.parent=ctrl
            obj.matrix_world=frame
    # The socket is a recessed opening in the original cast spine, with four
    # actual interior walls. Its seated cell partly covers this opening.
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,-.163,.067))
    cutter=bpy.context.object
    cutter.dimensions=(.072,.116,.085)
    bpy.context.view_layer.update()
    casting=bpy.data.objects['Cast floating spine']
    cut=casting.modifiers.new('Recess for removable cell','BOOLEAN')
    cut.operation='DIFFERENCE';cut.solver='EXACT';cut.object=cutter
    bpy.context.view_layer.objects.active=casting
    bpy.ops.object.modifier_apply(modifier=cut.name)
    bpy.data.objects.remove(cutter,do_unlink=True)
    # The left hand reaches the cell before extraction. Its working pose is
    # lifted and rolled about the contact, then it returns along the keyway.
    pivot=Vector((-.0083,-.1347,.1797))
    keys=[
        (0,(0,0,0),(0,0,0)),(33,(0,0,0),(0,0,0)),
        (41,(.002,-.043,.002),(0,0,0)),
        (49,(.042,-.107,.020),(-3,4,5)),
        (57,(.119,-.102,.043),(-11,9,16)),(65,(.123,-.099,.045),(-12,10,17)),
        (73,(.048,-.094,.021),(-4,3,6)),(80,(.002,-.035,.001),(0,0,0)),
        (86,(0,0,0),(0,0,0)),(100,(0,0,0),(0,0,0))]
    ctrl.rotation_mode='QUATERNION'
    for f,offset,angles in keys:
        q=Euler(tuple(map(math.radians,angles)),'XYZ').to_quaternion()
        ctrl.location=TO_BLENDER@(pivot+Vector(offset)-q@pivot)
        ctrl.rotation_quaternion=TO_BLENDER@q@TO_BLENDER.inverted()
        ctrl.keyframe_insert(data_path='location',frame=f,group='Cell travel')
        ctrl.keyframe_insert(data_path='rotation_quaternion',frame=f,group='Cell roll')
    ctrl.animation_data.action.name=ACTION
    bpy.context.scene.frame_start=0;bpy.context.scene.frame_end=100;bpy.context.scene.frame_set(0)


def join_batch(name, parts):
    bpy.ops.object.select_all(action='DESELECT')
    graph=bpy.context.evaluated_depsgraph_get()
    for obj in parts:
        matrix=obj.matrix_world.copy()
        mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(graph),preserve_all_data_layers=True,depsgraph=graph)
        obj.modifiers.clear();obj.parent=None;obj.data=mesh
        mesh.transform(matrix);obj.matrix_world=Matrix.Identity(4)
        obj.select_set(True)
    bpy.context.view_layer.objects.active=parts[0]
    bpy.ops.object.join()
    batch=bpy.context.object
    batch.name=name;batch.data.name=name
    triangulate=batch.modifiers.new('Cooked triangle stream','TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=triangulate.name)
    for uv in batch.data.uv_layers.active.data:
        uv.uv=tuple(round(v*65536)/65536 for v in uv.uv)
    return batch


def append_samples(doc,data,rows,kind):
    data.extend(bytes(-len(data)%4))
    start=len(data)
    for row in rows:data.extend(struct.pack('<'+'f'*len(row),*row))
    view=len(doc['bufferViews'])
    doc['bufferViews'].append({'buffer':0,'byteOffset':start,'byteLength':len(data)-start})
    accessor={'bufferView':view,'componentType':5126,'count':len(rows),'type':kind}
    if kind=='SCALAR':accessor.update(min=[rows[0][0]],max=[rows[-1][0]])
    doc['accessors'].append(accessor)
    return len(doc['accessors'])-1


def cook(source,root,library,recipe_root):
    destination=root/field.SOURCE;out=root/field.COOK
    destination.parent.mkdir(exist_ok=True,parents=True);out.parent.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.open_mainfile(filepath=str(source))
    if CONTROL not in bpy.data.objects:author()
    scene=bpy.context.scene
    scene.frame_set(0)
    if scene.get('field_fit_revision')!=2:finish_field_fit()
    if CUPS[0] not in bpy.data.objects:author_cup()
    if source!=destination:
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(destination),compress=True)
    ctrl=bpy.data.objects[CONTROL]
    if not ctrl.animation_data or ctrl.animation_data.action.name!=ACTION:raise ValueError('Field cell action missing')
    ts=[];qs=[]; finger_samples={name:[] for name in CUPS}
    for t in range(101):
        scene.frame_set(t)
        pos=TO_BLENDER.inverted()@ctrl.location
        q=TO_BLENDER.inverted()@ctrl.rotation_quaternion@TO_BLENDER
        ts.append(tuple(pos));qs.append((q.x,q.y,q.z,q.w))
        for name in CUPS:
            q=bpy.data.objects[name].rotation_quaternion
            finger_samples[name].append((q.x,q.y,q.z,q.w))
    scene.frame_set(0)
    parts=sorted((o for o in scene.objects if o.type=='MESH'),key=lambda o:o.name)
    movable=[o for o in parts if o.parent==ctrl]
    fixed=[o for o in parts if o.parent!=ctrl]
    if len(movable)<5 or len(fixed)<50:raise ValueError('Invalid field part partition')
    batches=[join_batch(FRAME,fixed),join_batch(CELL,movable)]
    bpy.ops.object.select_all(action='DESELECT')
    for obj in batches:obj.select_set(True)
    with TemporaryDirectory(dir=out.parent) as tmp:
        near=Path(tmp)/'near.glb'
        bpy.ops.export_scene.gltf(filepath=str(near),export_format='GLB',use_selection=True,export_yup=True,
            export_texcoords=True,export_normals=True,export_tangents=True,export_animations=False)
        doc,binary=open_glb(near)
        nodes=doc['nodes'];names={n['name']:i for i,n in enumerate(nodes)}
        if set(names)!={CELL,FRAME}:raise ValueError(f'Unexpected cooked part nodes {names}')
        levels={}
        for name in (FRAME,CELL):
            mesh=nodes[names[name]]['mesh']
            recipe_out=destination.with_name(field.ASSET+'.'+name+'.indices.zlib')
            if library:generate(near,recipe_out,library,levels=((.5,.002),(.34,.003)),mesh_index=mesh)
            else:
                recipe=recipe_root/recipe_out.name
                if recipe.resolve()!=recipe_out.resolve():shutil.copy2(recipe,recipe_out)
            target=Path(tmp)/(name+'.glb')
            levels[name]=attach(near,target,recipe_out,mesh_index=mesh)
            near=target
        doc,binary=open_glb(near);data=bytearray(binary)
        anchors=json.loads(scene['semantic_nodes'])
        for i,n in enumerate(anchors):
            if 'children' in n:n['children']=[j+len(nodes) for j in n['children']]
        doc['nodes'].extend(anchors)
        doc['scenes'][doc.get('scene',0)]['nodes'].append(len(doc['nodes'])-1)
        time=append_samples(doc,data,[(t/100,) for t in range(101)],'SCALAR')
        action={'name':ACTION,'samplers':[],'channels':[]}
        for path,kind,rows in [('translation','VEC3',ts),('rotation','VEC4',qs)]:
            output=append_samples(doc,data,rows,kind)
            action['channels'].append({'sampler':len(action['samplers']),'target':{'node':names[CELL],'path':path}})
            action['samplers'].append({'input':time,'output':output,'interpolation':'LINEAR'})
        cup={'name':'vesper_field_finger_cup','channels':[],'samplers':[]}
        for name,rows in finger_samples.items():
            index=len(doc['nodes']);doc['nodes'].append({'name':name})
            doc['scenes'][doc.get('scene',0)]['nodes'].append(index)
            output=append_samples(doc,data,rows,'VEC4')
            cup['channels'].append({'sampler':len(cup['samplers']),'target':{'node':index,'path':'rotation'}})
            cup['samplers'].append({'input':time,'output':output,'interpolation':'LINEAR'})
        doc['animations']=[action,cup]
        out.write_bytes(encode(doc,data))
    meta={'id':field.ASSET,'category':'weapon','source':field.SOURCE.as_posix(),'export':field.COOK.as_posix(),
          'scale_meters':True,'runtime_up_axis':'Y','gameplay_forward_axis':'+Z','collision':'none',
          'sockets':[n['name'] for n in anchors if n['name'].startswith('socket_')],'lods':[FRAME,CELL],
          'license':'original_project_asset','generated_by':'tools/blender/cook_vesper_cell.py','bytes':out.stat().st_size,
          'editable_parts':len(parts),'rigid_cell_parts':len(movable),'index_lods':levels,
          'animations':[ACTION,'vesper_field_finger_cup']}
    out.with_suffix('.metadata.json').write_text(json.dumps(meta,indent=2)+'\n')
    print('Cooked independent field batches',levels)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-blend',type=Path,required=True)
    parser.add_argument('--output-root',type=Path,required=True)
    parser.add_argument('--generate-with',type=Path)
    opts=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    source=opts.source_blend.resolve()
    cook(source,opts.output_root.resolve(),opts.generate_with,source.parent)
