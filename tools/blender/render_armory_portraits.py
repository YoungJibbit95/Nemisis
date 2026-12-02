"""Render the loadout card cutouts. Run blender -b -t 4 -P tools/blender/render_armory_portraits.py."""

import argparse
import sys
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[2]
MODELS = {
    "ar_01": "wpn_project_rifle_m4a1",
    "smg_01": "wpn_project_smg_fr17",
    "shotgun_01": "wpn_project_rifle_ncar",
    "sidearm_01": "wpn_project_sidearm_glock19",
}


def helion_finish():
    finish = ROOT / "assets/generated/helion_rifle"
    images = {"M4A1_Base_Color": "rifle_graphite.jpg", "M4A1_Height": "rifle_normal.png"}
    for source, filename in images.items():
        original = bpy.data.images[source]
        replacement = bpy.data.images.load(str(finish / filename))
        replacement.colorspace_settings.name = original.colorspace_settings.name
        original.user_remap(replacement)


def area_light(scene, name, target, offset, span, power, size, color):
    light = bpy.data.lights.new(name, "AREA")
    light.energy = power * span ** 2
    light.shape = "DISK"
    light.size = size * span
    light.color = color
    obj = bpy.data.objects.new(name, light)
    scene.collection.objects.link(obj)
    obj.location = target + offset * span
    obj.rotation_euler = (-offset).to_track_quat("-Z", "Y").to_euler()


def render(weapon, output):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    source = ROOT / "assets/processed/normalized/project_assets" / (MODELS[weapon] + ".glb")
    bpy.ops.import_scene.gltf(filepath=str(source), import_pack_images=True)
    if weapon == "ar_01":
        helion_finish()
    scene = bpy.context.scene
    world_up = Vector((0, 0, 1))
    muzzle = scene.objects["socket_muzzle"].matrix_world.translation
    grip = scene.objects["socket_grip_r"].matrix_world.translation
    forward = Vector((muzzle.x - grip.x, muzzle.y - grip.y, 0)).normalized()
    side = world_up.cross(forward).normalized()
    eye = (side + forward * 0.35 + world_up * 0.22).normalized()
    orientation = (-eye).to_track_quat("-Z", "Y")
    right, up = orientation @ Vector((1, 0, 0)), orientation @ Vector((0, 1, 0))
    # Fit actual vertices. Part bounds can include empty space around rotated accessories.
    points = [obj.matrix_world @ vertex.co for obj in scene.objects if obj.type == "MESH"
              for vertex in obj.data.vertices]
    extents = []
    for axis in (right, up, eye):
        coords = [point.dot(axis) for point in points]
        extents.append((min(coords), max(coords)))
    center = sum((axis * ((a + b) * 0.5) for axis, (a, b) in zip((right, up, eye), extents)), Vector())
    width = extents[0][1] - extents[0][0]
    height = extents[1][1] - extents[1][0]
    span = max(width, height)
    camera = bpy.data.cameras.new("Product camera")
    camera.type = "ORTHO"
    camera.ortho_scale = max(width / 0.88, 2 * height / 0.82)
    obj = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(obj)
    obj.location = center + eye * (3 * span)
    obj.rotation_euler = orientation.to_euler()
    scene.camera = obj
    scene.world = bpy.data.worlds.new("Neutral studio")
    scene.world.use_nodes = True
    background = scene.world.node_tree.nodes.get("Background")
    background.inputs["Color"].default_value = (0.65, 0.68, 0.74, 1)
    background.inputs["Strength"].default_value = 0.48
    area_light(scene, "Large key", center, side + 0.65 * forward + world_up, span, 120, 1.4, (1.0, 0.93, 0.85))
    area_light(scene, "Front fill", center, side - 0.9 * forward + 0.10 * world_up, span, 48, 1.2, (0.86, 0.90, 1.0))
    area_light(scene, "Violet rim", center, -side - 0.35 * forward + 1.05 * world_up, span, 170, 1.05, (0.72, 0.61, 1.0))
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.film_transparent = True
    scene.render.resolution_x, scene.render.resolution_y = 600, 300
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "AgX"
    scene.render.image_settings.file_format = "TARGA_RAW"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.filepath = str(output / (weapon + ".tga"))
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT / "assets/ui/armory")
    parser.add_argument("--weapon", choices=MODELS, action="append")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    output = args.out.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for weapon in args.weapon or MODELS:
        render(weapon, output)
