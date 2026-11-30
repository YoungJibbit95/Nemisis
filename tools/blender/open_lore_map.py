"""Open cooked Nemisis map geometry in Blender, render it, or stage art edits."""

import argparse
import math
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[2]
MAPS = {
    "helion": ("Helion — The Broken Ring", Vector((1.15, 1.35, 1.12))),
    "kairon": ("Kairon-9 — The Hollow Moon", Vector((1.18, 1.4, 1.10))),
    "orison": ("Orison Prime — Skygrave", Vector((1.0, 1.45, 1.14))),
    "nysa": ("Nysa-3 — Green Silence", Vector((-1.12, -1.4, 1.10))),
    "khepra": ("Khepra — The Glass Desert", Vector((1.28, 1.45, 1.07))),
    "boreas": ("Boreas-17 — White Archive", Vector((-1.12, -1.47, 1.11))),
    "umbra": ("Umbra Null — Ascension Core", Vector((-0.50, 1.44, 1.16))),
}
LAYERS = ("core", "detail")
INSTANCE_COLLECTIONS = {
    "prop": ("Prop Instances", "Prop"),
    "field": ("Natural Model Instances", "Natural Model"),
    "salvage": ("Industrial Model Instances", "Industrial Model"),
    "env_nysa_sample_vault_01": ("Sample Storage Instances", "Sample Vault"),
    "env_nysa_lab_portal_01": ("Sample Lab Entrances", "Sample Lab Portal"),
    "env_nysa_spectrometer_01": ("Core Analysis Station", "Spectrometer"),
}


def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", choices=MAPS)
    parser.add_argument("--render", type=Path, metavar="PNG")
    parser.add_argument("--save-blend", type=Path, metavar="BLEND")
    parser.add_argument("--edited-blend", type=Path, metavar="BLEND")
    parser.add_argument("--export-dir", type=Path, metavar="DIR")
    parser.add_argument("--width", type=int, default=1080)
    parser.add_argument("--samples", type=int, default=16)
    parser.add_argument("--threads", type=int, default=0, help="Render threads, 0 uses Blender's default")
    parser.add_argument("--device", choices=("cpu", "optix"), default="cpu")
    parser.add_argument("--eye", type=float, nargs=3, metavar=("X", "Y", "Z"))
    parser.add_argument("--look", type=float, nargs=3, metavar=("X", "Y", "Z"))
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
    if args.export_dir and not args.edited_blend:
        parser.error("--export-dir requires an explicitly chosen --edited-blend")
    if args.width < 320 or args.samples < 1:
        parser.error("--width must be at least 320 and --samples must be positive")
    if (args.eye is None) != (args.look is None):
        parser.error("--eye and --look must be supplied together")
    if args.eye is not None and args.eye == args.look:
        parser.error("--eye and --look must be different")
    if args.threads < 0:
        parser.error("--threads must be nonnegative")
    return args


def import_glb(path, collection):
    if not path.is_file():
        raise FileNotFoundError(path)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(path))
    imported = set(bpy.data.objects) - before
    if not any(obj.type == "MESH" for obj in imported):
        raise RuntimeError(f"GLB contains no meshes: {path}")
    for obj in imported:
        for user_collection in tuple(obj.users_collection):
            user_collection.objects.unlink(obj)
        collection.objects.link(obj)


def asset_path(slug, suffix):
    return ROOT / "assets" / "generated" / "lore_maps" / f"map_{slug}_{suffix}.glb"


def geometry_bounds(scene):
    points = [
        obj.matrix_world @ Vector(corner)
        for layer in LAYERS
        for obj in scene.collection.children[layer].all_objects
        if obj.type == "MESH"
        for corner in obj.bound_box
    ]
    if not points:
        raise RuntimeError("Both map collections are empty")
    lower = Vector(tuple(min(point[axis] for point in points) for axis in range(3)))
    upper = Vector(tuple(max(point[axis] for point in points) for axis in range(3)))
    return lower, upper


def blender_position(x, y, z):
    return Vector((x, -z, y))


def import_instances(scene, slug, style, placements):
    collection_name, label = INSTANCE_COLLECTIONS[style]
    source = bpy.data.collections.new(f"Near {label} Asset")
    path = (ROOT / "assets/generated/studio" / f"{style}.glb"
            if style.startswith("env_nysa_") else asset_path(slug, f"{style}_near"))
    import_glb(path, source)
    collection = bpy.data.collections.new(collection_name)
    scene.collection.children.link(collection)
    for index, (position, yaw) in enumerate(placements, 1):
        obj = bpy.data.objects.new(f"{label} {index:02d}", None)
        collection.objects.link(obj)
        obj.instance_type = "COLLECTION"
        obj.instance_collection = source
        obj.location = position
        obj.rotation_euler.z = math.radians(yaw)
        obj.empty_display_size = 0.35


def import_layout(scene, slug):
    path = ROOT / "assets" / "maps" / "prototypes" / f"{slug}.map"
    collision = bpy.data.collections.new("Collision Reference")
    scene.collection.children.link(collision)
    collision.hide_render = True
    corners = [(x, y, z) for z in (-1, 1) for y in (-1, 1) for x in (-1, 1)]
    faces = [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4),
             (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]
    placements = {style: [] for style in INSTANCE_COLLECTIONS}
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        fields = line.split("#", 1)[0].split()
        if not fields:
            continue
        if fields[0] == "spawn":
            spawn = bpy.data.objects.new("Spawn", None)
            collision.objects.link(spawn)
            spawn.location = blender_position(*map(float, fields[1:4]))
            spawn.empty_display_type = "ARROWS"
        if fields[0] == "bounds":
            hx, hy, hz = map(float, fields[1:4])
            bounds = bpy.data.objects.new("Playable Bounds", None)
            collision.objects.link(bounds)
            bounds.empty_display_type = "CUBE"
            bounds.empty_display_size = 1
            bounds.scale = (hx, hz, hy)
        if fields[0] == "prop":
            placements["prop"].append((blender_position(*map(float, fields[1:4])), 0.0))
        if fields[0] == "model":
            yaw = float(fields[5]) if len(fields) == 6 else 0.0
            placements[fields[1]].append((blender_position(*map(float, fields[2:5])), yaw))
        if fields[0] != "box" or fields[-1] not in {"1", "true", "solid"}:
            continue
        name, kind = fields[1:3]
        x, y, z, hx, hy, hz, red, green, blue = map(float, fields[3:12])
        mesh = bpy.data.meshes.new(f"Collision.{name}")
        mesh.from_pydata([(a * hx, b * hz, c * hy) for a, b, c in corners], [], faces)
        proxy = bpy.data.objects.new(mesh.name, mesh)
        collision.objects.link(proxy)
        proxy.location = blender_position(x, y, z)
        proxy.display_type = "WIRE"
        proxy.show_in_front = True
        proxy.color = (red, green, blue, 1)
        proxy["kind"] = kind
    collision.hide_viewport = True
    for style, positions in placements.items():
        if positions:
            import_instances(scene, slug, style, positions)


def point_at(obj, target):
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()


def preview_rig(scene, slug, width, samples):
    rig = bpy.data.collections.new("Preview")
    scene.collection.children.link(rig)
    lower, upper = geometry_bounds(scene)
    center = (lower + upper) * 0.5
    extent = upper - lower
    span = max(extent)
    camera = bpy.data.objects.new("Map Overview", bpy.data.cameras.new("Map Overview"))
    rig.objects.link(camera)
    camera.location = center + MAPS[slug][1].normalized() * span * 1.9
    point_at(camera, center)
    camera.data.type = "ORTHO"
    camera.data.clip_end = span * 5
    scene.camera = camera

    scene.render.resolution_x = width
    scene.render.resolution_y = round(width * 0.70)
    scene.render.resolution_percentage = 100
    orientation = camera.rotation_euler.to_quaternion()
    world_to_frame = orientation.inverted().to_matrix().to_4x4()
    world_to_frame.translation = -(orientation.inverted() @ center)
    frame_x, frame_y = [], []
    for layer in LAYERS:
        for obj in scene.collection.children[layer].all_objects:
            if obj.type != "MESH":
                continue
            transform = world_to_frame @ obj.matrix_world
            for vertex in obj.data.vertices:
                p = transform @ vertex.co
                frame_x.append(p.x)
                frame_y.append(p.y)
    min_x, max_x = min(frame_x), max(frame_x)
    min_y, max_y = min(frame_y), max(frame_y)
    camera.location += orientation @ Vector(((min_x + max_x) / 2, (min_y + max_y) / 2, 0))
    aspect = scene.render.resolution_x / scene.render.resolution_y
    camera.data.ortho_scale = max(max_x - min_x, (max_y - min_y) * aspect) * 1.10

    world = bpy.data.worlds.new("Map Preview Studio")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.29, 0.36, 0.47, 1)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.45
    scene.world = world
    key_store = bpy.data.lights.new("Key", "SUN")
    key_store.energy = 2.4
    key_store.color = (1.0, 0.89, 0.74)
    key_store.angle = 0.22
    key = bpy.data.objects.new("Key", key_store)
    rig.objects.link(key)
    key.location = center + Vector((-0.55, -0.7, 1.2)) * span
    point_at(key, center)
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "AgX"
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"


def setup_map(slug, width, samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.name = MAPS[slug][0]
    scene["nemisis_map"] = slug
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    for layer in LAYERS:
        collection = bpy.data.collections.new(layer)
        scene.collection.children.link(collection)
        import_glb(asset_path(slug, layer), collection)
    import_layout(scene, slug)
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.active_layer_collection = bpy.context.view_layer.layer_collection.children["core"]
    preview_rig(scene, slug, width, samples)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                area.spaces.active.region_3d.view_perspective = "CAMERA"
                area.spaces.active.shading.color_type = "MATERIAL"
    return scene


def stage_exports(scene, slug, directory):
    directory = directory.resolve()
    cooked = (ROOT / "assets" / "generated" / "lore_maps").resolve()
    if directory == cooked:
        raise ValueError(f"Choose a review directory away from cooked game assets: {cooked}")
    files = [directory / f"map_{slug}_{layer}.glb" for layer in LAYERS]
    existing = [path for path in files if path.exists()]
    if existing:
        raise FileExistsError(f"Choose a fresh staging directory: {existing}")
    collections = [scene.collection.children.get(layer) for layer in LAYERS]
    for layer, collection in zip(LAYERS, collections):
        if collection is None or not any(obj.type == "MESH" for obj in collection.all_objects):
            raise RuntimeError(f"Missing mesh collection: {layer}")
    directory.mkdir(parents=True, exist_ok=True)

    with TemporaryDirectory(dir=directory) as staging:
        temporary_files = [Path(staging) / path.name for path in files]
        for collection, path in zip(collections, temporary_files):
            bpy.ops.object.select_all(action="DESELECT")
            for obj in collection.all_objects:
                if obj.type in {"MESH", "EMPTY"}:
                    obj.select_set(True)
            status = bpy.ops.export_scene.gltf(
                filepath=str(path),
                export_format="GLB",
                use_selection=True,
                export_yup=True,
                export_apply=True,
                export_tangents=True,
            )
            if "FINISHED" not in status or not path.is_file():
                raise RuntimeError(f"Export failed: {path.name}")
        for temporary, path in zip(temporary_files, files):
            temporary.rename(path)
            print(f"Staged {path}")


def set_interior_camera(scene, eye, look):
    scene.camera.data.type = "PERSP"
    scene.camera.data.lens = 22.0
    scene.camera.location = blender_position(*eye)
    subject = blender_position(*look)
    point_at(scene.camera, subject)
    lighting = bpy.data.lights.new("Interior Fill", "AREA")
    lighting.energy = 850
    lighting.size = 2
    fill = bpy.data.objects.new("Interior Fill", lighting)
    scene.collection.children["Preview"].objects.link(fill)
    fill.location = scene.camera.location + Vector((0, 0, 0.6))
    point_at(fill, subject)


def configure_optix(scene):
    preferences = bpy.context.preferences.addons["cycles"].preferences
    preferences.compute_device_type = "OPTIX"
    preferences.refresh_devices()
    if not any(device.type == "OPTIX" for device in preferences.devices):
        raise RuntimeError("Cycles OptiX device unavailable")
    for device in preferences.devices:
        device.use = device.type == "OPTIX"
    scene.cycles.device = "GPU"


def render_scene(scene, path):
    path = path.resolve()
    if path.suffix.lower() != ".png":
        raise ValueError(f"Render output must be a PNG path: {path}")
    path.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(path)
    status = bpy.ops.render.render(write_still=True)
    if "FINISHED" not in status or not path.is_file():
        raise RuntimeError(f"Render failed: {path}")


def main():
    args = arguments()
    if args.edited_blend:
        bpy.ops.wm.open_mainfile(filepath=str(args.edited_blend.resolve()))
        scene = bpy.context.scene
        if scene.get("nemisis_map") != args.map:
            raise ValueError(f"The .blend source does not belong to map '{args.map}'")
    else:
        scene = setup_map(args.map, args.width, args.samples)
    if args.eye:
        set_interior_camera(scene, args.eye, args.look)
    if args.threads:
        scene.render.threads_mode = "FIXED"
        scene.render.threads = args.threads
    if args.device == "optix":
        configure_optix(scene)
    if args.save_blend:
        path = args.save_blend.resolve()
        if path.exists():
            raise FileExistsError(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(path))
    if args.export_dir:
        stage_exports(scene, args.map, args.export_dir)
    if args.render:
        render_scene(scene, args.render)


if __name__ == "__main__":
    main()
