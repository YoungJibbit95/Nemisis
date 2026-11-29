"""Render actual reimported Vesper GLBs on the same metre-scaled review stage."""
import argparse
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

def look(obj, target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat("-Z","Y").to_euler()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("glb",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--views",nargs="+",default=["profile","three-quarter","rear","size"])
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    args.output.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()),import_pack_images=True)
    scene=bpy.context.scene
    scene.render.engine="CYCLES"
    scene.cycles.samples=10
    scene.cycles.device="CPU"
    scene.cycles.use_denoising=True
    scene.world=bpy.data.worlds.new("Neutral studio")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes.get("Background").inputs[0].default_value=(.28,.34,.37,1)
    scene.world.node_tree.nodes.get("Background").inputs[1].default_value=.55
    scene.render.image_settings.file_format="JPEG"
    scene.render.image_settings.quality=94
    scene.render.resolution_x,scene.render.resolution_y=810,470
    scene.render.resolution_percentage=100
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.244))
    floor=bpy.data.materials.new("Stage slate")
    floor.diffuse_color=(.045,.067,.08,1)
    bpy.context.object.data.materials.append(floor)
    target=(0,-.395,.1)
    for loc,power,size,color in [((-1.1,.5,1.7),85,1.3,(1,.94,.83)),
            ((.65,-1,1.2),105,1.0,(.75,.93,1)),((-.8,-1.4,.5),32,.8,(.82,.92,1))]:
        bpy.ops.object.light_add(type="AREA",location=loc)
        light=bpy.context.object
        light.data.energy,light.data.shape,light.data.size=power,"DISK",size
        light.data.color=color
        look(light,target)
    bpy.ops.object.camera_add()
    cam=bpy.context.object
    scene.camera=cam
    cam.data.type="ORTHO"
    views={"profile":((-2.1,-.43,.38),1.68),"three-quarter":((-1.5,-1.5,.88),1.63),
           "rear":((1.65,.53,.80),1.66),"size":((-2,-1.3,.53),4.4)}
    for name in args.views:
        pos,scale=views[name]
        cam.location=pos
        cam.data.ortho_scale=scale
        look(cam,target)
        scene.render.filepath=str((args.output/(name+".jpg")).resolve())
        bpy.ops.render.render(write_still=True)
if __name__=="__main__":
    main()
