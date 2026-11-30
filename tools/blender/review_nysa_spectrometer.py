"""Inspect a clean GLB reimport and render the touch station in its 2.5 m kit."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0,str(Path(__file__).resolve().parent))
from review_nysa_sample_vault import area, point
from review_nysa_lab_portal import finish, wall_box


def bounds(objects):
    graph=bpy.context.evaluated_depsgraph_get()
    points=[]
    for obj in objects:
        ev=obj.evaluated_get(graph)
        points.extend(ev.matrix_world@v.co for v in ev.data.vertices)
    assert all(math.isfinite(c) for v in points for c in v)
    return [[f(v[axis] for v in points) for axis in range(3)] for f in (min,max)]


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("glb",type=Path)
    p.add_argument("source",type=Path)
    p.add_argument("out",type=Path)
    p.add_argument("--views",nargs="+",default=["approach","front","detail","rear","assembly","wire"])
    args=p.parse_args(sys.argv[sys.argv.index("--")+1:])
    args.out.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.open_mainfile(filepath=str(args.source.resolve()))
    original=[o for o in bpy.context.scene.objects if o.type=="MESH"]
    source_bounds=bounds(original)
    count=len(original)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    scene=bpy.context.scene
    meshes=[o for o in scene.objects if o.type=="MESH"]
    assert len(meshes)==1
    model=meshes[0]
    lo,hi=bounds(meshes)
    assert max(abs(a-b) for row0,row1 in zip(source_bounds,[lo,hi]) for a,b in zip(row0,row1))<.0001
    assert lo[0]>=-1.25001 and hi[0]<=1.25001 and lo[1]>=-.41001 and hi[1]<=.41001
    assert lo[2]>=-.00001 and hi[2]<=2.24001
    assert abs(hi[0]-lo[0]-2.5)<.001
    model.data.calc_loop_triangles()
    assert len(model.material_slots)==1 and len(model.data.uv_layers)==1
    audit=dict(source_sha256=hashlib.sha256(args.source.read_bytes()).hexdigest(),
               glb_sha256=hashlib.sha256(args.glb.read_bytes()).hexdigest(),blender=bpy.app.version_string,
               editable_components=count,source_bounds_blender_m=source_bounds,cooked_bounds_blender_m=[lo,hi],
               snap_error_m=abs(hi[0]-lo[0]-2.5),near_triangles=len(model.data.loop_triangles),
               materials=1,uv_sets=1,review_backend="Cycles CPU")
    (args.out/"reimport.json").write_text(json.dumps(audit,indent=2)+"\n")
    scene.render.engine="CYCLES"
    scene.cycles.device="CPU"
    scene.cycles.samples=8
    scene.cycles.use_denoising=True
    scene.render.threads_mode="FIXED"
    scene.render.threads=2
    scene.render.image_settings.file_format="JPEG"
    scene.render.image_settings.quality=94
    scene.render.resolution_percentage=100
    scene.render.resolution_x,scene.render.resolution_y=840,560
    scene.world=bpy.data.worlds.new("Broad studio light")
    scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes.get("Background")
    bg.inputs[0].default_value=(.42,.57,.63,1)
    bg.inputs[1].default_value=.35
    area("Front daylight",(-2.9,-4.1,4.6),3.1,480,(1,.91,.80))
    area("Hood fill",(3.4,-3.3,2.1),2.5,250,(.66,.85,1))
    area("Rear rim",(-.8,2.9,4.3),2.1,520,(.8,1,.96))
    floor=finish("Floor",(.066,.096,.103))
    wall_box("Review floor",(0,0,-.063),(100,100,.12),floor)
    twin=model.copy()
    scene.collection.objects.link(twin)
    surface=model.data.materials[0]
    wire=finish("Topology",(.48,.60,.61))
    node=wire.node_tree.nodes.new("ShaderNodeWireframe")
    node.use_pixel_size=True
    node.inputs["Size"].default_value=.55
    mix=wire.node_tree.nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value=(.62,.72,.7,1)
    mix.inputs[2].default_value=(.024,.042,.047,1)
    wire.node_tree.links.new(node.outputs["Fac"],mix.inputs[0])
    wire.node_tree.links.new(mix.outputs["Color"],wire.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    bpy.ops.object.camera_add()
    cam=bpy.context.object
    scene.camera=cam
    shots={
        "approach": ((3.0,-5.40,1.76), (0,0,1.10), 48),
        "front": ((-.37,-5.56,1.46),(0,0,1.12),53),
        "detail": ((.67,-2.42,1.63),(-.35,-.05,1.44),53),
        "rear": ((-2.60,4.90,1.85),(0,0,1.13),48),
        "assembly": ((1.07,-7.1,1.8),(0,0,1.10),44),
        "wire": ((-2.59,-5.05,2.41),(0,0,1.12),47)}
    for shot in args.views:
        loc,target,lens=shots[shot]
        twin.hide_render=shot!="assembly"
        model.location.x=-1.25 if shot=="assembly" else 0
        twin.location.x=1.25
        model.data.materials[0]=wire if shot=="wire" else surface
        cam.location=loc
        cam.data.lens=lens
        point(cam,target)
        scene.render.filepath=str((args.out/(shot+".jpg")).resolve())
        bpy.ops.render.render(write_still=True)


if __name__=="__main__":
    main()
