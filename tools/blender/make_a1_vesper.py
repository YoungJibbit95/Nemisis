"""Author and cook the original Vesper induction prop for the A1 showroom."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / "tools/blender/make_nysa_sample_vault.py").is_file())
sys.path.insert(0, str(ROOT / "tools/blender"))
sys.path.insert(0, str(ROOT / "tools/assets"))
from make_nysa_sample_vault import Model
from static_prop_lods import attach, encode, generate, open_glb

ASSET = "wpn_a1_modern_rifle_01"
SOURCE = Path("assets/source/blender/weapons") / (ASSET + ".blend")
EXPORT = Path("assets/export/gltf/weapons") / (ASSET + ".glb")


def rim(m, name, outer, inner, front, back, finish, bevel):
    count = len(outer)
    assert count == len(inner)
    vertices = [(x,d,z) for d in (front,back) for contour in (outer,inner) for x,z in contour]
    faces = []
    for i in range(count):
        j = (i+1) % count
        for a,b in ((0,count),(count,3*count),(3*count,2*count),(2*count,0)):
            faces.append((a+i,a+j,b+j,b+i))
    m.mesh(name,vertices,faces,finish,bevel)


def build(m):
    m.finish.name = "Vesper | field ceramic, overmould and printed trim"
    m.collection.name = "01 | Cast spine"
    profile = [(-.19,.12),(-.14,.096),(.345,.096),(.456,.153),(.485,.222),
               (.32,.284),(.06,.28),(-.08,.24),(-.19,.202)]
    m.extrusion("Cast floating spine",profile,-.071,.071,"charcoal",.009)
    jacket = [(-.142,.17),(-.046,.138),(.261,.137),(.358,.176),(.384,.225),
              (.318,.256),(.045,.259),(-.102,.22)]
    outer = [(-.322,.116),(-.272,.084),(-.097,.093),(.008,.152),(-.025,.218),
             (-.249,.264),(-.317,.243)]
    inner = [(-.277,.136),(-.254,.126),(-.116,.13),(-.066,.16),(-.089,.185),
             (-.248,.214),(-.278,.20)]
    rim(m,"Suspended shoulder yoke",outer,inner,-.053,.053,"petrol",.008)
    m.extrusion("Elastomer heel",[(-.331,.106),(-.312,.102),(-.296,.118),(-.296,.237),
                (-.313,.25),(-.332,.24)],-.067,.067,"rubber",.006)
    for z in (.135,.157,.18,.203,.225):
        m.panel("Heel pressure rib",-.326,z,.019,.010,(-.071,.071),"charcoal",.003,.002)
    m.part("02 | Ceramic field loop")
    outer=[(.335,.112),(.444,.070),(.933,.093),(1.087,.128),(1.120,.163),
           (1.042,.228),(.775,.329),(.443,.326),(.333,.250)]
    inner=[(.394,.163),(.465,.124),(.918,.143),(1.015,.151),(1.039,.167),
           (.985,.195),(.754,.274),(.467,.277),(.393,.225)]
    rim(m,"Isolation loop carrier",outer,inner,-.048,.048,"charcoal",.005)
    m.rod("Flux horizon",(.375,0,.183),(1.083,0,.169),.019,"glass",20,.002)
    m.rod("Visible refractor",(.413,-.017,.185),(1.014,-.017,.173),.006,"ice",12,.001)
    m.rod("Paired refractor",(.413,.017,.185),(1.014,.017,.173),.006,"ice",12,.001)
    for i in range(7):
        x=.479+i*.073
        rad=.023 if i%2 else .028
        m.rod("Suspended induction collar",(x,0,.181-(x-.45)*.020),
              (x+.019,0,.181-(x-.45)*.020),rad,"amber",14,.002)
    m.part("03 | Paired field shells")
    for sign in (-1,1):
        def skin(name,outline,a,b,finish,bevel=.003):
            m.extrusion(name,outline,*sorted((sign*a,sign*b)),finish,bevel)
        skin("Service fairing",jacket,.068,.087,"shell",.005)
        skin("Field spine flash",[(-.14,.16),(.00,.120),(.25,.120),(.30,.132),(.00,.139)],
             .069,.078,"amber",.0015)
        skin("Cartridge boss",[(.319,.155),(.363,.169),(.409,.215),(.394,.259),
             (.354,.261),(.303,.204)],.073,.091,"petrol",.003)
        skin("Induction jaw upper",[(.358,.245),(.44,.306),(.775,.310),
            (1.044,.214),(1.107,.178),(1.080,.215),(.783,.334),(.437,.336),(.351,.277)],
            .046,.065,"shell",.004)
        skin("Induction jaw lower",[(.36,.126),(.447,.084),(.927,.106),(1.084,.140),
            (1.108,.161),(1.091,.136),(.932,.087),(.446,.062),(.350,.100)],
            .045,.06,"petrol",.003)
        for i in range(4):
            x=.471+i*.061
            skin("Arc heat pane",[(x,.286),(x+.027,.285),(x+.049,.321),(x+.019,.321)],
                 .062,.069,"alloy",.0015)
        for i in range(4):
            x=.785+i*.052
            z=.313-i*.020
            skin("Graphite seam",[(x,z-.012),(x+.010,z-.015),(x+.018,z+.003),(x+.009,z+.006)],
                 .064,.067,"charcoal",.001)
        skin("Luminous end index",[(1.052,.153),(1.074,.150),(1.106,.167),(1.079,.177)],
             .059,.066,"ice",.002)
        for x,z in [(-.112,.190),(.321,.222),(.425,.30),(1.026,.202),(.445,.100)]:
            m.rod("Captive ceramic pin",(x,sign*.062,z),(x,sign*(.089 if x<.35 else .069),z),
                  .0065,"alloy",10,.001)
        for i in range(3):
            x=.039+i*.022
            skin("Cheek emboss",[(x,.224),(x+.009,.223),(x+.022,.249),(x+.013,.249)],
                 .087,.089,"petrol",.001)
        facing="front" if sign<0 else "rear"
        m.print_face("header",.162,.196,.247,.054,sign*.0877,facing)
    m.part("04 | Carry loop and phase cell")
    m.extrusion("Palm swell",[(-.058,-.196),(-.035,-.211),(.028,-.196),(.055,.098),
             (.014,.147),(-.055,.123),(-.035,.045)],-.042,.042,"rubber",.008)
    m.extrusion("Cell spine",[(.136,.081),(.146,-.087),(.203,-.189),(.282,-.161),
             (.255,.096)],-.052,.052,"charcoal",.006)
    for side in (-1,1):
        depth=sorted((side*.053,side*.065))
        m.extrusion("Cobalt phase reservoir",[(.157,.062),(.168,-.075),(.206,-.152),
            (.258,-.127),(.241,.069)],*depth,"petrol",.004)
        for i in range(4):
            z=-.061+i*.031
            m.panel("Phase indicator",.204,z,.045,.011,tuple(sorted((side*.065,side*.068))),
                    "ice" if i<3 else "rubber",.003,.001)
        for i in range(4):
            z=-.148+i*.036
            m.panel("Grip overmould band",-.006,z,.069,.009,tuple(sorted((side*.042,side*.046))),
                    "charcoal",.003,.001)
    m.extrusion("Recovery shoe",[(.188,-.172),(.195,-.207),(.282,-.175),(.289,-.147),
                (.265,-.138)],-.065,.065,"amber",.004)
    # Raised, open handle forms an unmistakable bridge over the charge body.
    rim(m,"Telemetry bridge",[(.02,.255),(.068,.247),(.430,.263),(.515,.302),
           (.425,.374),(.092,.392),(.004,.331)],
        [(.067,.274),(.093,.272),(.408,.285),(.453,.306),
           (.404,.342),(.108,.357),(.041,.324)],-.030,.030,"petrol",.004)
    m.panel("Telemetry screen",.216,.365,.192,.022,(-.034,-.029),"charcoal",.006,.002)
    for i in range(8):
        m.panel("Status pips",.137+i*.021,.365,.012,.009,(-.036,-.033),
                "amber" if i==6 else "ice",.002,.001)
    for obj in m.objects:
        obj.data.transform(Matrix.Rotation(-math.pi/2,4,"Z"))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--textures",type=Path)
    parser.add_argument("--source-blend",type=Path)
    parser.add_argument("--output-root",type=Path,required=True)
    parser.add_argument("--recipe",type=Path)
    parser.add_argument("--generate-with",type=Path,help="Generate this prop's source-bound index recipe with meshoptimizer")
    params=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    if params.generate_with and not params.recipe:
        parser.error("--generate-with requires an output --recipe")
    source=params.output_root.resolve()/SOURCE
    output=params.output_root.resolve()/EXPORT
    source.parent.mkdir(parents=True,exist_ok=True)
    output.parent.mkdir(parents=True,exist_ok=True)
    if params.source_blend:
        bpy.ops.wm.open_mainfile(filepath=str(params.source_blend.resolve()))
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        bpy.context.scene.unit_settings.system="METRIC"
        model=Model(params.textures.resolve())
        build(model)
        for n in model.finish.node_tree.nodes:
            if n.type=="TEX_IMAGE": n.image.name="Vesper_"+n.label
        anchors=json.loads((HERE/"a1_vesper_anchors.json").read_text())
        # Keep the original prototype's exact glTF transform hierarchy in the
        # editable source and in the cook, independent of render batching.
        bpy.context.scene["semantic_nodes"]=json.dumps(anchors,separators=(",",":"))
        refs=bpy.data.collections.new("05 | Original attachment references")
        bpy.context.scene.collection.children.link(refs)
        root=bpy.data.objects.new(ASSET,None)
        refs.objects.link(root)
        root.rotation_euler.z=math.pi
        for a in anchors[:-1]:
            obj=bpy.data.objects.new(a["name"],None)
            refs.objects.link(obj)
            obj.parent=root
            x,y,z=a.get("translation",[0,0,0])
            obj.location=(x,-z,y)
            obj.empty_display_size=.015
        bpy.ops.wm.save_as_mainfile(filepath=str(source),compress=True)
    cook_loaded_scene(params.output_root, params.recipe, params.generate_with)


def cook_loaded_scene(output_root, recipe, library=None, *, source_path=SOURCE, export_path=EXPORT, asset_id=ASSET,
                      generator="tools/blender/make_a1_vesper.py", target_dimensions=(.19,1.45,.60)):
    source=output_root.resolve()/source_path
    output=output_root.resolve()/export_path
    source.parent.mkdir(parents=True,exist_ok=True)
    output.parent.mkdir(parents=True,exist_ok=True)
    loaded_source=Path(bpy.data.filepath).resolve(strict=True)
    if loaded_source!=source:
        shutil.copy2(loaded_source,source)
    anchors=json.loads(bpy.context.scene["semantic_nodes"])
    root=bpy.data.objects[ASSET]
    for reference in anchors[:-1]:
        obj=bpy.data.objects[reference["name"]]
        x,y,z=reference.get("translation",[0,0,0])
        if obj.parent != root or max(abs(a-b) for a,b in zip(obj.location,(x,-z,y))) > 1e-6:
            raise ValueError("Attachment reference moved: "+obj.name)
    objects=sorted((o for o in bpy.context.scene.objects if o.type=="MESH"),key=lambda o:o.name)
    bpy.ops.object.select_all(action="DESELECT")
    graph=bpy.context.evaluated_depsgraph_get()
    for obj in objects:
        mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(graph),preserve_all_data_layers=True,depsgraph=graph)
        obj.modifiers.clear()
        obj.data=mesh
        obj.select_set(True)
    bpy.context.view_layer.objects.active=bpy.data.objects["Cast floating spine"]
    bpy.ops.object.join()
    batch=bpy.context.object
    batch.name=asset_id+"_lod0"
    batch.data.name="Vesper ceramic field assembly"
    tri=batch.modifiers.new("Portable triangle batch","TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=tri.name)
    for uv in batch.data.uv_layers.active.data:
        uv.uv=tuple(round(f*65536)/65536 for f in uv.uv)
    with TemporaryDirectory(dir=output.parent) as tmp:
        near=Path(tmp)/"near.glb"
        bpy.ops.export_scene.gltf(filepath=str(near),export_format="GLB",use_selection=True,
            export_yup=True,export_texcoords=True,export_normals=True,export_tangents=True,
            export_animations=False,export_cameras=False,export_lights=False)
        doc,binary=open_glb(near)
        assert len(doc["nodes"])==1
        doc["nodes"]=anchors+doc["nodes"]
        doc["scenes"][doc.get("scene",0)]["nodes"]=[len(anchors)-1,len(anchors)]
        near.write_bytes(encode(doc,binary))
        if library:
            # Preserve the negative spaces of the ceramic loop and carrying yoke.
            generate(near, recipe, library, levels=((.50,.002),(.34,.003)))
        levels=attach(near,output,recipe) if recipe else None
        if not levels: near.replace(output)
    dims=list(batch.dimensions)
    meta=dict(id=asset_id,category="weapon",source=source_path.as_posix(),export=export_path.as_posix(),
        scale_meters=True,runtime_up_axis="Y",gameplay_forward_axis="+Z",blender_up_axis="+Z",blender_forward_axis="-Y",
        dimensions_m=dims,target_dimensions_m=list(target_dimensions),origin="Right-hand attachment at world origin.",
        collision="none",sockets=[a["name"] for a in anchors if a["name"].startswith("socket_")],
        lods=[batch.name],license="original_project_asset",external_assets=False,
        generated_by=generator,bytes=output.stat().st_size,
        stats={"editable_parts":len(objects),"triangles_estimate":len(batch.data.polygons),"material_batches":1})
    if levels: meta["index_lods"]={"near_triangles":len(batch.data.polygons),"medium_triangles":levels[0],
                                  "far_triangles":levels[1]}
    output.with_suffix(".metadata.json").write_text(json.dumps(meta,indent=2)+"\n")
    print("Vesper", len(objects),"parts",hashlib.sha256(output.read_bytes()).hexdigest())
    return meta

if __name__=="__main__":
    main()
