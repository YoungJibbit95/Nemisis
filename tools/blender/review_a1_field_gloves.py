"""Reimport the A1 GLB and its real game prop into a CPU Blender review scene."""
import argparse
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector


def load(path, offset):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(path.resolve()))
    objects = set(bpy.data.objects) - before
    for obj in objects:
        if obj.parent is None:
            obj.location += Vector(offset)
        if obj.type == "MESH" and ("blockout" in obj.name or "alignment_bar" in obj.name):
            obj.hide_render = True
    bpy.context.view_layer.update()
    return objects


def solve(rig, side, target):
    bones = [rig.pose.bones[f"{name}.{side}"] for name in ("upper_arm","lower_arm","hand")]
    socket = bpy.data.objects[f"socket_hand_{side.lower()}"]
    local = rig.matrix_world.inverted()
    original = [b.matrix.copy() for b in bones]
    goal = local @ target @ socket.matrix_world.inverted() @ rig.matrix_world @ original[2]
    s,e,w = [m.translation for m in original]
    delta = goal.translation - s
    d = delta.length
    axis = delta.normalized()
    upper, lower = (e-s).length, (w-e).length
    along = (upper**2-lower**2+d**2)/(2*d)
    outward = Vector((-.45 if side == "R" else .45,0,-1))
    pole = local.to_3x3() @ outward
    elbow = s + along*axis + math.sqrt(max(0,upper**2-along**2))*(pole-axis*pole.dot(axis)).normalized()
    for i, point in enumerate((elbow,goal.translation)):
        start = bones[i].matrix.translation
        old = bones[i+1].matrix.translation-start
        turn = old.rotation_difference(point-start).to_matrix().to_4x4()
        orientation = turn @ bones[i].matrix
        orientation.translation = start
        bones[i].matrix = orientation
        bpy.context.view_layer.update()
    bones[2].matrix = goal
    bpy.context.view_layer.update()
    return (socket.matrix_world.translation-target.translation).length


def render(glb, out):
    weapon = Path(__file__).resolve().parents[2]/"assets/processed/normalized/project_assets/wpn_project_rifle_m4a1.glb"
    bpy.ops.wm.read_factory_settings(use_empty=True)
    arms = load(glb,(-.04,-.24,-.02))
    rig = next(o for o in arms if o.type == "ARMATURE")
    rig.animation_data_clear()
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    equipped = load(weapon,(-.13,-.40,-.22))
    targets = {s:next(o for o in equipped if o.name == f"socket_grip_{s.lower()}").matrix_world.copy() for s in ("R","L")}
    gaps = {s:solve(rig,s,targets[s]) for s in targets}
    assert max(gaps.values()) < .0001, gaps
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 10
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x,scene.render.resolution_y = 850,520
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new("Cool grey")
    scene.world.color = (.22,.25,.26)
    for name, point, power, size, color in (
        ("Large key",(.4,.55,1.2),33,.85,(1.,.88,.74)),
        ("Fabric edge",(-.85,-.83,.65),35,.7,(.72,.86,1.)),
        ("Warm return",(-.1,.55,-.40),13,.65,(1.,.90,.82)),
        ("Broad fill",(.28,-1.05,-.48),6,.8,(.88,.93,1.))):
        bpy.ops.object.light_add(type="AREA", location=point)
        light = bpy.context.object
        light.name = name
        light.data.energy = power
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler=(Vector((-.1,-.48,-.20))-light.location).to_track_quat("-Z","Y").to_euler()
    bpy.ops.object.camera_add()
    camera = bpy.context.object
    scene.camera = camera
    out.mkdir(exist_ok=True,parents=True)
    def shot(name,eye,look,width):
        camera.location = eye
        camera.rotation_euler=(Vector(look)-camera.location).to_track_quat("-Z","Y").to_euler()
        camera.data.type = "ORTHO" if width else "PERSP"
        camera.data.ortho_scale = width or 1.
        if not width:
            camera.data.sensor_fit = "VERTICAL"
            camera.data.lens=camera.data.sensor_height/(2*math.tan(math.radians(74/2)))
        scene.render.filepath=str((out / f"{name}.png").resolve())
        bpy.ops.render.render(write_still=True)
    shot("equipped",(-.82,-.04,.28),(-.11,-.54,-.20),.89)
    shot("eye",(0,0,0),(0,-1,0),None)
    shot("firing-hand",(-.48,-.28,-.13),(-.13,-.41,-.22),.235)
    shot("support-hand",(-.52,-.95,-.25),(-.12,-.744,-.16),.20)
    for o in equipped:
        o.hide_render=True
    shot("uncovered",(-.42,-1.03,-.42),(-.13,-.57,-.201),.58)
    for s in targets:
        for digit in ("thumb","index","middle","ring","little"):
            for i in (1,2,3):
                joint = rig.pose.bones[f"{digit}.{i:02d}.{s}"]
                joint.rotation_mode = "XYZ"
                joint.rotation_euler.x += math.radians(18)
    bpy.context.view_layer.update()
    shot("stress",(-.42,-1.03,-.42),(-.13,-.57,-.201),.58)
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()
    shot("bind",(-.40,-1.58,-.01),(-.035,-.965,-.435),.49)
    (out/"fixture.json").write_text(json.dumps({"grip_errors_m":gaps,
        "source_glb":glb.name,"equipment":weapon.name,"review_pose":"A1 hip mounts and native elbow-pole directions; offline grip solve",
        "stress":"18 degree x bend of every digit joint"},indent=2)+"\n",encoding="utf-8")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("glb",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    render(args.glb,args.output)
