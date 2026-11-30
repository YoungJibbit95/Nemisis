"""Review the reimported architectural module, its aperture and assembly in Blender."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys
import tempfile
import bpy
from mathutils import Vector

ROOT=next(path for path in Path(__file__).resolve().parents if (path/"tools/blender/make_nysa_sample_vault.py").is_file())
sys.path.insert(0,str(ROOT/"tools/blender"))
from review_nysa_sample_vault import point, area


def wall_box(label, location, size, material):
    bpy.ops.mesh.primitive_cube_add(size=1,location=location)
    obj=bpy.context.object
    obj.name=label
    obj.dimensions=size
    obj.data.materials.append(material)
    return obj


def finish(name, color):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    shader=m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value=(*color,1)
    shader.inputs["Roughness"].default_value=.72
    return m


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("glb",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--source",type=Path)
    parser.add_argument("--tier",type=int,choices=(0,1,2),default=0)
    parser.add_argument("--views",nargs="+",default=["approach","front","right","assembly","rear","wire"])
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    args.output.mkdir(parents=True,exist_ok=True)
    source_bounds=None
    if args.source:
        bpy.ops.wm.open_mainfile(filepath=str(args.source.resolve()))
        graph=bpy.context.evaluated_depsgraph_get()
        points=[]
        for item in bpy.context.scene.objects:
            if item.type=="MESH":
                evaluated=item.evaluated_get(graph)
                points.extend(evaluated.matrix_world@v.co for v in evaluated.data.vertices)
        source_bounds=[[func(p[k] for p in points) for k in range(3)] for func in (min,max)]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    if args.tier:
        sys.path.insert(0, str(ROOT / "tools/assets"))
        from static_prop_lods import encode, open_glb
        document, binary = open_glb(args.glb)
        primitive = document["meshes"][0]["primitives"][0]
        primitive["indices"] = primitive["extras"]["novacoreIndexLods"][args.tier-1]
        with tempfile.TemporaryDirectory() as temporary:
            preview = Path(temporary) / args.glb.name
            preview.write_bytes(encode(document, bytearray(binary)))
            bpy.ops.import_scene.gltf(filepath=str(preview))
    else:
        bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    meshes=[obj for obj in scene.objects if obj.type=="MESH"]
    if len(meshes)!=1: raise ValueError("Expected one batch")
    model=meshes[0]
    model.data.calc_loop_triangles()
    points=[model.matrix_world @ v.co for v in model.data.vertices]
    lo,hi=[[func(p[k] for p in points) for k in range(3)] for func in (min,max)]
    if not all(math.isfinite(n) for v in points for n in v): raise ValueError("Nonfinite mesh position")
    if lo[0]<-2.701 or hi[0]>2.701 or lo[1]<-.421 or hi[1]>-.189 or lo[2]<-.001 or hi[2]>3.881:
        raise ValueError(f"Outside approved envelope {lo}..{hi}")
    for tri in model.data.loop_triangles:
        vertices=[points[j] for j in tri.vertices]
        if not (all(p.x<=-1.9999 for p in vertices) or all(p.x>=1.9999 for p in vertices) or
                all(p.z>=2.9999 for p in vertices)):
            raise ValueError("Triangle crosses the approved aperture")
    if source_bounds and max(abs(a-b) for source,actual in zip(source_bounds,[lo,hi])
                             for a,b in zip(source,actual))>.0001:
        raise ValueError("Cooked envelope differs from the source Blender scene")
    audit={"glb_sha256":hashlib.sha256(args.glb.read_bytes()).hexdigest(),"blender":bpy.app.version_string,
           "source_bounds_blender_m":source_bounds,"reimport_bounds_blender_m":[lo,hi],
           "index_tier":args.tier,"triangles":len(model.data.loop_triangles),"vertex_count":len(points),
           "aperture_width_height_m":[4,3],"triangles_crossing_aperture":0,
           "mesh_objects":len(meshes),"material_slots":len(model.material_slots),"uv_sets":len(model.data.uv_layers),
           "review_assembly_pivot_step_m":6.0,"installation_pivots_separation_m":14.0}
    (args.output/"reimport.json").write_text(json.dumps(audit,indent=2)+"\n",encoding="utf-8")
    scene.render.engine="CYCLES"
    scene.cycles.device="CPU"
    scene.cycles.samples=8
    scene.cycles.use_denoising=True
    scene.render.threads_mode="FIXED"
    scene.render.threads=2
    scene.world=bpy.data.worlds.new("Diffuse daylight")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.49,.61,.68,1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value=.43
    scene.view_settings.view_transform="AgX"
    scene.render.image_settings.file_format="JPEG"
    scene.render.image_settings.quality=92
    scene.render.resolution_percentage=100
    area("Overcast strip",(-4,-4.5,7.4),5.0,980,(1,.90,.78))
    area("Cloud bounce",(4.4,-6,4.7),4.0,520,(.75,.87,1))
    area("Inner lab bounce",(0,3.7,3.3),3.1,260,(.71,.92,1))
    slab=finish("Existing facade proxy",(.235,.275,.261))
    paving=finish("Approach floor proxy",(.115,.145,.145))
    partition=finish("Inner lab panel proxy",(.10,.16,.16))
    wire=finish("Wire surface",(.40,.53,.52))
    nodes,links=wire.node_tree.nodes,wire.node_tree.links
    line=nodes.new("ShaderNodeWireframe")
    line.use_pixel_size=True
    line.inputs["Size"].default_value=.68
    mix=nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value=(.46,.62,.60,1)
    mix.inputs[2].default_value=(.016,.04,.05,1)
    links.new(line.outputs["Fac"],mix.inputs[0])
    links.new(mix.outputs["Color"],nodes["Principled BSDF"].inputs["Base Color"])
    wall=[]
    for i,x in enumerate((-4.6,4.6)):
        wall.append(wall_box("Existing wall", (x,0,2.15),(5.2,.40,4.30),slab))
    wall.append(wall_box("Existing lintel",(0,0,3.65),(4.0,.40,1.30),slab))
    wall.append(wall_box("Lab interior",(0,4.8,2.0),(20,.18,4.0),partition))
    wall_box("Floor",(0,0,-.122),(30,30,.24),paving)
    surface=model.data.materials[0]
    twin=model.copy()
    scene.collection.objects.link(twin)
    bpy.ops.object.camera_add()
    cam=bpy.context.object
    scene.camera=cam
    for view in args.views:
        cam.data.type="PERSP"
        cam.data.lens=44
        scene.render.resolution_x,scene.render.resolution_y=900,560
        model.location.x=-3 if view=="assembly" else 0
        twin.location.x=3
        twin.hide_render=view!="assembly"
        for obj in wall: obj.hide_render=view in ("rear","wire","assembly")
        model.data.materials[0]=wire if view=="wire" else surface
        target=(0,-.10,1.95)
        if view=="approach": cam.location=(2.5,-8.75,1.70)
        elif view=="right":
            cam.location=(4.48,-2.8,1.63)
            cam.data.lens=43
            target=(2.12,-.30,1.86)
        elif view=="front": cam.location=(0,-8.84,2.02)
        elif view in ("front165","front80"):
            height = 165 if view == "front165" else 80
            scene.render.resolution_x, scene.render.resolution_y = 320, 210
            cam.data.type = "ORTHO"
            cam.data.ortho_scale = 3.88 * scene.render.resolution_x / height
            cam.location = (0,-8.84,1.94)
            target = (0,0,1.94)
        elif view=="rear": cam.location=(-3.6,8.5,2.61)
        elif view=="wire": cam.location=(-2.5,-8.8,3.10)
        elif view=="assembly":
            cam.location=(4.42,-14.2,2.04)
            cam.data.lens=33
        else: raise ValueError(view)
        point(cam,target)
        scene.render.filepath=str((args.output/(view+".jpg")).resolve())
        bpy.ops.render.render(write_still=True)
    print("Portal reimport",json.dumps(audit))


if __name__=="__main__":
    main()
