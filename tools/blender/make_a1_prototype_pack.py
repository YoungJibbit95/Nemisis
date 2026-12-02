"""Generate the Nemisis A1 prototype visual asset pack in Blender.

Run from the Nemisis repository root:
    blender --background --python tools/blender/make_a1_prototype_pack.py

The script creates original procedural blockout/dev-art only. Weapon silhouettes are
generic game-asset references and do not include real-world functional details,
protected marks, copied geometry, or external assets.
"""

from __future__ import annotations

import argparse
import json
import math
import sys
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Callable

try:
    import bpy
    from mathutils import Vector
except ModuleNotFoundError as exc:
    raise SystemExit("Run this script with Blender, not plain Python.") from exc

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rigging_helpers import normalize_asset_root, rig_procedural_character, scene_rig_metadata
from a1_field_operator import build_field_operator, stabilize_hitbox_indices


REPO_ROOT = Path(__file__).resolve().parents[2]
SOURCE_ROOT = REPO_ROOT / "assets" / "source" / "blender"
EXPORT_ROOT = REPO_ROOT / "assets" / "export" / "gltf"
PACK_MANIFEST = EXPORT_ROOT / "a1_prototype_pack_manifest.json"


@dataclass(frozen=True)
class AssetSpec:
    asset_id: str
    category_dir: str
    category: str
    tags: tuple[str, ...]
    dimensions_m: tuple[float, float, float]
    origin_note: str
    description: str
    sockets: tuple[str, ...]
    collision: str
    lods: tuple[str, ...]
    build: Callable[[], None]


def ensure_dirs(*paths: Path) -> None:
    for path in paths:
        path.mkdir(parents=True, exist_ok=True)


def parse_args() -> argparse.Namespace:
    argv = sys.argv
    if "--" in argv:
        argv = argv[argv.index("--") + 1 :]
    else:
        argv = []

    parser = argparse.ArgumentParser(description="Generate Nemisis A1 prototype blockout assets.")
    parser.add_argument(
        "--only",
        default="all",
        choices=(
            "all",
            "weapon",
            "weapons",
            "compact_rifle",
            "modern_rifle",
            "sidearm",
            "character",
            "characters",
            "operator",
            "arms",
        ),
        help="Generate one group or one asset.",
    )
    parser.add_argument("--output-root", type=Path, help="Stage the selected source, cook and pack manifest beneath this directory.")
    return parser.parse_args(argv)


def clear_scene() -> None:
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()

    for data_block in (
        bpy.data.meshes,
        bpy.data.materials,
        bpy.data.cameras,
        bpy.data.lights,
        bpy.data.armatures,
    ):
        for item in list(data_block):
            if item.users == 0:
                data_block.remove(item)
    for action in list(bpy.data.actions):
        bpy.data.actions.remove(action)


def configure_scene() -> None:
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0
    try:
        bpy.context.scene.render.engine = "BLENDER_EEVEE_NEXT"
    except TypeError:
        pass


def material(
    name: str,
    color: tuple[float, float, float, float],
    metallic: float = 0.0,
    roughness: float = 0.78,
) -> bpy.types.Material:
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.diffuse_color = color
    if color[3] < 1.0:
        mat.blend_method = "BLEND"
        if hasattr(mat, "show_transparent_back"):
            mat.show_transparent_back = True

    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf is not None:
        if "Base Color" in bsdf.inputs:
            bsdf.inputs["Base Color"].default_value = color
        if "Alpha" in bsdf.inputs:
            bsdf.inputs["Alpha"].default_value = color[3]
        if "Roughness" in bsdf.inputs:
            bsdf.inputs["Roughness"].default_value = roughness
        if "Metallic" in bsdf.inputs:
            bsdf.inputs["Metallic"].default_value = metallic
    return mat


def root_empty(name: str) -> bpy.types.Object:
    obj = bpy.data.objects.new(name, None)
    obj.empty_display_type = "PLAIN_AXES"
    obj.empty_display_size = 0.22
    bpy.context.collection.objects.link(obj)
    return obj


def parent_to(obj: bpy.types.Object, parent: bpy.types.Object) -> bpy.types.Object:
    obj.parent = parent
    return obj


def assign_material(obj: bpy.types.Object, mat: bpy.types.Material) -> bpy.types.Object:
    obj.data.materials.append(mat)
    return obj


def apply_object_transform(obj: bpy.types.Object) -> bpy.types.Object:
    for selected in bpy.context.selected_objects:
        selected.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    obj.select_set(False)
    return obj


def cube(
    name: str,
    location: tuple[float, float, float],
    dimensions: tuple[float, float, float],
    mat: bpy.types.Material,
    parent: bpy.types.Object,
    rotation: tuple[float, float, float] = (0.0, 0.0, 0.0),
) -> bpy.types.Object:
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=location, rotation=rotation)
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_mesh"
    obj.scale = dimensions
    assign_material(obj, mat)
    apply_object_transform(obj)
    return parent_to(obj, parent)


def cylinder(
    name: str,
    location: tuple[float, float, float],
    radius: float,
    depth: float,
    mat: bpy.types.Material,
    parent: bpy.types.Object,
    vertices: int = 20,
    rotation: tuple[float, float, float] = (0.0, 0.0, 0.0),
) -> bpy.types.Object:
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=vertices,
        radius=radius,
        depth=depth,
        end_fill_type="NGON",
        location=location,
        rotation=rotation,
    )
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_mesh"
    assign_material(obj, mat)
    apply_object_transform(obj)
    return parent_to(obj, parent)


def cylinder_between(
    name: str,
    start: tuple[float, float, float],
    end: tuple[float, float, float],
    radius: float,
    mat: bpy.types.Material,
    parent: bpy.types.Object,
    vertices: int = 14,
) -> bpy.types.Object:
    start_v = Vector(start)
    end_v = Vector(end)
    direction = end_v - start_v
    depth = direction.length
    if depth <= 0.0001:
        raise ValueError(f"Cannot create zero-length cylinder: {name}")

    bpy.ops.mesh.primitive_cylinder_add(
        vertices=vertices,
        radius=radius,
        depth=depth,
        end_fill_type="NGON",
        location=(start_v + end_v) * 0.5,
    )
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_mesh"
    obj.rotation_euler = direction.to_track_quat("Z", "Y").to_euler()
    assign_material(obj, mat)
    apply_object_transform(obj)
    return parent_to(obj, parent)


def sphere(
    name: str,
    location: tuple[float, float, float],
    radius: float,
    mat: bpy.types.Material,
    parent: bpy.types.Object,
    scale: tuple[float, float, float] = (1.0, 1.0, 1.0),
    segments: int = 16,
    rings: int = 8,
) -> bpy.types.Object:
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=segments,
        ring_count=rings,
        radius=radius,
        location=location,
    )
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_mesh"
    obj.scale = scale
    assign_material(obj, mat)
    apply_object_transform(obj)
    return parent_to(obj, parent)


def empty_socket(
    name: str,
    location: tuple[float, float, float],
    parent: bpy.types.Object,
    display_size: float = 0.08,
) -> bpy.types.Object:
    obj = bpy.data.objects.new(name, None)
    obj.empty_display_type = "SPHERE"
    obj.empty_display_size = display_size
    obj.location = location
    bpy.context.collection.objects.link(obj)
    return parent_to(obj, parent)


def armature(
    name: str,
    bones: list[
        tuple[
            str,
            tuple[float, float, float],
            tuple[float, float, float],
            str | None,
        ]
    ],
    parent: bpy.types.Object,
) -> bpy.types.Object:
    bpy.ops.object.armature_add(enter_editmode=True, location=(0.0, 0.0, 0.0))
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_data"
    obj.data.display_type = "STICK"

    edit_bones = obj.data.edit_bones
    for bone in list(edit_bones):
        edit_bones.remove(bone)

    created: dict[str, bpy.types.EditBone] = {}
    for bone_name, head, tail, parent_name in bones:
        bone = edit_bones.new(bone_name)
        bone.head = head
        bone.tail = tail
        if parent_name:
            bone.parent = created[parent_name]
            bone.use_connect = False
        created[bone_name] = bone

    bpy.ops.object.mode_set(mode="OBJECT")
    obj.show_in_front = True
    return parent_to(obj, parent)


def mesh_stats() -> dict[str, int]:
    mesh_objects = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    vertices = sum(len(obj.data.vertices) for obj in mesh_objects)
    polygons = sum(len(obj.data.polygons) for obj in mesh_objects)
    triangles = 0
    for obj in mesh_objects:
        for poly in obj.data.polygons:
            triangles += max(1, len(poly.vertices) - 2)
    return {
        "mesh_objects": len(mesh_objects),
        "vertices": vertices,
        "polygons": polygons,
        "triangles_estimate": triangles,
    }


def scene_dimensions() -> tuple[float, float, float]:
    mesh_objects = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if not mesh_objects:
        return (0.0, 0.0, 0.0)

    depsgraph = bpy.context.evaluated_depsgraph_get()
    minimum = Vector((math.inf, math.inf, math.inf))
    maximum = Vector((-math.inf, -math.inf, -math.inf))

    for obj in mesh_objects:
        evaluated = obj.evaluated_get(depsgraph)
        for corner in evaluated.bound_box:
            world = evaluated.matrix_world @ Vector(corner)
            minimum.x = min(minimum.x, world.x)
            minimum.y = min(minimum.y, world.y)
            minimum.z = min(minimum.z, world.z)
            maximum.x = max(maximum.x, world.x)
            maximum.y = max(maximum.y, world.y)
            maximum.z = max(maximum.z, world.z)

    dimensions = maximum - minimum
    return (round(dimensions.x, 4), round(dimensions.y, 4), round(dimensions.z, 4))


def rel(path: Path) -> str:
    try:
        return path.relative_to(REPO_ROOT).as_posix()
    except ValueError:
        return path.as_posix()


def metadata_for(
    spec: AssetSpec,
    source_path: Path,
    export_path: Path,
    stats: dict[str, int],
    dimensions_m: tuple[float, float, float],
) -> dict[str, object]:
    return {
        "id": spec.asset_id,
        "source": rel(source_path),
        "export": rel(export_path),
        "category": spec.category,
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "blender_up_axis": "+Z",
        "blender_forward_axis": "-Y",
        "dimensions_m": dimensions_m,
        "target_dimensions_m": spec.dimensions_m,
        "origin": spec.origin_note,
        "sockets": list(spec.sockets),
        "collision": spec.collision,
        "lods": list(spec.lods),
        "license": "original_project_asset",
        "external_assets": False,
        "visual_reference_note": "Original procedural blockout inspired by broad sci-fi shooter silhouettes; no protected marks, copied geometry, or real functional implementation details.",
        "generated_by": "tools/blender/make_a1_prototype_pack.py",
        "generated_at_utc": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "stats": stats,
    }


def save_and_export(spec: AssetSpec) -> dict[str, object]:
    if spec.asset_id == "wpn_a1_modern_rifle_01":
        from make_a1_vesper import ROOT, SOURCE, EXPORT, cook_loaded_scene
        metadata = cook_loaded_scene(REPO_ROOT, ROOT / SOURCE.with_suffix(".indices.zlib"))
        return {key: metadata[key] for key in ("id", "category", "source", "export", "dimensions_m",
                "target_dimensions_m", "sockets", "collision", "lods", "bytes", "stats")} | {
            "metadata": EXPORT.with_suffix(".metadata.json").as_posix(),
            "description": spec.description,
        }

    source_dir = SOURCE_ROOT / spec.category_dir
    export_dir = EXPORT_ROOT / spec.category_dir
    ensure_dirs(source_dir, export_dir)

    source_path = source_dir / f"{spec.asset_id}.blend"
    export_path = export_dir / f"{spec.asset_id}.glb"
    metadata_path = export_dir / f"{spec.asset_id}.metadata.json"

    normalize_asset_root(
        spec.asset_id,
        origin_socket="socket_grip_r" if spec.category == "weapon" else "socket_camera" if "arms" in spec.asset_id else None,
        rotate_positive_y_to_negative_y=spec.category == "weapon" or "arms" in spec.asset_id,
    )

    if hasattr(bpy.context.preferences.filepaths, "save_version"):
        bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(source_path))
    stats = mesh_stats()
    dimensions_m = scene_dimensions()
    bpy.ops.export_scene.gltf(
        filepath=str(export_path),
        export_format="GLB",
        export_yup=True,
        export_skins=True,
        export_animations=True,
        export_animation_mode="ACTIONS",
        export_optimize_animation_keep_anim_armature=spec.asset_id != "chr_a1_fp_arms_01",
    )

    if spec.asset_id == "chr_a1_stylized_operator_01":
        stabilize_hitbox_indices(export_path)
    metadata = metadata_for(spec, source_path, export_path, stats, dimensions_m)
    if spec.asset_id == "chr_a1_stylized_operator_01":
        metadata["visual_reference_note"] = "Original Nysa field suit with tailored fabric, ceramic armor, smoked visor, repair pack and stitched gloves."
        metadata["preview_hidden_nodes"] = [spec.collision, *sorted(
            obj.name for obj in bpy.context.scene.objects
            if obj.type == "MESH" and obj.name.startswith("hitbox_" + spec.asset_id + "_")
        )]
    metadata.update(scene_rig_metadata(spec.asset_id))
    if spec.asset_id == "chr_a1_fp_arms_01":
        from a1_anatomical_arms import cook_contact_masks, describe_glove

        cook_contact_masks(export_path)
        describe_glove(metadata)
    metadata["bytes"] = export_path.stat().st_size
    metadata_path.write_text(json.dumps(metadata, indent=2), encoding="utf-8")

    print(f"Wrote {rel(source_path)}")
    print(f"Wrote {rel(export_path)}")
    print(f"Wrote {rel(metadata_path)}")

    return {
        "id": spec.asset_id,
        "category": spec.category,
        "source": rel(source_path),
        "export": rel(export_path),
        "metadata": rel(metadata_path),
        "dimensions_m": dimensions_m,
        "target_dimensions_m": spec.dimensions_m,
        "description": spec.description,
        "sockets": list(spec.sockets),
        "collision": spec.collision,
        "lods": list(spec.lods),
        "bytes": export_path.stat().st_size,
        "stats": stats,
    }


def build_compact_rifle() -> None:
    clear_scene()
    configure_scene()
    root = root_empty("wpn_a1_compact_rifle_01")

    polymer = material("mat_a1_compact_rifle_polymer", (0.055, 0.060, 0.064, 1.0))
    metal = material("mat_a1_compact_rifle_gunmetal", (0.30, 0.32, 0.33, 1.0), metallic=0.1)
    rubber = material("mat_a1_compact_rifle_rubber", (0.025, 0.027, 0.030, 1.0))
    accent = material("mat_a1_compact_rifle_teal_mark", (0.06, 0.58, 0.66, 1.0))
    safe = material("mat_a1_compact_rifle_safety_orange", (0.90, 0.34, 0.08, 1.0))

    cube("wpn_a1_compact_rifle_01_lod0_upper_body", (0.0, 0.09, 0.055), (0.165, 0.36, 0.095), metal, root)
    cube("wpn_a1_compact_rifle_01_lod0_lower_body", (0.0, -0.04, -0.020), (0.150, 0.255, 0.085), polymer, root)
    cube("wpn_a1_compact_rifle_01_lod0_top_rail", (0.0, 0.105, 0.140), (0.090, 0.465, 0.026), rubber, root)
    cube("wpn_a1_compact_rifle_01_lod0_handguard", (0.0, 0.365, 0.030), (0.185, 0.280, 0.090), polymer, root)
    cylinder(
        "wpn_a1_compact_rifle_01_lod0_front_tube",
        (0.0, 0.535, 0.035),
        0.035,
        0.245,
        metal,
        root,
        vertices=18,
        rotation=(math.pi / 2.0, 0.0, 0.0),
    )
    cylinder(
        "wpn_a1_compact_rifle_01_lod0_muzzle_mark",
        (0.0, 0.670, 0.035),
        0.044,
        0.055,
        rubber,
        root,
        vertices=18,
        rotation=(math.pi / 2.0, 0.0, 0.0),
    )
    cube("wpn_a1_compact_rifle_01_lod0_rear_support", (0.0, -0.295, 0.035), (0.135, 0.205, 0.070), rubber, root)
    cube("wpn_a1_compact_rifle_01_lod0_stock_pad", (0.0, -0.425, 0.040), (0.175, 0.035, 0.115), rubber, root)
    cube("wpn_a1_compact_rifle_01_lod0_magazine", (0.0, -0.005, -0.195), (0.082, 0.065, 0.250), polymer, root, rotation=(math.radians(-5.0), 0.0, 0.0))
    cube("wpn_a1_compact_rifle_01_lod0_grip", (0.0, -0.180, -0.170), (0.070, 0.062, 0.190), rubber, root, rotation=(math.radians(-10.0), 0.0, 0.0))
    cube("wpn_a1_compact_rifle_01_lod0_support_stop", (0.0, 0.255, -0.085), (0.090, 0.040, 0.080), accent, root)
    cube("wpn_a1_compact_rifle_01_lod0_rear_sight", (0.0, -0.095, 0.185), (0.070, 0.050, 0.050), accent, root)
    cube("wpn_a1_compact_rifle_01_lod0_front_sight", (0.0, 0.410, 0.178), (0.056, 0.045, 0.052), accent, root)
    cube("wpn_a1_compact_rifle_01_lod0_side_mark", (-0.088, 0.050, 0.030), (0.014, 0.100, 0.035), safe, root)
    cube("wpn_a1_compact_rifle_01_lod1_blockout", (0.0, 0.110, 0.020), (0.130, 0.800, 0.085), polymer, root)

    empty_socket("socket_muzzle", (0.0, 0.705, 0.035), root)
    empty_socket("socket_grip_r", (0.0, -0.180, -0.105), root)
    empty_socket("socket_grip_l", (0.0, 0.255, -0.075), root)
    empty_socket("socket_eject", (0.095, 0.040, 0.090), root)
    empty_socket("socket_vfx", (0.0, 0.705, 0.035), root)


def build_modern_rifle() -> None:
    from make_a1_vesper import ROOT, SOURCE
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / SOURCE))


def build_compact_sidearm() -> None:
    clear_scene()
    configure_scene()
    root = root_empty("wpn_a1_compact_sidearm_01")

    polymer = material("mat_a1_sidearm_polymer", (0.048, 0.050, 0.054, 1.0))
    slide = material("mat_a1_sidearm_slide", (0.29, 0.305, 0.32, 1.0), metallic=0.08)
    dark = material("mat_a1_sidearm_dark_detail", (0.018, 0.020, 0.022, 1.0))
    accent = material("mat_a1_sidearm_orange_mark", (0.92, 0.40, 0.08, 1.0))

    cube("wpn_a1_compact_sidearm_01_lod0_slide", (0.0, 0.060, 0.060), (0.125, 0.300, 0.060), slide, root)
    cube("wpn_a1_compact_sidearm_01_lod0_frame", (0.0, 0.010, 0.006), (0.115, 0.225, 0.054), polymer, root)
    cylinder(
        "wpn_a1_compact_sidearm_01_lod0_front_opening",
        (0.0, 0.235, 0.063),
        0.022,
        0.052,
        dark,
        root,
        vertices=18,
        rotation=(math.pi / 2.0, 0.0, 0.0),
    )
    cube("wpn_a1_compact_sidearm_01_lod0_grip", (0.0, -0.100, -0.125), (0.075, 0.075, 0.215), polymer, root, rotation=(math.radians(-12.0), 0.0, 0.0))
    cube("wpn_a1_compact_sidearm_01_lod0_grip_backstrap", (0.0, -0.146, -0.120), (0.085, 0.030, 0.205), dark, root, rotation=(math.radians(-12.0), 0.0, 0.0))
    cube("wpn_a1_compact_sidearm_01_lod0_trigger_guard", (0.0, 0.030, -0.063), (0.096, 0.074, 0.034), polymer, root)
    cube("wpn_a1_compact_sidearm_01_lod0_trigger_visual", (0.0, 0.000, -0.064), (0.035, 0.018, 0.062), dark, root, rotation=(math.radians(-8.0), 0.0, 0.0))
    cube("wpn_a1_compact_sidearm_01_lod0_front_sight", (0.0, 0.197, 0.104), (0.034, 0.026, 0.021), accent, root)
    cube("wpn_a1_compact_sidearm_01_lod0_rear_sight", (0.0, -0.070, 0.106), (0.050, 0.032, 0.024), accent, root)
    cube("wpn_a1_compact_sidearm_01_lod0_base_plate", (0.0, -0.165, -0.245), (0.092, 0.082, 0.026), dark, root, rotation=(math.radians(-12.0), 0.0, 0.0))
    cube("wpn_a1_compact_sidearm_01_lod1_blockout", (0.0, 0.020, 0.010), (0.105, 0.355, 0.075), polymer, root)

    empty_socket("socket_muzzle", (0.0, 0.280, 0.063), root)
    empty_socket("socket_grip_r", (0.0, -0.100, -0.115), root)
    empty_socket("socket_grip_l", (0.0, 0.015, -0.060), root)
    empty_socket("socket_eject", (0.075, 0.060, 0.100), root)
    empty_socket("socket_vfx", (0.0, 0.280, 0.063), root)


def build_stylized_operator() -> None:
    clear_scene()
    configure_scene()
    root = root_empty("chr_a1_stylized_operator_01")

    hitbox = material("mat_a1_operator_hitbox_guide", (1.0, 0.76, 0.08, 0.24))
    collision = material("mat_a1_operator_collision_proxy", (0.0, 1.0, 0.36, 0.18))

    sphere("hitbox_chr_a1_stylized_operator_01_head", (0.0, 0.0, 1.66), 0.225, hitbox, root, scale=(1.0, 0.92, 1.0), segments=12, rings=6)
    cube("hitbox_chr_a1_stylized_operator_01_torso", (0.0, 0.0, 1.12), (0.58, 0.42, 0.58), hitbox, root)
    cube("hitbox_chr_a1_stylized_operator_01_pelvis", (0.0, 0.0, 0.70), (0.48, 0.36, 0.28), hitbox, root)
    cylinder("col_chr_a1_stylized_operator_01_capsule", (0.0, 0.0, 0.90), 0.40, 1.80, collision, root, vertices=20)

    rig = armature(
        "rig_chr_a1_stylized_operator_01",
        [
            ("root", (0.0, 0.0, 0.0), (0.0, 0.0, 0.18), None),
            ("pelvis", (0.0, 0.0, 0.62), (0.0, 0.0, 0.84), "root"),
            ("spine", (0.0, 0.0, 0.84), (0.0, 0.0, 1.34), "pelvis"),
            ("neck", (0.0, 0.0, 1.34), (0.0, 0.0, 1.50), "spine"),
            ("head", (0.0, 0.0, 1.50), (0.0, 0.0, 1.80), "neck"),
            ("upper_arm.R", (0.34, 0.0, 1.32), (0.50, -0.01, 0.97), "spine"),
            ("lower_arm.R", (0.50, -0.01, 0.97), (0.39, -0.10, 0.65), "upper_arm.R"),
            ("hand.R", (0.39, -0.10, 0.65), (0.39, -0.13, 0.53), "lower_arm.R"),
            ("upper_arm.L", (-0.34, 0.0, 1.32), (-0.50, -0.01, 0.97), "spine"),
            ("lower_arm.L", (-0.50, -0.01, 0.97), (-0.39, -0.10, 0.65), "upper_arm.L"),
            ("hand.L", (-0.39, -0.10, 0.65), (-0.39, -0.13, 0.53), "lower_arm.L"),
            ("thigh.R", (0.14, 0.0, 0.62), (0.16, -0.01, 0.36), "pelvis"),
            ("calf.R", (0.16, -0.01, 0.36), (0.14, -0.04, 0.11), "thigh.R"),
            ("foot.R", (0.14, -0.04, 0.11), (0.14, -0.21, 0.04), "calf.R"),
            ("thigh.L", (-0.14, 0.0, 0.62), (-0.16, -0.01, 0.36), "pelvis"),
            ("calf.L", (-0.16, -0.01, 0.36), (-0.14, -0.04, 0.11), "thigh.L"),
            ("foot.L", (-0.14, -0.04, 0.11), (-0.14, -0.21, 0.04), "calf.L"),
        ],
        root,
    )

    empty_socket("socket_root", (0.0, 0.0, 0.0), root)
    empty_socket("socket_camera", (0.0, -0.165, 1.62), root)
    empty_socket("socket_weapon_root", (0.0, -0.360, 1.235), root)
    empty_socket("socket_hand_r", (0.390, -0.115, 0.575), root)
    empty_socket("socket_hand_l", (-0.390, -0.115, 0.575), root)
    empty_socket("socket_head", (0.0, -0.180, 1.660), root)
    empty_socket("socket_backpack", (0.0, 0.270, 1.160), root)
    empty_socket("socket_vfx", (0.0, -0.260, 1.200), root)
    rig_procedural_character("chr_a1_stylized_operator_01", rig, first_person=False)
    build_field_operator(rig)


def build_first_person_arms() -> None:
    from a1_anatomical_arms import build_scene

    build_scene()


ASSETS: tuple[AssetSpec, ...] = (
    AssetSpec(
        asset_id="wpn_a1_compact_rifle_01",
        category_dir="weapons",
        category="weapon",
        tags=("all", "weapon", "weapons", "compact_rifle"),
        dimensions_m=(0.19, 1.13, 0.49),
        origin_note="Root origin is socket_grip_r; Blender forward axis is -Y.",
        description="Compact generic rifle blockout with short receiver, enclosed front silhouette, compact rear support, readable magazine, and inspection sockets.",
        sockets=("socket_muzzle", "socket_grip_r", "socket_grip_l", "socket_eject", "socket_vfx"),
        collision="none",
        lods=("wpn_a1_compact_rifle_01_lod0", "wpn_a1_compact_rifle_01_lod1"),
        build=build_compact_rifle,
    ),
    AssetSpec(
        asset_id="wpn_a1_modern_rifle_01",
        category_dir="weapons",
        category="weapon",
        tags=("all", "weapon", "weapons", "modern_rifle"),
        dimensions_m=(0.19, 1.45, 0.60),
        origin_note="Root origin is socket_grip_r; Blender forward axis is -Y.",
        description="Vesper field-system showcase with ceramic induction loop, removable charge cell and suspended shoulder yoke.",
        sockets=("socket_muzzle", "socket_grip_r", "socket_grip_l", "socket_eject", "socket_vfx"),
        collision="none",
        lods=("wpn_a1_modern_rifle_01_lod0",),
        build=build_modern_rifle,
    ),
    AssetSpec(
        asset_id="wpn_a1_compact_sidearm_01",
        category_dir="weapons",
        category="weapon",
        tags=("all", "weapon", "weapons", "sidearm"),
        dimensions_m=(0.13, 0.45, 0.35),
        origin_note="Root origin is socket_grip_r; Blender forward axis is -Y.",
        description="Generic compact sidearm blockout with clear slide/frame/grip silhouette, simple sights, and first-person sockets.",
        sockets=("socket_muzzle", "socket_grip_r", "socket_grip_l", "socket_eject", "socket_vfx"),
        collision="none",
        lods=("wpn_a1_compact_sidearm_01_lod0", "wpn_a1_compact_sidearm_01_lod1"),
        build=build_compact_sidearm,
    ),
    AssetSpec(
        asset_id="chr_a1_stylized_operator_01",
        category_dir="characters",
        category="character",
        tags=("all", "character", "characters", "operator"),
        dimensions_m=(1.02, 0.56, 1.84),
        origin_note="Origin at feet/root on the floor.",
        description="Nysa field survey operator with joint-weighted clothing, formed ceramic armor, a sealed helmet, field instruments and repair pack.",
        sockets=("socket_root", "socket_camera", "socket_weapon_root", "socket_hand_r", "socket_hand_l", "socket_head", "socket_backpack", "socket_vfx"),
        collision="col_chr_a1_stylized_operator_01_capsule",
        lods=("chr_a1_stylized_operator_01_lod0",),
        build=build_stylized_operator,
    ),
    AssetSpec(
        asset_id="chr_a1_fp_arms_01",
        category_dir="characters",
        category="character",
        tags=("all", "character", "characters", "arms"),
        dimensions_m=(0.58, 0.89, 0.44),
        origin_note="Origin at camera/root alignment point.",
        description="A1 leather field gloves on the Project hand last, with a continuous sewn wrist, fitted sleeves and role-specific finger poses.",
        sockets=("socket_camera", "socket_weapon_root", "socket_hand_r", "socket_hand_l", "socket_vfx"),
        collision="none",
        lods=("chr_a1_fp_arms_01_lod0",),
        build=build_first_person_arms,
    ),
)


def selected_assets(only: str) -> list[AssetSpec]:
    return [spec for spec in ASSETS if only in spec.tags]


def write_pack_manifest(records: list[dict[str, object]]) -> None:
    manifest = {
        "pack_id": "nemisis_a1_prototype_pack",
        "generated_at_utc": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "generator": "tools/blender/make_a1_prototype_pack.py",
        "blender_version": bpy.app.version_string,
        "units": "meters",
        "external_assets": False,
        "asset_count": len(records),
        "assets": records,
    }
    ensure_dirs(PACK_MANIFEST.parent)
    PACK_MANIFEST.write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"Wrote {rel(PACK_MANIFEST)}")


def main() -> None:
    global REPO_ROOT, SOURCE_ROOT, EXPORT_ROOT, PACK_MANIFEST
    args = parse_args()
    if args.output_root is not None:
        REPO_ROOT = args.output_root.resolve()
        SOURCE_ROOT = REPO_ROOT / "assets" / "source" / "blender"
        EXPORT_ROOT = REPO_ROOT / "assets" / "export" / "gltf"
        PACK_MANIFEST = EXPORT_ROOT / "a1_prototype_pack_manifest.json"
    specs = selected_assets(args.only)
    if not specs:
        raise SystemExit(f"No assets matched --only {args.only!r}.")

    records: list[dict[str, object]] = []
    for spec in specs:
        spec.build()
        records.append(save_and_export(spec))

    write_pack_manifest(records)


if __name__ == "__main__":
    main()
