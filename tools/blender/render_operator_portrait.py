"""Render the production field operator for the player profile, using Blender in background mode."""
import sys
from pathlib import Path
import bpy
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from render_armory_portraits import ROOT, area_light

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(ROOT / "assets/generated/studio/chr_a1_field_observer_01.glb"))
scene=bpy.context.scene
visor=[]
for obj in scene.objects:
    if obj.type!="MESH" or not obj.material_slots:
        continue
    for polygon in obj.data.polygons:
        material=obj.material_slots[polygon.material_index].material
        if material and ("proxy" in material.name or "guide" in material.name):
            obj.hide_render=True
        if material and "visor" in material.name:
            visor.append(obj.matrix_world @ polygon.center)
if not visor:
    raise RuntimeError("The operator visor is missing")
center=sum(visor,Vector())/len(visor)
forward=Vector((center.x,center.y,0)).normalized()
up=Vector((0,0,1))
side=forward.cross(up)
target=center-forward*.095-up*.13
eye=(forward+.65*side+.15*up).normalized()
camera=bpy.data.cameras.new("Portrait")
camera.type="ORTHO"
camera.ortho_scale=.63
view=bpy.data.objects.new("Camera",camera)
scene.collection.objects.link(view)
view.location=target+eye*2
view.rotation_euler=(-eye).to_track_quat("-Z","Y").to_euler()
scene.camera=view
scene.world=bpy.data.worlds.new("Soft booth")
scene.world.color=(.15,.18,.23)
area_light(scene,"Ivory softbox",target,forward-side+up,.75,45,1.3,(.88,.89,1))
area_light(scene,"Violet edge",target,-forward+side+up,.75,85,.82,(.55,.25,1))
scene.render.engine="CYCLES"
scene.cycles.device="CPU"
scene.cycles.samples=24
scene.cycles.use_denoising=True
scene.render.film_transparent=True
scene.render.resolution_x=scene.render.resolution_y=320
scene.render.resolution_percentage=100
scene.render.image_settings.file_format="TARGA_RAW"
scene.render.image_settings.color_mode="RGBA"
scene.render.filepath=str(ROOT/"assets/ui/field_operator.tga")
bpy.ops.render.render(write_still=True)
