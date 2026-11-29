"""Render the seven cooked salvage models, one metre per Blender unit."""
import argparse
import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector


ROOT = Path(__file__).resolve().parents[2]
SLUGS = ("helion", "kairon", "orison", "nysa", "khepra", "boreas", "umbra")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=ROOT/"docs/map_concepts/salvage-blender.jpg")
    parser.add_argument("--input",type=Path,default=ROOT/"assets/generated/lore_maps")
    parser.add_argument("--close",action="store_true",help="Frame the torn cargo hull and glider assembly for surface inspection")
    parser.add_argument("--samples",type=int,default=12)
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.world=bpy.data.worlds.new("Neutral studio")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes.get("Background").inputs[0].default_value=(.32,.38,.47,1)
    scene.world.node_tree.nodes.get("Background").inputs[1].default_value=.65
    direction=Vector((-7.5,11.3,6.7)).normalized()
    rotation=(-direction).to_track_quat("-Z","Y")
    right=rotation @ Vector((1,0,0))
    up=rotation @ Vector((0,1,0))
    depth=Vector((up.x,up.y,0)).normalized()
    def point(x,y):
        return right*x+depth*(y/depth.dot(up))
    def label(value,x,y,size):
        curve=bpy.data.curves.new(value,"FONT")
        curve.body=value
        curve.size=size
        curve.align_x="CENTER"
        obj=bpy.data.objects.new(value,curve)
        scene.collection.objects.link(obj)
        obj.location=right*x+up*y+direction*18
        obj.rotation_euler=rotation.to_euler()
        mat=bpy.data.materials.get("Captions")
        if mat is None:
            mat=bpy.data.materials.new("Captions")
            mat.use_nodes=True
            nodes=mat.node_tree.nodes
            emit=nodes.new("ShaderNodeEmission")
            emit.inputs[0].default_value=(.9,.93,1,1)
            mat.node_tree.links.new(emit.outputs[0],nodes.get("Material Output").inputs[0])
        curve.materials.append(mat)
    captions=("Helion  /  Frachtwrack", "Kairon-9  /  Förderantrieb","Orison  /  Gleitertragfläche",
              "Nysa-3  /  Filterbank","Khepra  /  Kühlaggregat","Boreas-17  /  Archivschrank","Umbra  /  Orbitalrelais")
    xs=(-9.3,-3.1,3.1,9.3,-6.2,0,6.2)
    slugs=("helion","orison") if args.close else SLUGS
    for i,slug in enumerate(slugs):
        path=args.input/f"map_{slug}_salvage_near.glb"
        if not path.is_file():
            raise FileNotFoundError(path)
        before=set(scene.objects)
        bpy.ops.import_scene.gltf(filepath=str(path))
        offset=point((-3.1,3.1)[i],-.85) if args.close else point(xs[i],1.65 if i<4 else -3.25)
        for obj in set(scene.objects)-before:
            if obj.parent is None:
                angle={"helion":165,"kairon":170,"khepra":155,"orison":-68}.get(slug,0)
                obj.matrix_world=Matrix.Translation(offset) @ Matrix.Rotation(math.radians(angle),4,"Z") @ obj.matrix_world
        if args.close:
            label(captions[SLUGS.index(slug)],(-3.1,3.1)[i],-1.9,.19)
        else:
            label(captions[i],xs[i],.72 if i<4 else -4.2,.27)
    bpy.ops.mesh.primitive_plane_add(size=150,location=(0,0,-.011))
    mat=bpy.data.materials.new("Studio slate")
    mat.diffuse_color=(.08,.096,.11,1)
    bpy.context.object.data.materials.append(mat)
    for loc,energy,color,angle in [((-8,6,13),2.8,(1,.87,.74),20),((9,-7,7),1.8,(.68,.82,1),30)]:
        bpy.ops.object.light_add(type="SUN",location=loc)
        light=bpy.context.object
        light.rotation_euler=(-Vector(loc)).to_track_quat("-Z","Y").to_euler()
        light.data.energy=energy
        light.data.color=color
        light.data.angle=math.radians(angle)
    bpy.ops.object.camera_add(location=direction*60)
    cam=bpy.context.object
    cam.rotation_euler=rotation.to_euler()
    cam.data.type="ORTHO"
    cam.data.ortho_scale=12.5 if args.close else 25.5
    scene.camera=cam
    scene.render.engine="CYCLES"
    scene.cycles.samples=args.samples
    scene.cycles.use_denoising=True
    scene.render.resolution_x=2304
    scene.render.resolution_y=1032
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format="JPEG"
    scene.render.image_settings.quality=94
    args.output.parent.mkdir(parents=True,exist_ok=True)
    scene.render.filepath=str(args.output.resolve())
    bpy.ops.render.render(write_still=True)


if __name__=="__main__":
    main()
