"""Build and cook Nysa's floor-centred sample-storage bay.

Pass --textures (from nysa_vault_surfaces.py) and optional --output-root after --.
The .blend retains separate editable components. The GLB batches their evaluated surfaces.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path
import sys
import tempfile

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nysa_vault_surfaces import PANELS, SIZE, swatch

ASSET = "env_nysa_sample_vault_01"
ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path("assets/source/blender/environments") / (ASSET + ".blend")
EXPORT = Path("assets/generated/studio") / (ASSET + ".glb")


def rect(x, z, width, height, cut):
    l, r = x - width / 2, x + width / 2
    b, t = z - height / 2, z + height / 2
    return [(l + cut, b), (r - cut, b), (r, b + cut), (r, t - cut),
            (r - cut, t), (l + cut, t), (l, t - cut), (l, b + cut)]


class Model:
    def __init__(self, texture_dir):
        self.objects = []
        self.finish = bpy.data.materials.new("Cryobank | printed alloy, enamel and seals")
        self.finish.use_nodes = True
        self.finish.use_backface_culling = True
        nodes, links = self.finish.node_tree.nodes, self.finish.node_tree.links
        bsdf = nodes.get("Principled BSDF")
        for kind in ("color", "orm", "normal"):
            image = bpy.data.images.load(str(texture_dir / f"nysa_vault_{kind}.png"))
            if kind != "color":
                image.colorspace_settings.name = "Non-Color"
            image.pack()
            tex = nodes.new("ShaderNodeTexImage")
            tex.image = image
            tex.label = kind
            if kind == "color":
                links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
            elif kind == "orm":
                split = nodes.new("ShaderNodeSeparateColor")
                links.new(tex.outputs["Color"], split.inputs["Color"])
                links.new(split.outputs["Green"], bsdf.inputs["Roughness"])
                links.new(split.outputs["Blue"], bsdf.inputs["Metallic"])
            else:
                mapping = nodes.new("ShaderNodeNormalMap")
                mapping.inputs["Strength"].default_value = 0.40
                links.new(tex.outputs["Color"], mapping.inputs["Color"])
                links.new(mapping.outputs["Normal"], bsdf.inputs["Normal"])
        self.part("Frame and shell")

    def part(self, name):
        self.collection = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(self.collection)

    def mesh(self, name, vertices, faces, finish, bevel=0, graphic=False):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], faces)
        mesh.update()
        if not graphic:
            bm = bmesh.new()
            bm.from_mesh(mesh)
            bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
            bm.to_mesh(mesh)
            bm.free()
        uv = mesh.uv_layers.new(name="VaultAtlas")
        left, top, right, bottom = PANELS[finish] if graphic else swatch(finish)
        for poly in mesh.polygons:
            axis = max(range(3), key=lambda i: abs(poly.normal[i]))
            h, v = ((1, 2), (0, 2), (0, 1))[axis]
            coords = [mesh.vertices[mesh.loops[i].vertex_index].co for i in poly.loop_indices]
            # Store each painted part within its own material patch. Collinear
            # bevel edges interpolate the atlas coordinates from adjacent faces.
            h0, h1 = min(p[h] for p in coords), max(p[h] for p in coords)
            v0, v1 = min(p[v] for p in coords), max(p[v] for p in coords)
            for li, pt in zip(poly.loop_indices, coords):
                u = (pt[h] - h0) / max(h1 - h0, 1e-9)
                t = (pt[v] - v0) / max(v1 - v0, 1e-9)
                uv.data[li].uv = ((left + u*(right-left)) / SIZE, 1-(bottom-t*(bottom-top)) / SIZE)
        mesh.materials.append(self.finish)
        obj = bpy.data.objects.new(name, mesh)
        self.collection.objects.link(obj)
        if bevel:
            mod = obj.modifiers.new("Manufactured edge radius", "BEVEL")
            mod.width, mod.segments = bevel, 3 if bevel > .018 else (2 if bevel > .005 else 1)
            mod.limit_method = "ANGLE"
            mod.harden_normals = True
            mod = obj.modifiers.new("Face-weighted highlights", "WEIGHTED_NORMAL")
            mod.keep_sharp = True
        self.objects.append(obj)
        return obj

    def extrusion(self, name, profile, front, back, finish, bevel=.008, plane="front", side=1):
        if front >= back:
            raise ValueError(f"Inverted profile depth for {name}")
        if plane == "front":
            vertices = [(x, d, z) for d in (front, back) for x, z in profile]
        else:
            vertices = [(side*d, x, z) for d in (front, back) for x, z in profile]
        count = len(profile)
        faces = [tuple(range(count)), tuple(reversed(range(count, count*2)))]
        faces.extend((i, (i+1) % count, count+(i+1) % count, count+i) for i in range(count))
        return self.mesh(name, vertices, faces, finish, bevel)

    def panel(self, name, x, z, w, h, depth, finish, cut=.02, bevel=.008):
        return self.extrusion(name, rect(x, z, w, h, min(cut, w/3, h/3)), *depth, finish, bevel)

    def side(self, name, side, y, z, w, h, depth, finish, cut=.02, bevel=.006):
        return self.extrusion(name, rect(y, z, w, h, min(cut, w/3, h/3)),
                              *depth, finish, bevel, "side", side)

    def rod(self, name, start, end, radius, finish, count=16, bevel=.002):
        a, b = Vector(start), Vector(end)
        direction = (b-a).normalized()
        u = direction.orthogonal().normalized()
        v = direction.cross(u)
        verts = [origin + radius * (u*math.cos(i*math.tau/count) + v*math.sin(i*math.tau/count))
                 for origin in (a, b) for i in range(count)]
        faces = [tuple(range(count)), tuple(reversed(range(count, count*2)))]
        faces.extend((i,(i+1)%count,count+(i+1)%count,count+i) for i in range(count))
        return self.mesh(name, verts, faces, finish, bevel)

    def print_face(self, panel, x, z, w, h, d, facing="front"):
        l, r, b, t = x-w/2, x+w/2, z-h/2, z+h/2
        if facing == "front":
            pts = [(l,d,b),(r,d,b),(r,d,t),(l,d,t)]
        elif facing == "rear":
            pts = [(r,d,b),(l,d,b),(l,d,t),(r,d,t)]
        else:
            pts = [(d,l,b),(d,r,b),(d,r,t),(d,l,t)]
        obj = self.mesh("Print | " + panel, pts, [(0,1,2,3)], panel, graphic=True)
        if facing == "rear":
            uv = obj.data.uv_layers.active
            left, _, right, _ = PANELS[panel]
            for loop in uv.data:
                loop.uv.x = (left+right)/SIZE - loop.uv.x

    def build(self):
        self.panel("Isolated plinth", 0, .089, 1.67, .178, (-.389,.41), "rubber", .06, .013)
        self.panel("Chassis skid", 0, .191, 1.90, .142, (-.442,.454), "charcoal", .045, .012)
        body = [(-.86,.22),(.86,.22),(.928,.30),(.928,2.24),(.80,2.42),
                (.66,2.453),(-.69,2.453),(-.84,2.40),(-.928,2.26),(-.928,.32)]
        self.extrusion("Pressure casing", body, -.325,.440, "petrol", .026)
        self.panel("Crown seam", -.01, 2.436, 1.54, .094, (-.360,.414), "charcoal", .042)
        for x in (-.64,.64):
            self.panel("Raised crown runner",x,2.461,.073,.078,(-.32,.397),"alloy",.018,.009)
        self.panel("Upper service grille",-.07,2.471,.87,.040,(-.246,.260),"rubber",.014,.005)
        for j in range(9):
            d = -.203 + j*.051
            self.panel("Upper exchanger blade",-.07,2.484,.791,.024,(d,d+.013),"petrol",.007,.002)
        self.panel("Insulation frame", -.077, 1.30, 1.64, 2.11, (-.370,-.303), "rubber", .095, .014)
        self.panel("Cold chamber surround", -.210, 1.31, 1.37, 2.03, (-.396,-.340), "shell", .102, .015)
        self.panel("Drawer recess", -.238, 1.175, 1.22, 1.57, (-.409,-.378), "charcoal", .057)
        self.panel("Cabinet eyebrow", -.018, 2.331, 1.61, .171, (-.465,-.311), "shell", .060,.015)
        self.print_face("header", -.23,2.332,.88,.143,-.4656)
        self.panel("Header marker", .666,2.339,.115,.039,(-.472,-.456),"amber",.012,.003)
        self.print_face("badge", -.275,2.105,.68,.202,-.397)
        self.part("Transfer drawers")
        for i, z in enumerate((1.685,1.182,.679), 1):
            prefix = f"Cell {i:02} | "
            self.panel(prefix+"compression gasket",-.24,z,1.18,.480,(-.426,-.396),"rubber",.052)
            self.panel(prefix+"drawer fascia",-.24,z,1.138,.442,(-.446,-.417),"shell",.052,.011)
            self.panel(prefix+"handle recess",-.14,z+.035,.86,.130,(-.451,-.436),"petrol",.039,.005)
            self.panel(prefix+"specimen band",-.39,z+.036,.247,.068,(-.456,-.448),"glass",.018,.003)
            for j in range(5):
                self.panel(prefix+"index",-.48+j*.041,z+.036,.013,.050,
                           (-.458,-.454), "ice" if j < 3 else "charcoal",.004,.001)
            self.print_face("tray"+str(i),-.33,z-.117,.56,.080,-.4468)
            for x in (.005,.216):
                self.panel(prefix+"pull mounting lug",x,z+.037,.047,.107,(-.478,-.444),"alloy",.013,.006)
            self.rod(prefix+"pull",(.005,-.473,z+.038),(.216,-.473,z+.038),.021,"charcoal",20)
            self.panel(prefix+"seal marker",-.716,z+.01,.045,.275,(-.450,-.441),"amber",.013,.003)
        self.part("Service column")
        col = [(.414,.35),(.727,.35),(.866,.51),(.866,2.04),(.778,2.246),
               (.494,2.246),(.401,2.137),(.401,.50)]
        self.extrusion("Service spine seal", col, -.414,-.323,"charcoal",.014)
        self.panel("Control pod",.632,1.807,.402,.689,(-.447,-.402),"petrol",.065,.016)
        self.panel("Telemetry bezel",.632,1.934,.367,.219,(-.474,-.435),"rubber",.028,.006)
        self.print_face("display",.632,1.936,.337,.145,-.4746)
        for j in range(3):
            self.panel("Tactile selector",.526+j*.103,1.730,.069,.037,(-.467,-.440),
                       "amber" if j==2 else "alloy",.007,.003)
        self.panel("Interlock keeper",.638,1.230,.287,.484,(-.440,-.409),"rubber",.046,.008)
        self.panel("Recess liner",.637,1.236,.204,.350,(-.449,-.430),"charcoal",.040)
        for z in (1.09,1.38):
            self.rod("Latch standoff",(.637,-.445,z),(.637,-.480,z),.032,"alloy")
        self.rod("Interlock release bail",(.637,-.475,1.08),(.637,-.475,1.389),.025,"amber",24)
        self.panel("Latch guard hood",.637,1.445,.242,.070,(-.500,-.421),"petrol",.022,.008)
        self.panel("Intake duct",.638,.637,.335,.380,(-.436,-.405),"rubber",.032)
        for j in range(6):
            self.panel("Intake louvre",.633,.511+j*.049,.270,.021,
                       (-.453,-.431),"alloy",.006,.003)
        # Two side skins and recessed service slots also read from an oblique approach.
        self.part("Side skins and heat exchanger")
        for side in (-1,1):
            self.side("Side liner",side,.045,1.260,.690,1.990,(.922,.938),"charcoal",.071,.005)
            self.side("Ceramic side armor",side,.055,1.548,.663,1.337,(.930,.942),"shell",.081,.005)
            self.side("Lower return panel",side,.055,.578,.67,.462,(.937,.946),"petrol",.050,.004)
            self.side("Access groove",side,.059,1.071,.459,.190,(.940,.944),"rubber",.037,.001)
            for j in range(3):
                self.side("Side cooling slot", side,.060,1.016+j*.056,.390,.015,
                          (.944,.9498),"alloy",.005,.001)
            self.side("Protective stripe",side,-.209,1.510,.034,.79,(.942,.944),"amber",.012,.001)
            for y in (-.153,.267):
                for z in (1.287,2.057):
                    self.rod("Side panel captive stud",(side*.941,y,z),(side*.950,y,z),.013,"alloy",8,0)
            if side==1:
                self.print_face("side",.066,1.793,.487,.142,.9426,"side")
        self.panel("Rear exchanger shadow line",0,1.48,1.49,1.70,(.431,.449),"charcoal",.094,.008)
        self.panel("Rear access door",0,1.46,1.37,1.60,(.446,.457),"petrol",.085,.006)
        self.panel("Condenser matrix well",-.23,1.52,.68,1.21,(.453,.465),"rubber",.039)
        for j in range(15):
            self.panel("Heat exchanger fin",-.23,.994+j*.075,.555,.031,(.464,.483),"alloy",.009,.003)
        self.panel("Exchanger service header",.380,1.926,.370,.154,(.454,.490),"charcoal",.033,.005)
        self.panel("Exchanger drain manifold",.265,.770,.548,.143,(.451,.482),"charcoal",.029,.006)
        for i, x in enumerate((.277,.495)):
            offset = i*.057
            self.rod("Return line",(x,.475,1.05+offset),(x,.475,1.92),.020,"alloy",16)
            self.rod("Return elbow",(x,.475,1.06+offset),(x-.133,.475,.93+offset),.020,"alloy",16)
            self.rod("Drain return",(x-.133,.475,.935+offset),(x-.133,.475,.769),.020,"alloy",16)
            for z in (1.19,1.84):
                self.rod("Insulated union",(x,.475,z-.031),(x,.475,z+.031),.025,"charcoal",16)
            self.rod("Circuit marker",(x,.475,1.80),(x,.475,1.818),.022,"amber" if i else "ice",16,0)
        for x in (-.636,.634):
            for z in (.784,2.135):
                self.rod("Exchanger access stud",(x,.455,z),(x,.466,z),.017,"alloy",8,0)
        self.panel("Rear service plaque",0,.489,1.01,.156,(.435,.458),"charcoal",.021)
        self.print_face("service",0,.49,.615,.12,.459,"rear")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--textures", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, default=ROOT)
    parser.add_argument("--near-only", action="store_true", help="Export a reference for index LOD authoring")
    parser.add_argument("--lod-recipe", type=Path, help="Validate a candidate index recipe before promotion")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.preferences.filepaths.save_version = 0
    model = Model(args.textures.resolve())
    model.build()
    source = args.output_root.resolve()/SOURCE
    export = args.output_root.resolve()/EXPORT
    source.parent.mkdir(exist_ok=True, parents=True)
    export.parent.mkdir(exist_ok=True, parents=True)
    # The authored facade faces Blender -Y, which becomes +Z in glTF.
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)
    # Preserve the reviewed vertex/tangent streams and their index LODs. Store
    # them in the original mesh space with an inverse half-turn on the root.
    turn = Matrix.Rotation(math.pi,4,"Z")
    for obj in model.objects:
        obj.data.transform(turn)

    # Cook the evaluated surfaces into a single atlas-backed draw primitive.
    depsgraph = bpy.context.evaluated_depsgraph_get()
    for obj in model.objects:
        baked = bpy.data.meshes.new_from_object(obj.evaluated_get(depsgraph),
                                                preserve_all_data_layers=True, depsgraph=depsgraph)
        obj.modifiers.clear()
        obj.data = baked
        obj.select_set(True)
    bpy.context.view_layer.objects.active = model.objects[0]
    bpy.ops.object.join()
    batch = bpy.context.object
    batch.name = ASSET + "_lod0"
    batch.data.name = ASSET + "_surface"
    batch.rotation_mode = "QUATERNION"
    batch.rotation_quaternion = (0, 0, 0, 1)
    triangulate = batch.modifiers.new("Runtime triangles", "TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=triangulate.name)
    # Multithreaded bevel UV interpolation can vary by one float ULP. Resolve
    # onto a 1/64-texel lattice before computing the exported tangent basis.
    uv_grid = 65536
    for item in batch.data.uv_layers.active.data:
        u, v = item.uv
        item.uv = (round(u * uv_grid) / uv_grid, round(v * uv_grid) / uv_grid)
    with tempfile.TemporaryDirectory(dir=export.parent) as temp:
        near = Path(temp)/export.name
        bpy.ops.export_scene.gltf(filepath=str(near), export_format="GLB", use_selection=True,
                                  export_yup=True, export_texcoords=True, export_normals=True,
                                  export_tangents=True, export_animations=False, export_cameras=False,
                                  export_lights=False, export_image_format="AUTO")
        tier_triangles = []
        if args.near_only:
            near.replace(export)
        else:
            from nysa_vault_lods import attach, RECIPE
            candidate = Path(temp)/"tiered.glb"
            tier_triangles = attach(near,candidate,args.lod_recipe or RECIPE)
            candidate.replace(export)
    metadata = {
        "id": ASSET, "category": "environment", "source": SOURCE.as_posix(), "export": EXPORT.as_posix(),
        "scale_meters": True, "runtime_up_axis": "Y", "gameplay_forward_axis": "+Z",
        "blender_up_axis": "+Z", "blender_forward_axis": "-Y", "origin": "Floor centre on the existing Nysa sample_freezer cover.",
        "dimensions_m": [1.90,2.50,1.00], "target_dimensions_m": [1.90,2.50,1.00],
        "collision": "Nysa uses the original 1.90 x 2.50 x 1.00 m northwest sample_freezer cover collider.",
        "sockets": [], "lods": [batch.name], "snap_width_m": 1.90, "license": "original_project_asset",
        "external_assets": False, "generated_by": "tools/blender/make_nysa_sample_vault.py",
        "sha256": hashlib.sha256(export.read_bytes()).hexdigest(),
    }
    if tier_triangles:
        metadata["index_lods"] = {"medium_triangles":tier_triangles[0],"far_triangles":tier_triangles[1],
                                  "selection":"NovaCore projected height, one 2.5 m instance"}
    export.with_suffix(".metadata.json").write_text(json.dumps(metadata,indent=2)+"\n",encoding="utf-8")
    print("Nysa cooked", metadata["sha256"], export)


if __name__ == "__main__":
    main()
