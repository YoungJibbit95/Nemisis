"""Bake the field observer's planted landing on its original A1 Blender rig."""

import json
import math
import sys
import tempfile
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/assets"))
from cook_operator_lods import open_glb, unpack_accessor

CLIP = "chr_a1_field_observer_01_land"
OUTPUT = ROOT / "assets/metadata/a1_field_observer_landing.json"
# Seconds, pelvis drop, pelvis retreat, and torso pitch in degrees.
KEYS = ((0, 0, 0, 0), (.03, .028, .009, 3), (.08, .097, .035, 11),
        (.105, .093, .032, 10), (.17, .035, .012, 4), (.24, 0, 0, 0))


def pose_at(seconds):
    for (a, *start), (b, *end) in zip(KEYS, KEYS[1:]):
        if seconds <= b:
            t = (seconds - a) / (b - a)
            t = t * t * (3 - 2 * t)
            return [x + (y - x) * t for x, y in zip(start, end)]
    return KEYS[-1][1:]


def aim_segment(bone, rest_vector, new_vector, head):
    swing = rest_vector.rotation_difference(new_vector)
    desired = (swing @ bone.bone.matrix_local.to_quaternion()).to_matrix().to_4x4()
    desired.translation = head
    bone.matrix = desired
    bpy.context.view_layer.update()


def plant_leg(bones, side, offset):
    thigh, calf, foot = (bones[name + "." + side] for name in ("thigh", "calf", "foot"))
    hip, knee, ankle = (bone.bone.head_local.copy() for bone in (thigh, calf, foot))
    upper, lower = knee - hip, ankle - knee
    axis = (ankle - hip).normalized()
    # Leave the almost-straight rest pose smoothly. As weight arrives, the
    # knees travel forward over the boots with a small outward toe angle.
    pole = (upper - axis * upper.dot(axis)).normalized()
    forward = Vector((.20 if side == "R" else -.20, -1.0, 0)).normalized()
    weight = min(1.0, -offset.z / .036)
    pole = pole.lerp(forward, weight * weight * (3 - 2 * weight))
    hip += offset
    target = ankle - hip
    axis = target.normalized()
    pole = (pole - axis * pole.dot(axis)).normalized()
    reach = target.length
    along = (upper.length_squared - lower.length_squared + reach * reach) / (2 * reach)
    bend = math.sqrt(max(0, upper.length_squared - along * along))
    new_knee = hip + axis * along + pole * bend
    aim_segment(thigh, upper, new_knee - hip, hip)
    aim_segment(calf, lower, ankle - new_knee, new_knee)
    foot.matrix = foot.bone.matrix_local
    bpy.context.view_layer.update()


def author(rig):
    rig.animation_data_clear()
    bones = rig.pose.bones
    for bone in bones:
        bone.matrix_basis = Matrix.Identity(4)
    action = bpy.data.actions.new(CLIP)
    rig.animation_data_create().action = action
    rig.animation_data.action_slot = action.slots.new(id_type="OBJECT", name=rig.name)
    scene = bpy.context.scene
    scene.render.fps = 100
    scene.frame_start, scene.frame_end = 0, 24
    keyed = ["spine", *(name + "." + side for side in ("L", "R")
                        for name in ("thigh", "calf", "foot"))]
    for frame in range(25):
        scene.frame_set(frame)
        drop, retreat, pitch = pose_at(frame / 100)
        offset = Vector((0, retreat, -drop))
        pelvis = bones["pelvis"]
        pelvis.matrix = Matrix.Translation(offset) @ pelvis.bone.matrix_local
        bpy.context.view_layer.update()
        pelvis.keyframe_insert("location", frame=frame)
        spine = bones["spine"]
        spine.rotation_mode = "QUATERNION"
        spine.rotation_quaternion = Matrix.Rotation(math.radians(pitch), 3, "X").to_quaternion()
        for side in ("L", "R"):
            plant_leg(bones, side, offset)
        for name in keyed:
            bones[name].rotation_mode = "QUATERNION"
            bones[name].keyframe_insert("rotation_quaternion", frame=frame)
    scene.frame_set(0)
    return set(keyed)


def main():
    source = ROOT / "assets/source/blender/characters/chr_a1_stylized_operator_01.blend"
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    rig = next(obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE")
    rotations = author(rig)
    with tempfile.TemporaryDirectory() as directory:
        exported = Path(directory) / "landing.glb"
        bpy.ops.export_scene.gltf(filepath=str(exported), export_format="GLB",
                                  export_animations=True, export_animation_mode="ACTIVE_ACTIONS",
                                  export_frame_range=True, export_force_sampling=True)
        document, binary = open_glb(exported)
    animation, = [a for a in document["animations"] if any(
        document["nodes"][c["target"]["node"]]["name"] == "pelvis" for c in a["channels"])]
    tracks = []
    for channel in animation["channels"]:
        joint = document["nodes"][channel["target"]["node"]]["name"]
        path = channel["target"]["path"]
        if (joint, path) != ("pelvis", "translation") and not (joint in rotations and path == "rotation"):
            continue
        sampler = animation["samplers"][channel["sampler"]]
        times = [round(t[0], 5) for t in unpack_accessor(document, binary, sampler["input"])]
        values = [[round(v, 7) for v in sample] for sample in unpack_accessor(document, binary, sampler["output"])]
        tracks.append(dict(joint=joint, path=path, times=times, values=values))
    if len(tracks) != len(rotations) + 1 or any(track["times"][-1] != .24 for track in tracks):
        raise ValueError("The exported landing is missing a joint or its final key")
    OUTPUT.write_text(json.dumps(sorted(tracks, key=lambda track: track["joint"]),
                                 separators=(",", ":")) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
