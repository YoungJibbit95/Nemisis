"""Build or recook the original STRATA optical core-analysis workstation."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys
import tempfile

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/"tools/blender"))
sys.path.insert(0, str(ROOT/"tools/assets"))
from make_nysa_sample_vault import Model
from nysa_vault_surfaces import PANELS, SIZE
from static_prop_lods import attach

ASSET = "env_nysa_spectrometer_01"
SOURCE = Path("assets/source/blender/environments") / (ASSET + ".blend")
EXPORT = Path("assets/generated/studio") / (ASSET + ".glb")


def build(m):
    """All coordinates fit inside the existing 2.50 × .82 × 2.24 m stock proxy."""
    p, rod = m.panel, m.rod
    m.collection.name = "01 | Base, sealed drawers and work surface"
    m.finish.name = "STRATA | field enamel, optical glass and satin steel"
    p("Isolated chassis",0,.105,2.32,.21,(-.31,.35),"rubber",.055,.020)
    p("Skirting rail",0,.211,2.48,.18,(-.370,.379),"petrol",.050,.014)
    p("Cabinet casting",0,.544,2.42,.69,(-.285,.365),"charcoal",.052,.017)
    for i,(x,w) in enumerate(((-.69,.89),(.19,.79))):
        for j in range(2):
            z=.397+j*.298
            p("Sealed drawer bezel",x,z,w,.274,(-.357,-.276),"rubber",.025,.007)
            p("Ceramic drawer front",x,z,w-.025,.251,(-.374,-.338),"shell",.027,.011)
            p("Pull cutout",x+.12,z+.035,.383,.065,(-.380,-.370),"charcoal",.024,.003)
            for dx in (-.159,.159):
                rod("Handle ferrule",(x+.12+dx,-.369,z+.035),(x+.12+dx,-.389,z+.035),.016,"alloy",10,0)
            rod("Drawer pull",(x-.044,-.391,z+.035),(x+.284,-.391,z+.035),.015,"petrol",12,.002)
            if j==1: m.print_face("tray"+str(i+1),x-.17,z-.046,.36,.053,-.3748)
    p("Cabinet service door",.901,.547,.564,.565,(-.366,-.275),"petrol",.039,.012)
    p("Recessed exchanger",.90,.540,.443,.362,(-.376,-.358),"rubber",.02,.004)
    for i in range(8):
        p("Grille blade",.90,.398+i*.040,.370,.014,(-.392,-.366),"alloy",.005,.002)
    p("Spill tray overhang",0,.887,2.50,.125,(-.41,.39),"alloy",.032,.015)
    p("Antistatic worktop",0,.959,2.474,.050,(-.404,.383),"charcoal",.014,.007)
    p("Retaining lip",0,.993,2.391,.025,(-.404,-.380),"alloy",.007,.003)

    m.part("02 | Cowling, light bar and removable filter")
    p("Rear spine",0,1.571,2.38,1.147,(.266,.365),"charcoal",.060,.013)
    p("Splash liner",-.38,1.535,1.58,1.0,(.239,.282),"petrol",.070,.009)
    for side in (-1,1):
        # A hood is deeper above the field of view, then steps back at eye height.
        profile=[(-.355,.989),(.36,.989),(.36,2.134),(.24,2.209),
                 (-.321,2.18),(-.385,2.067),(-.332,1.954),(-.064,1.869),(.136,1.648),(.136,1.197),(-.204,1.120)]
        m.extrusion("Cast cheek and cantilever",profile,1.126,1.228,"shell",.019,"side",side)
        m.side("Lower service access",side,.02,.565,.626,.45,(1.201,1.225),"shell",.046,.009)
        m.side("Cheek datum stripe",side,.281,1.62,.028,.855,(1.225,1.232),"amber",.008,.002)
    p("Filter deck",0,2.140,2.47,.198,(-.342,.357),"petrol",.061,.020)
    p("Hood bumper",-.376,2.071,1.735,.202,(-.397,-.277),"shell",.059,.014)
    m.print_face("header",-.417,2.085,1.100,.183,-.398)
    p("Run light channel",-.375,1.962,1.611,.052,(-.344,-.196),"charcoal",.016,.004)
    p("Frosted examination strip",-.375,1.949,1.512,.023,(-.353,-.275),"ice",.008,.003)
    p("Filter pull-out",.871,2.079,.627,.175,(-.373,-.27),"charcoal",.033,.006)
    for i in range(10):
        p("Filter vent",.615+i*.058,2.085,.019,.096,(-.386,-.366),"alloy",.006,.003)
    p("Overhead exchanger",.015,2.221,1.979,.036,(-.217,.271),"charcoal",.015,.004)
    for i in range(7):
        y=-.177+i*.064
        p("Filter deck rib",.015,2.232,1.891,.015,(y,y+.018),"petrol",.006,.002)

    m.part("03 | Instrument rail, optical carriage and objective")
    # Dual linear bearings support a travelling objective. The open middle shows the specimen.
    for z in (1.678,1.784):
        rod("Precision guide rod",(-1.025,.154,z),(.470,.154,z),.023,"alloy",20,.002)
        for x in (-1.04,.458):
            p("Rail end clamp",x,z,.098,.097,(.130,.248),"charcoal",.021,.006)
    p("Drive carriage",-.385,1.747,.445,.251,(.07,.187),"charcoal",.043,.010)
    p("Objective cantilever",-.385,1.776,.301,.116,(-.202,.122),"shell",.031,.009)
    top=Vector((-.39,-.102,1.788))
    axis=Vector((.12,-.35,-1)).normalized()
    def objective(name,t0,t1,r,finish):
        rod(name,top+axis*t0,top+axis*t1,r,finish,28,min(.003,(t1-t0)*.2))
    for spec in (("Motor bearing",.005,.095,.120,"petrol"),("Servo shell",.08,.172,.137,"shell"),
                 ("Focus gear",.17,.205,.132,"charcoal"),("Objective barrel",.205,.280,.104,"alloy"),
                 ("Focus sleeve",.266,.306,.114,"amber"),("Optical shroud",.303,.360,.086,"charcoal"),
                 ("Lens gasket",.354,.373,.071,"alloy"),("Coated optic",.373,.377,.058,"glass")):
        objective(*spec)
    for i in range(4):
        x=-.742+i*.065
        p("Cable guide",x,1.856,.039,.102,(.116,.190),"charcoal",.012,.003)
    path=[(-.566,.100,1.782),(-.682,.071,1.871),(-.840,.073,1.904),(-.996,.086,1.866),(-1.055,.150,1.746)]
    for start,end in zip(path,path[1:]):
        rod("Carriage umbilical",start,end,.019,"rubber",10,.001)

    m.part("04 | Sample bed, cut mineral core and cartridge rack")
    p("Slide base",-.365,1.028,1.224,.080,(-.322,.206),"petrol",.032,.007)
    for y in (-.255,.093):
        rod("Sample axis rail",(-.916,y,1.081),(.201,y,1.081),.018,"alloy",16,.002)
    p("Travelling holder",-.365,1.107,.865,.050,(-.297,.142),"charcoal",.018,.004)
    for x in (-.726,-.022):
        m.extrusion("Core V saddle",[(x-.049,1.116),(x+.049,1.116),(x+.041,1.197),
                    (x-.040,1.197)],-.212,.062,"alloy",.005)
    core_sample(m)
    for x in (-.793,.072):
        rod("Chuck jaw",(x-.018,-.107,1.217),(x+.018,-.107,1.217),.107,"charcoal",18,.002)
        rod("Chuck reference collar",(x-.008,-.107,1.217),(x+.008,-.107,1.217),.109,"amber",18,.001)
    p("Return cartridge holder",-1.018,1.066,.198,.152,(-.256,.196),"shell",.022,.008)
    for i,y in enumerate((-.17,-.014,.143)):
        rod("Archive tube",(-1.019,y,1.103),(-1.019,y,1.276+i*.021),.046,"glass",16,.002)
        rod("Cartridge marker",(-1.019,y,1.218),(-1.019,y,1.248),.047,"shell",16,0)
        rod("Cartridge lid",(-1.019,y,1.267+i*.021),(-1.019,y,1.290+i*.021),.05,"amber",16,.001)

    m.part("05 | Touch display and service lines")
    m.extrusion("Console tower",[(.48,.988),(1.151,.988),(1.151,1.986),(1.080,2.06),
                (.565,2.06),(.466,1.958)],-.014,.300,"petrol",.018)
    p("Console glass surround",.806,1.714,.675,.523,(-.081,.009),"shell",.050,.010)
    p("Soft-key seal",.804,1.733,.588,.330,(-.091,-.071),"rubber",.018,.003)
    m.print_face("display",.804,1.736,.562,.258,-.092)
    for i in range(4):
        p("Physical console key",.587+i*.132,1.508,.090,.028,(-.096,-.077),
          "amber" if i==3 else "alloy",.009,.003)
    p("Unit identification",.806,1.262,.583,.249,(-.037,-.009),"shell",.022,.006)
    m.print_face("badge",.804,1.264,.535,.174,-.038)
    p("Rear equipment hatch",0,1.28,2.25,1.6,(.347,.386),"petrol",.068,.013)
    p("Rear instrument hatch",-.542,1.529,.905,.786,(.378,.397),"shell",.050,.006)
    m.print_face("tray3",-.543,1.678,.690,.110,.398,"rear")
    p("Rear return plenum",.535,1.535,.786,.740,(.379,.396),"charcoal",.047,.009)
    for i in range(9):
        p("Rear cooling louver",.535,1.264+i*.067,.653,.026,(.391,.410),"alloy",.008,.003)
    for x in (-.88,-.72,-.56):
        rod("Utility riser",(x,.387,.337),(x,.387,1.207),.018,"alloy",12,.001)
        for z in (.439,.966):
            rod("Pipe union",(x,.387,z),(x,.387,z+.047),.022,"charcoal",12,.001)
    for x in (-.99,.99):
        for z in (.57,1.93):
            rod("Service screw",(x,.381,z),(x,.403,z),.019,"alloy",8,.001)


def core_sample(m):
    n,segments=24,23
    vertices=[]
    for k in range(segments+1):
        x=-.752+.779*k/segments
        for j in range(n):
            a=math.tau*j/n
            rad=.082*(1+.023*math.sin(j*3.1+k*.7)+.021*math.cos(j*1.7+k*.45))
            vertices.append((x+.006*math.sin(a*2+k*.51),-.107+rad*math.cos(a),1.218+rad*math.sin(a)))
    faces=[tuple(range(n-1,-1,-1)),tuple(range(segments*n,(segments+1)*n))]
    faces.extend((k*n+j,k*n+(j+1)%n,(k+1)*n+(j+1)%n,(k+1)*n+j)
                 for k in range(segments) for j in range(n))
    obj=m.mesh("NYS-0047 | sediment core",vertices,faces,"alloy")
    uv=obj.data.uv_layers.active.data
    l,t,r,b=PANELS["service"]
    for poly in obj.data.polygons:
        ids=[obj.data.loops[i].vertex_index for i in poly.loop_indices]
        split=any(v%n==0 for v in ids) and any(v%n==n-1 for v in ids)
        for idx,v in zip(poly.loop_indices,ids):
            j=v%n
            if poly.index<2:
                u=.5+.43*math.cos(math.tau*j/n)
                a=.5+.43*math.sin(math.tau*j/n)
            else:
                u=(v//n)/segments
                a=1 if split and j==0 else j/n
            uv[idx].uv=((l+1+u*(r-l-2))/SIZE,1-(t+1+a*(b-t-2))/SIZE)
    for x in (-.661,-.079):
        m.rod("Specimen witness ring",(x-.004,-.107,1.218),(x+.004,-.107,1.218),.087,"shell",24,.001)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    source_group=parser.add_mutually_exclusive_group(required=True)
    source_group.add_argument("--source-blend",type=Path)
    source_group.add_argument("--textures",type=Path)
    parser.add_argument("--output-root",type=Path,required=True)
    parser.add_argument("--near-only",action="store_true")
    parser.add_argument("--recipe",type=Path)
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    root=args.output_root.resolve()
    source,export=root/SOURCE,root/EXPORT
    source.parent.mkdir(parents=True,exist_ok=True)
    export.parent.mkdir(parents=True,exist_ok=True)
    if args.source_blend:
        bpy.ops.wm.open_mainfile(filepath=str(args.source_blend.resolve()))
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.scene.unit_settings.system="METRIC"
        bpy.context.preferences.filepaths.save_version=0
        model=Model(args.textures.resolve())
        nodes,links=model.finish.node_tree.nodes,model.finish.node_tree.links
        bsdf=nodes.get("Principled BSDF")
        tx=nodes.new("ShaderNodeTexImage")
        tx.image=bpy.data.images.load(str(args.textures.resolve()/"field_emission.png"))
        tx.label="emission"
        tx.image.pack()
        links.new(tx.outputs["Color"],bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value=1
        for n in nodes:
            if n.type=="TEX_IMAGE": n.image.name="Strata_"+n.label
        build(model)
        bpy.ops.wm.save_as_mainfile(filepath=str(source),compress=True)
    objects=[obj for obj in bpy.context.scene.objects if obj.type=="MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    graph=bpy.context.evaluated_depsgraph_get()
    for obj in objects:
        mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(graph),preserve_all_data_layers=True,depsgraph=graph)
        obj.modifiers.clear()
        obj.data=mesh
        obj.select_set(True)
    bpy.context.view_layer.objects.active=bpy.data.objects["Isolated chassis"]
    bpy.ops.object.join()
    batch=bpy.context.object
    batch.name=ASSET+"_lod0"
    batch.data.name=ASSET+"_surface"
    tri=batch.modifiers.new("Triangulate for portable tangents","TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=tri.name)
    for item in batch.data.uv_layers.active.data:
        item.uv=tuple(round(v*65536)/65536 for v in item.uv)
    with tempfile.TemporaryDirectory(dir=export.parent) as tmp:
        near=Path(tmp)/export.name
        bpy.ops.export_scene.gltf(filepath=str(near),export_format="GLB",use_selection=True,
            export_yup=True,export_texcoords=True,export_normals=True,export_tangents=True,
            export_animations=False,export_cameras=False,export_lights=False)
        tiers=[]
        if args.near_only: near.replace(export)
        else: tiers=attach(near,export,args.recipe or ROOT/SOURCE.with_suffix(".indices.zlib"))
    meta=dict(id=ASSET,category="environment",source=SOURCE.as_posix(),export=EXPORT.as_posix(),
        scale_meters=True,runtime_up_axis="Y",gameplay_forward_axis="+Z",blender_up_axis="+Z",
        blender_forward_axis="-Y",origin="Floor centre of the existing Nysa northwest stock collider.",
        dimensions_m=[2.5,2.2395,.82],target_dimensions_m=[2.5,2.24,.82],snap_width_m=2.5,
        collision="Existing nw_sample_lab_stock 2.50 x 2.24 x 0.82 m cover.",license="original_project_asset",
        external_assets=False,sockets=[],lods=[batch.name],generated_by="tools/blender/make_nysa_spectrometer.py",
        sha256=hashlib.sha256(export.read_bytes()).hexdigest())
    if tiers:
        meta["index_lods"]=dict(near_triangles=len(batch.data.polygons),medium_triangles=tiers[0],
                                far_triangles=tiers[1],selection="NovaCore projected height at 2.24 m")
    export.with_suffix(".metadata.json").write_text(json.dumps(meta,indent=2)+"\n",encoding="utf-8")
    print("STRATA",len(objects),"editable components;",len(batch.data.polygons),"near triangles")


if __name__=="__main__":
    main()
