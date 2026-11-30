"""Build the playable Vesper's open optical reference on the editable A1 casting."""
import argparse
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Euler, Matrix, Quaternion, Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make_a1_vesper as base

ASSET = 'wpn_a1_vesper_field_01'
SOURCE = Path('assets/source/blender/weapons') / (ASSET + '.blend')
COOK = Path('assets/generated/studio') / (ASSET + '.glb')
RECIPE = Path('assets/source/blender/weapons') / (ASSET + '.indices.zlib')


def grip_frame(name, center, euler):
    # Convert a contact measured in the cooked mesh to the old reference
    # root's local axes. The grip root alone carries a 180-degree Y rotation.
    turn=Quaternion((0,1,0),math.pi)
    q=turn @ Euler([math.radians(a) for a in euler], 'XYZ').to_quaternion()
    return {'name':name,'translation':[-center[0],center[1],-center[2]],'rotation':[q.x,q.y,q.z,q.w]}


def place_reference(obj,node):
    x,y,z=node.get('translation',[0,0,0])
    obj.location=(x,-z,y)
    if 'rotation' in node:
        x,y,z,w=node['rotation']
        coordinates=Quaternion((1,0,0),math.pi/2)
        obj.rotation_mode='QUATERNION'
        obj.rotation_quaternion=coordinates@Quaternion((w,x,y,z))@coordinates.inverted()


def moulded_insert(model, name, center, half, rotation, profiles, finish):
    # Three cross-sections define a tapered moulding with a continuous palm
    # swell. Arc rings round both ends without adding separate overlapping ribs.
    vertices=[]; faces=[]; radius=4.
    orient=Euler([math.radians(v) for v in rotation],'XYZ').to_matrix()
    depth=half[2]
    stations=[-depth,-depth+radius*.15,-depth+radius*.5,-depth+radius,
              0.,depth-radius,depth-radius*.5,depth-radius*.15,depth]
    for station in stations:
        t=station/depth
        a,b=(profiles[0],profiles[1]) if t<=0 else (profiles[1],profiles[2])
        f=t+1 if t<=0 else t
        cx,cy,dx,dy=(first+(last-first)*f for first,last in zip(a,b))
        end=max(0.,abs(station)-depth+radius)
        corner=max(.15,math.sqrt(max(0.,radius*radius-end*end)))
        for quadrant,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
            for segment in range(5):
                angle=(quadrant+segment/4)*math.pi/2
                x=cx+sx*(half[0]+dx-radius)+corner*math.cos(angle)
                y=cy+sy*(half[1]+dy-radius)+corner*math.sin(angle)
                point=(Vector(center)+orient@Vector((x,y,station)))*.001
                vertices.append((point.x,-point.z,point.y))
    n=20
    for ring in range(len(stations)-1):
        for i in range(n):
            j=(i+1)%n; p=ring*n
            faces.append((p+i,p+j,p+n+j,p+n+i))
    faces += [tuple(reversed(range(n))),tuple(range(len(vertices)-n,len(vertices)))]
    return model.mesh(name,vertices,faces,finish)


def field_optics():
    # Use the field kit's existing packed surface atlas and manufacturing material.
    m = base.Model.__new__(base.Model)
    m.finish = bpy.data.objects['Cast floating spine'].data.materials[0]
    m.objects = []
    m.part('06 | Field optical reference')

    def cross_section(name, contour, fore, aft, finish, bevel):
        # The source faces -Y in Blender. The contour describes width and height.
        return m.extrusion(name, contour, -fore, -aft, finish, bevel)

    cross_section('Carried optical bridge | rear saddle',
        [(-.042,.383),(-.035,.377),(.034,.377),(.042,.383),(.042,.398),(-.042,.398)],
        .109,.070,'charcoal',.002)
    for sign in (-1,1):
        outer=[(sign*x,h) for x,h in [(.030,.393),(.042,.393),(.041,.420),(.036,.430),(.028,.425)]]
        cross_section('Rear optical ear',outer,.101,.074,'alloy',.0015)
        marker=[(sign*x,h) for x,h in [(.030,.413),(.038,.413),(.037,.420),(.030,.420)]]
        cross_section('Rear reference stripe',marker,.074,.073,'ice',.0003)
    cross_section('Forward optical datum | foot',[(-.018,.360),(.018,.360),(.013,.381),(-.013,.381)],
        .449,.418,'charcoal',.0015)
    cross_section('Forward optical datum | fin',[(-.011,.377),(.011,.377),(.006,.413),(-.006,.413)],
        .442,.425,'alloy',.001)
    cross_section('Forward optical datum | lightguide',[(-.005,.409),(.005,.409),(.004,.417),(-.004,.417)],
        .428,.424,'amber',.0004)
    m.part('07 | Support saddle')
    # The original field casting is a gallery prop. Reduce its overall scale
    # around the firing contact and fit its hand-held inserts independently.
    # Blender axes here are transverse, aft, and up; geometry faces -Y.
    for obj in bpy.context.scene.objects:
        if obj.type != 'MESH':
            continue
        scale = Vector((.80,.80,.80))
        pivot = Vector((0,0,0))
        after = Vector((0,0,0))
        if obj.name.startswith(('Palm swell','Grip overmould band')):
            scale = Vector((.46,.47,.77))
            after = Vector((-.003,-.008,0))
        elif obj.name.startswith(('Cell spine','Cobalt phase reservoir','Phase indicator','Recovery shoe')):
            scale = Vector((.50,.70,.80))
            pivot = Vector((0,-.21,0))
            after = pivot * .80
        transform = Matrix.Translation(after) @ Matrix.Diagonal((*scale,1.)) @ Matrix.Translation(-pivot)
        obj.data.transform(obj.matrix_world.inverted() @ transform @ obj.matrix_world)
        if obj.name == 'Cell spine':
            # Taper the concealed end of the spine into the replacement shoe.
            for vert in obj.data.vertices:
                p=obj.matrix_world@vert.co
                if p.z < -.10:
                    p.z=-.10+(p.z+.10)*.38
                    vert.co=obj.matrix_world.inverted()@p
    bpy.data.objects.remove(bpy.data.objects['Recovery shoe'],do_unlink=True)
    moulded_insert(m,'Receiver support saddle | tapered elastomer',(35.13,50.56,232.92),
                   (30.21,10.48,38.08),(-32.91,5.37,20.46),
                   ((7.5,-8.5,3.,4.5),(3.,-2.,2.,-2.),(-6.5,3.,4.,-4.)),'rubber')
    moulded_insert(m,'Recovery shoe | oblique heel',(-6.89,-124.02,173.22),
                   (30.27,15.12,24.82),(-19.37,20.60,-30.50),
                   ((3.5,-1.,-3.,0.),(0.,3.5,0.,-3.5),(-6.,0.,5.,.5)),'amber')
    # The extended right index rests on this visible side touch strip. It is
    # connected to the casting and has its own soft contact surface.
    m.part('08 | Input strip')
    cross_section('Field input strip | overmould',
                  [(-.013,-.051),(-.017,-.047),(-.014,-.034),(-.005,-.027),
                   (.010,-.022),(.014,-.031),(.007,-.041),(-.006,-.049)],.087,.022,'rubber',.002)
    cross_section('Field input strip | mount',
                  [(-.01,-.036),(.009,-.043),(.016,.079),(-.001,.082)],.040,.023,'charcoal',.002)
    # Parent a local +Z sight frame to the rotated legacy marker root. Its world
    # ray passes between the rear ears and just above the forward illuminated tip.
    anchors=json.loads(bpy.context.scene['semantic_nodes']); oldroot=anchors.pop()
    for node in anchors:
        if 'translation' in node:
            node['translation']=[.80*f for f in node['translation']]
        if node['name']=='socket_grip_r':
            node.update(grip_frame(node['name'],(-.017,-.0624,0),(-32,16,-5)))
        elif node['name']=='socket_grip_l':
            node.update(grip_frame(node['name'],(.0317,.0353,.2347),(-26.5,-14.5,16)))
        place_reference(bpy.data.objects[node['name']],node)
    markers=[{'name':'socket_ads_sight','translation':[0,.336,-.0672],'rotation':[0,1,0,0]},
             grip_frame('socket_reload_l',(-.0083,-.1347,.1797),(-2.5,-8.5,-25))]
    for marker in markers:
        oldroot['children'].append(len(anchors))
        anchors.append(marker)
        point=bpy.data.objects.new(marker['name'],None)
        m.collection.objects.link(point)
        point.parent=bpy.data.objects[base.ASSET]
        place_reference(point,marker)
        point.empty_display_size=.014
    anchors.append(oldroot)
    bpy.context.scene['semantic_nodes']=json.dumps(anchors,separators=(',',':'))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-root',type=Path,required=True)
    parser.add_argument('--generate-with',type=Path)
    parser.add_argument('--recipe',type=Path)
    parser.add_argument('--source-blend',type=Path)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:]); root=args.output_root.resolve()
    if args.source_blend:
        bpy.ops.wm.open_mainfile(filepath=str(args.source_blend.resolve()))
    else:
        bpy.ops.wm.open_mainfile(filepath=str(base.ROOT/base.SOURCE));field_optics()
        bpy.context.preferences.filepaths.save_version=0
        source=root/SOURCE;source.parent.mkdir(parents=True,exist_ok=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(source),compress=True)
    recipe=args.recipe or (root/RECIPE if args.generate_with else base.ROOT/RECIPE)
    base.cook_loaded_scene(root, recipe, args.generate_with, source_path=SOURCE, export_path=COOK,
                           asset_id=ASSET, generator='tools/blender/make_vesper_field_kit.py',
                           target_dimensions=(.158,1.16,.507))


if __name__=='__main__':
    main()
