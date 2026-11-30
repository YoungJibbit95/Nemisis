"""Render review views from the shipped GLB in a new Blender scene."""

import argparse
import json
from pathlib import Path
import sys
import tempfile

import bpy
from mathutils import Vector


def point(obj, target):
    obj.rotation_euler = (Vector(target)-obj.location).to_track_quat("-Z", "Y").to_euler()


def area(name, location, size, energy, color):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.shape, data.size, data.color = energy, "DISK", size, color
    light = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(light)
    light.location = location
    point(light, (0, 0, 1.0))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("glb", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--views", nargs="+", choices=("three-quarter","front","side","rear","paired","wire"),
                        default=["three-quarter","front","side","rear","paired","wire"])
    parser.add_argument("--index-tier", type=int, choices=(0,1,2), default=0)
    parser.add_argument("--pixel-height", type=int, choices=(165,80), help="Review at the engine's projected-height threshold")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    if args.index_tier:
        # Blender imports standard glTF indices. Select the genuine NovaCore
        # accessor in a temporary preview without altering the production GLB.
        sys.path.insert(0,str(Path(__file__).resolve().parent))
        from nysa_vault_lods import encode, open_glb
        document, binary = open_glb(args.glb)
        primitive = document["meshes"][0]["primitives"][0]
        primitive["indices"] = primitive["extras"]["novacoreIndexLods"][args.index_tier-1]
        with tempfile.TemporaryDirectory() as temp:
            review_path = Path(temp) / args.glb.name
            review_path.write_bytes(encode(document,bytearray(binary)))
            bpy.ops.import_scene.gltf(filepath=str(review_path))
    else:
        bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    imported = [obj for obj in scene.objects if obj.type == "MESH"]
    if len(imported) != 1:
        raise ValueError(f"Expected one batched mesh, got {len(imported)}")
    model = imported[0]
    model.data.calc_loop_triangles()
    extrema = [model.matrix_world @ Vector(corner) for corner in model.bound_box]
    low = [min(p[i] for p in extrema) for i in range(3)]
    high = [max(p[i] for p in extrema) for i in range(3)]
    # Blender uses XYZ = width, depth, height. A pair at ±0.95 must meet at x=0.
    if not args.index_tier and (abs((high[0]-low[0])-1.90) > .001 or max(abs(low[2]), abs(high[2]-2.50)) > .001):
        raise ValueError(f"Invalid reimported envelope: {low}..{high}")
    if max(abs(low[1]),abs(high[1])) > .501:
        raise ValueError(f"Reimport crosses cover depth: {low}..{high}")
    args.output.mkdir(parents=True,exist_ok=True)
    stats = {"render_source":args.glb.name, "blender":bpy.app.version_string,
             "index_tier":args.index_tier,"projected_height_px":args.pixel_height,
             "bounds_blender_m":[low,high], "triangles":len(model.data.loop_triangles),
             "material_slots":len(model.material_slots),"uv_layers":len(model.data.uv_layers),
             "snap_error_m":abs(1.90-(high[0]-low[0]))}
    (args.output/"reimport.json").write_text(json.dumps(stats,indent=2)+"\n",encoding="utf-8")
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 12
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 7
    scene.world = bpy.data.worlds.new("Studio ambient")
    scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes.get("Background")
    bg.inputs["Color"].default_value = (.40,.46,.51,1)
    bg.inputs["Strength"].default_value = .28
    bpy.ops.mesh.primitive_plane_add(size=200, location=(0,0,-.003))
    floor = bpy.data.materials.new("Studio slate")
    floor.diffuse_color = (.084,.105,.115,1)
    floor.use_nodes = True
    floor.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (.059,.078,.091,1)
    bpy.context.object.data.materials.append(floor)
    area("Overhead softbox",(-2.9,3.8,6.0),4,620,(1,.905,.77))
    area("Front fill",(3.5,2.6,3.1),3.3,185,(.72,.87,1))
    area("Edge strip",(-2.7,-3.0,4.7),2.7,670,(.78,.9,1))
    area("Rear fill",(2.5,-4.0,3.4),3.6,290,(1,.90,.76))
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    scene.camera = cam
    # Keep camera and light directions on the asset's labelled facade after
    # canonicalizing the root to glTF +Z (Blender -Y).
    for light in (obj for obj in scene.objects if obj.type=="LIGHT"):
        light.location.x *= -1
        light.location.y *= -1
        point(light, (0,0,1.0))
    scene.render.image_settings.file_format = "JPEG"
    scene.render.image_settings.quality = 92
    scene.render.resolution_percentage = 100
    # Reuse a single imported mesh for the 1.9-m modular assembly.
    twin = model.copy()
    scene.collection.objects.link(twin)
    twin.hide_render = True
    wire = bpy.data.materials.new("Runtime triangle inspection")
    wire.use_nodes = True
    nodes, links = wire.node_tree.nodes, wire.node_tree.links
    mask = nodes.new("ShaderNodeWireframe")
    mask.use_pixel_size = True
    mask.inputs["Size"].default_value = .65
    mix = nodes.new("ShaderNodeMixRGB")
    mix.inputs[1].default_value = (.53,.63,.61,1)
    mix.inputs[2].default_value = (.025,.048,.060,1)
    links.new(mask.outputs["Fac"],mix.inputs[0])
    links.new(mix.outputs["Color"],nodes.get("Principled BSDF").inputs["Base Color"])
    surface = model.data.materials[0]
    for view in args.views:
        target = (0,0,1.24)
        twin.hide_render = view != "paired"
        model.location.x = -.95 if view == "paired" else 0.
        twin.location.x = .95
        model.data.materials[0] = wire if view=="wire" else surface
        scene.render.resolution_x,scene.render.resolution_y = 760,800
        cam.data.type = "ORTHO"
        cam.data.ortho_scale = 3.04
        if view in ("wire","three-quarter"):
            cam.location = (-3.7,7.1,3.42)
        elif view=="front":
            cam.location = (0,8,1.24)
        elif view=="side":
            cam.location = (-8,0,1.24)
        elif view=="rear":
            cam.location = (2.2,-7.2,2.65)
        elif view=="paired":
            scene.render.resolution_x,scene.render.resolution_y = 1200,750
            cam.data.type = "PERSP"
            cam.data.lens = 38
            cam.location = (-1.36,5.42,1.65)
            target = (0,0,1.22)
        if args.pixel_height:
            if view=="paired":
                raise ValueError("A single bay is required for a projected-height comparison")
            scene.render.resolution_x = scene.render.resolution_y = 240
            cam.data.ortho_scale = 2.50 * scene.render.resolution_y / args.pixel_height
        cam.location.x *= -1
        cam.location.y *= -1
        point(cam,target)
        scene.render.filepath = str((args.output/(view+".jpg")).resolve())
        bpy.ops.render.render(write_still=True)
    print("Reimport and renders:",json.dumps(stats))


if __name__ == "__main__":
    main()
