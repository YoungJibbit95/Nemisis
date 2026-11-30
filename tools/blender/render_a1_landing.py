"""Render the reimported A1 landing poses, then assemble the images with host Python."""

import argparse
import json
import math
from pathlib import Path
import sys


FRAMES = (0, 2, 3, 5, 6)
VIEWS = ("eye", "profile")
WIDTH, HEIGHT = 320, 208


def render(glb, output):
    import bpy
    from mathutils import Vector

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(glb.resolve()))
    scene = bpy.context.scene
    rig = next(obj for obj in scene.objects if obj.type == "ARMATURE")
    action = bpy.data.actions.get("chr_a1_fp_arms_01_land")
    if not action or tuple(action.frame_range) != (0, 6):
        raise ValueError("Expected the seven-key zero-based A1 landing action")
    rig.animation_data.use_nla = False
    rig.animation_data.action = action
    rig.animation_data.action_slot = action.slots[0]
    for obj in scene.objects:
        if obj.type == "MESH" and "_lod0_" not in obj.name:
            obj.hide_render = True

    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 12
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 2
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.world = bpy.data.worlds.new("Neutral review environment")
    scene.world.color = (0.14, 0.17, 0.20)
    for location, energy, size in [((-.8, -.8, 1.2), 85, 1.4), ((1.1, .1, .6), 55, 1.0)]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.rotation_euler = (Vector((0, -.55, -.35)) - light.location).to_track_quat("-Z", "Y").to_euler()
    bpy.ops.object.camera_add()
    camera = scene.camera = bpy.context.object
    camera.data.clip_start = 0.01
    output.mkdir(parents=True, exist_ok=True)
    rows = []
    for view in VIEWS:
        if view == "eye":
            camera.location = bpy.data.objects["socket_camera"].matrix_world.translation
            camera.rotation_euler = Vector((0, -1, 0)).to_track_quat("-Z", "Y").to_euler()
            camera.data.type = "PERSP"
            camera.data.sensor_fit = "VERTICAL"
            camera.data.lens = camera.data.sensor_height / (2 * math.tan(math.radians(74 / 2)))
        else:
            camera.location = (1.2, -.13, .18)
            camera.rotation_euler = (Vector((0, -.45, -.34)) - camera.location).to_track_quat("-Z", "Y").to_euler()
            camera.data.type = "ORTHO"
            camera.data.ortho_scale = 1.06
        for frame in FRAMES:
            scene.frame_set(frame)
            if view == "eye":
                wrist = bpy.data.objects["socket_hand_r"].matrix_world.translation
                rows.append({"frame": frame, "time_ms": round(frame / 24 * 1000),
                             "right_hand_m": list(wrist)})
            scene.render.filepath = str((output / f"{view}-{frame}.png").resolve())
            bpy.ops.render.render(write_still=True)
    (output / "poses.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")


def assemble(directory, path):
    from PIL import Image, ImageDraw, ImageFont

    def font(size):
        try:
            return ImageFont.truetype("segoeui.ttf", size)
        except OSError:
            return ImageFont.load_default(size=size)

    pad, gap, label = 22, 6, 38
    width = 2 * pad + len(FRAMES) * WIDTH + (len(FRAMES) - 1) * gap
    sheet = Image.new("RGB", (width, 2 * (HEIGHT + label) + 98), "#20282e")
    draw = ImageDraw.Draw(sheet)
    draw.text((pad, 10), "A1 arms   /   landing recovery", font=font(27), fill="#edf3f4")
    poses = json.loads((directory / "poses.json").read_text(encoding="utf-8"))
    for row, (view, heading) in enumerate(zip(VIEWS, ("Eye socket  /  74° vertical FOV",
                                                       "Side view  /  fixed orthographic camera"), strict=True)):
        y = 48 + row * (HEIGHT + label)
        draw.text((pad, y), heading, font=font(16), fill="#d1dcdf")
        for column, pose in enumerate(poses):
            x = pad + column * (WIDTH + gap)
            with Image.open(directory / f"{view}-{pose['frame']}.png") as tile:
                sheet.paste(tile.convert("RGB"), (x, y + 25))
            if row == 1:
                draw.text((x, y + HEIGHT + 31), f"{pose['time_ms']} ms", font=font(17), fill="#d1dcdf")
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path)


if __name__ == "__main__":
    arguments = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--glb", type=Path)
    action.add_argument("--sheet", type=Path)
    parser.add_argument("--frames", type=Path, required=True)
    args = parser.parse_args(arguments)
    if args.glb:
        render(args.glb, args.frames)
    else:
        assemble(args.frames, args.sheet)
