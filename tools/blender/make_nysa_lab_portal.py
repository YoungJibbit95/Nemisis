"""Author the floor-pivot, outward-facing Nysa sample-lab air curtain."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import tempfile

import bpy

ROOT = next(path for path in Path(__file__).resolve().parents
            if (path / "tools/blender/make_nysa_sample_vault.py").is_file())
sys.path.insert(0, str(ROOT / "tools/blender"))
sys.path.insert(0, str(ROOT / "tools/assets"))
from make_nysa_sample_vault import Model
from static_prop_lods import attach

ASSET = "env_nysa_lab_portal_01"
SOURCE = Path("assets/source/blender/environments") / (ASSET + ".blend")
EXPORT = Path("assets/generated/studio") / (ASSET + ".glb")


def build(m):
    # Blender -Y becomes runtime +Z. Depth increases out of the existing wall.
    m.finish.name = "Nysa | pressure-rated architectural trim"
    m.collection.name = "01 | Receiver and thermal break"
    for side in (-1, 1):
        m.panel("Jamb receiver", side * 2.345, 1.79, .69, 3.58, (-.312,-.19), "charcoal",.028,.008)
        m.panel("Aperture lip", side * 2.045, 1.54, .083, 3.08, (-.373,-.295),"rubber",.018,.007)
        m.panel("Inner edge guard",side*2.087,1.55,.044,3.05,(-.382,-.304),"alloy",.012,.005)
    m.panel("Overhead receiver",0,3.43,5.38,.86,(-.326,-.19),"charcoal",.068,.012)
    m.panel("Lintel isolation gasket",0,3.058,4.19,.112,(-.377,-.304),"rubber",.022,.007)

    for side, label in [(-1,"Filter return"), (1,"Access station")]:
        m.part(label)

        def prism(name, profile, depths, paint, bevel=.008):
            coords = [(side*x, z) for x,z in profile]
            return m.extrusion(name,coords,*depths,paint,bevel)

        profile = [(2.11,.29),(2.57,.29),(2.66,.51),(2.66,2.75),
                   (2.57,3.04),(2.28,3.22),(2.11,3.09)]
        prism("Pressure jacket",profile,(-.358,-.287),"petrol",.016)
        prism("Upper shoulder casting",[(2.11,2.41),(2.49,2.41),(2.62,2.54),(2.62,2.94),
              (2.53,3.20),(2.32,3.37),(2.11,3.13)],(-.382,-.331),"shell",.013)
        prism("Satin kick plate",[(2.10,.05),(2.57,.05),(2.66,.13),(2.66,.73),
              (2.49,.88),(2.10,.79)],(-.381,-.287),"alloy",.017)
        prism("Moulded boot",[(2.11,.04),(2.62,.04),(2.68,.12),(2.68,.32),
              (2.52,.42),(2.11,.37)],(-.397,-.318),"charcoal",.014)
        prism("Painted boot reflector",[(2.12,.47),(2.60,.56),(2.60,.63),(2.12,.54)],
              (-.393,-.379),"amber",.003)
        m.panel("Vertical stainless drip rail",side*2.632,1.7,.032,1.71,(-.378,-.342),
                "alloy",.008,.004)
        m.panel("Jamb guide bezel",side*2.175,2.76,.066,.49,(-.394,-.376),"charcoal",.023,.006)
        m.panel("Opal guide lens",side*2.175,2.76,.041,.448,(-.399,-.389),"ice",.015,.004)
        for z in (.16,.73,2.52,3.05):
            m.rod("Captive screw", (side*2.45,-.382,z),(side*2.45,-.390,z),.015,"alloy",8,.001)
    m.part("02 | Extract manifold")
    m.panel("Filter service bed",-2.377,1.58,.43,1.30,(-.375,-.331),"rubber",.065,.012)
    m.panel("Intake cartridge",-2.377,1.64,.366,1.05,(-.392,-.367),"shell",.044,.009)
    m.panel("Return intake well",-2.377,1.69,.272,.66,(-.399,-.386),"charcoal",.030,.005)
    for i in range(10):
        z=1.418+i*.06
        m.panel("Inset filter louver",-2.377,z,.218,.023,(-.411,-.397),"alloy",.007,.003)
    m.print_face("service",-2.377,1.233,.285,.060,-.393)
    m.panel("Maintenance release",-2.377,.982,.249,.055,(-.401,-.364),"amber",.010,.005)
    m.part("03 | Clean-side reader")
    m.panel("Terminal well",2.377,1.67,.444,1.07,(-.381,-.330),"charcoal",.067,.015)
    m.panel("Reader cowl",2.377,1.77,.393,.774,(-.406,-.364),"shell",.052,.013)
    m.panel("Reader thermal glass",2.377,1.86,.343,.311,(-.414,-.392),"rubber",.020,.005)
    m.print_face("display",2.377,1.868,.307,.161,-.415)
    m.panel("Badge target",2.378,1.583,.223,.121,(-.414,-.396),"petrol",.017,.005)
    for i in range(3):
        m.panel("Induction bars",2.325+i*.048,1.584,.019,.036+i*.016,
                (-.418,-.411),"ice",.006,.001)
    m.panel("Impact rail",2.377,1.215,.369,.077,(-.415,-.365),"amber",.021,.008)
    m.part("04 | Overhead air curtain")
    for side in (-1,1):
        profile = [(1.86,3.03),(2.59,3.03),(2.70,3.16),(2.70,3.66),
                   (2.49,3.86),(1.71,3.86),(1.58,3.69)]
        m.extrusion("Shoulder cowling",[(side*x,z) for x,z in profile],
                    -.376,-.290,"shell",.019)
        m.panel("End cap seam",side*2.654,3.39,.046,.39,(-.393,-.347),"charcoal",.013,.004)
        for i in range(3):
            x=side*(2.09+.137*i)
            m.extrusion("Stamped shoulder rib",[(x-.029,3.28),(x+.020,3.28),
                (x+.107,3.54),(x+.056,3.54)],-.386,-.371,"petrol",.007)
    m.panel("Header cap",0,3.808,4.71,.144,(-.381,-.276),"petrol",.054,.012)
    m.panel("Air curtain throat",0,3.101,4.372,.17,(-.384,-.305),"charcoal",.038,.007)
    for i in range(32):
        m.panel("Air knife outlet guide",-2.019+i*.1303,3.103,.039,.087,
                (-.397,-.372),"alloy",.010,.003)
    m.panel("Wayfinding chassis",0,3.467,4.08,.543,(-.389,-.319),"petrol",.10,.016)
    m.panel("Enamel sign inset",.055,3.49,2.46,.378,(-.398,-.379),"charcoal",.032,.005)
    m.print_face("header",.052,3.489,2.30,.343,-.399)
    m.panel("Wing designation plate",-1.567,3.488,.563,.368,(-.402,-.38),"shell",.034,.005)
    m.print_face("side",-1.568,3.488,.481,.224,-.403)
    m.panel("Service contractor plate",1.607,3.493,.499,.347,(-.399,-.38),"shell",.028,.005)
    m.print_face("badge",1.607,3.493,.464,.157,-.400)
    m.panel("Air service stripe",0,3.201,3.88,.042,(-.395,-.367),"amber",.013,.003)
    for x in (-2.24,2.24):
        m.panel("Guide lamp housing",x,3.681,.573,.117,(-.394,-.351),"charcoal",.041,.008)
        m.panel("Diffuser",x,3.681,.507,.061,(-.405,-.382),"ice",.023,.005)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--textures", type=Path, help="Atlas directory for a fresh authored scene")
    parser.add_argument("--source-blend", type=Path, help="Cook an existing editable scene, including artist edits")
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--near-only", action="store_true")
    parser.add_argument("--recipe", type=Path)
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    root=args.output_root.resolve()
    source, export = root/SOURCE, root/EXPORT
    source.parent.mkdir(parents=True, exist_ok=True)
    export.parent.mkdir(parents=True, exist_ok=True)
    if args.source_blend:
        bpy.ops.wm.open_mainfile(filepath=str(args.source_blend.resolve()))
        objects=[obj for obj in bpy.context.scene.objects if obj.type=="MESH"]
    else:
        if not args.textures:
            parser.error("--textures is required to create a new editable scene")
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.scene.unit_settings.system = "METRIC"
        bpy.context.preferences.filepaths.save_version = 0
        model = Model(args.textures.resolve())
        build(model)
        for node in model.finish.node_tree.nodes:
            if node.type == "TEX_IMAGE":
                node.image.name = "Nysa_Architectural_" + node.label
        objects=model.objects
        bpy.ops.wm.save_as_mainfile(filepath=str(source),compress=True)
    bpy.ops.object.select_all(action="DESELECT")
    graph=bpy.context.evaluated_depsgraph_get()
    for obj in objects:
        mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(graph),preserve_all_data_layers=True,depsgraph=graph)
        obj.modifiers.clear()
        obj.data=mesh
        obj.select_set(True)
    bpy.context.view_layer.objects.active=bpy.data.objects["Jamb receiver"]
    bpy.ops.object.join()
    batch=bpy.context.object
    batch.name=ASSET+"_lod0"
    batch.data.name=ASSET+"_surface"
    tri=batch.modifiers.new("Portable triangle batch","TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=tri.name)
    for uv in batch.data.uv_layers.active.data:
        uv.uv=tuple(round(value*65536)/65536 for value in uv.uv)
    with tempfile.TemporaryDirectory(dir=export.parent) as tmp:
        near=Path(tmp)/export.name
        bpy.ops.export_scene.gltf(filepath=str(near),export_format="GLB",use_selection=True,
            export_yup=True,export_texcoords=True,export_normals=True,export_tangents=True,
            export_animations=False,export_cameras=False,export_lights=False)
        triangles=[]
        if args.near_only:
            near.replace(export)
        else:
            triangles=attach(near,export,args.recipe or ROOT/SOURCE.with_suffix(".indices.zlib"))
    metadata=dict(id=ASSET,category="environment",source=SOURCE.as_posix(),export=EXPORT.as_posix(),
        scale_meters=True,runtime_up_axis="Y",gameplay_forward_axis="+Z",blender_up_axis="+Z",
        blender_forward_axis="-Y",origin="Floor threshold centre at existing wall centreline.",
        target_dimensions_m=[5.4,3.88,.23],dimensions_m=[5.4,3.88,.228],
        collision="Existing Nysa sample lab jamb and header. Clear 4 m wide by 3 m high aperture.",
        sockets=[],lods=[batch.name],license="original_project_asset",external_assets=False,
        generated_by="tools/blender/make_nysa_lab_portal.py",sha256=hashlib.sha256(export.read_bytes()).hexdigest())
    if triangles:
        metadata["index_lods"] = {
            "near_triangles": len(batch.data.polygons),
            "medium_triangles": triangles[0],
            "far_triangles": triangles[1],
            "selection": "NovaCore projected height, one 3.88 m instance",
        }
    export.with_suffix(".metadata.json").write_text(json.dumps(metadata,indent=2)+"\n",encoding="utf-8")
    print("Nysa portal",len(objects),"parts",metadata["sha256"])


if __name__=="__main__":
    main()
