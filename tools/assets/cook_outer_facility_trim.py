"""Cook Helion's cargo yard into one static GLB. Run offline with Python and Pillow."""
import io
import json
import math
from pathlib import Path
import struct

from helion_surfaces import SIGNS, sign_atlas, surface_maps


ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "assets/generated/outer_facility/map_facility_trim_01.glb"
HULL, DECK, GIRDER, AMBER, ARC, MARK, SIGN = range(7)


def minus(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])


def axis(v):
    length = math.hypot(*v)
    return tuple(c / length for c in v)


class YardMesh:
    def __init__(self):
        self.batches = [([], [], [], []) for _ in range(7)]

    def quad(self, mat, a, b, c, d, uv=None):
        points, normals, texcoords, indices = self.batches[mat]
        index = len(points)
        normal = axis(cross(minus(b, a), minus(c, a)))
        length, height = math.dist(a, b) / 4, math.dist(b, c) / 4
        points.extend((a, b, c, d))
        normals.extend([normal] * 4)
        texcoords.extend(uv or ((0, height), (length, height), (length, 0), (0, 0)))
        indices.extend((index, index + 1, index + 2, index, index + 2, index + 3))

    def shell(self, mat, x0, x1, y0, y1, z0, z1, roof=True):
        self.quad(mat, (x1,y0,z0), (x0,y0,z0), (x0,y1,z0), (x1,y1,z0))
        self.quad(mat, (x0,y0,z1), (x1,y0,z1), (x1,y1,z1), (x0,y1,z1))
        self.quad(mat, (x0,y0,z0), (x0,y0,z1), (x0,y1,z1), (x0,y1,z0))
        self.quad(mat, (x1,y0,z1), (x1,y0,z0), (x1,y1,z0), (x1,y1,z1))
        if roof:
            self.floor(mat, x0, x1, z0, z1, y1)

    def floor(self, mat, x0, x1, z0, z1, y):
        self.quad(mat, (x0,y,z0), (x0,y,z1), (x1,y,z1), (x1,y,z0))

    def label(self, x, y, z, width, row):
        h = width / 8
        x0, x1 = x - width / 2, x + width / 2
        top, bottom = (row + .01) / len(SIGNS), (row + .99) / len(SIGNS)
        self.quad(SIGN, (x1,y,z), (x0,y,z), (x0,y+h,z), (x1,y+h,z),
                  ((.002,bottom),(.998,bottom),(.998,top),(.002,top)))

    def beam(self, mat, start, end, width, depth):
        """Box section aligned with its endpoints, including the exposed end plates."""
        direction = axis(minus(end, start))
        ref = (0,0,1) if abs(direction[2]) < .9 else (0,1,0)
        u = axis(cross(direction, ref))
        v = cross(direction, u)
        def end_ring(p):
            return [tuple(p[i] + a*u[i]*width/2 + b*v[i]*depth/2 for i in range(3))
                    for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))]
        near, far = end_ring(start), end_ring(end)
        for j in range(4):
            k = (j + 1) % 4
            self.quad(mat, near[j], near[k], far[k], far[j])
        self.quad(mat, *near[::-1])
        self.quad(mat, *far)


def warehouse(mesh, cx, south, north, sign, lamp):
    door = 2.0
    for x in (cx-7, cx+7):
        mesh.shell(HULL, x-.207, x+.207, .01, 3, south, north, False)
    for z in (south, north):
        for left, right in ((cx-7, cx-door), (cx+door, cx+7)):
            mesh.shell(HULL, left, right, .01, 3, z-.207, z+.207, False)
            # Portal lighting and base kick plates hug the collision skins.
            post = right-.16 if right < cx else left+.16
            mesh.shell(GIRDER, post-.13, post+.13, .02, 2.98, z-.23, z+.23)
            mesh.shell(lamp, post-.048, post+.048, .35, 2.65, z-.24, z+.24)
            mesh.shell(GIRDER, left+.02, right-.02, .12, .30, z-.22, z+.22)
    mesh.shell(GIRDER, cx-7.21, cx+7.21, 3.03, 3.205, south-.215, north+.215, False)
    mesh.floor(DECK, cx-7.19, cx+7.19, south-.19, north+.19, 3.212)
    mesh.label(cx+4.5, 1.76, south-.219, 4.4, sign)
    mesh.label(cx-4.5, 1.80, south-.219, 4.1, 3)
    # Reinforcing channels stay inside the player capsule clearance at doorways and wallruns.
    for i in range(1, int((north-south)/3)):
        z = south+i*3
        for x in (cx-7, cx+7):
            mesh.shell(GIRDER, x-.224, x+.224, .05, 2.99, z-.085, z+.085)
    # Interior guide bars distinguish both exits when viewed from below the roof.
    for x in (cx-6.785, cx+6.785):
        mesh.shell(lamp, x-.004, x+.004, 2.40, 2.45, south+.3, north-.3)


def ring_terminal(mesh):
    # All skyline steel lies beyond the north collision boundary. The interrupted arc
    # frames the courtyard target from spawn and remains visible from both roof routes.
    def ring_point(radius, degree, depth):
        angle = math.radians(degree)
        return (-4 + radius*math.cos(angle), 5 + radius*math.sin(angle),
                43 + depth + 2.8*math.sin(angle))
    for start, stop in ((-22, 53), (70, 201)):
        count = math.ceil((stop-start)/7)
        for i in range(count):
            a = start+(stop-start)*i/count
            b = start+(stop-start)*(i+1)/count
            inner, outer = 14.0, 16.2
            for depth in (-1.15, 1.15):
                edge = [ring_point(inner,a,depth),ring_point(inner,b,depth),
                        ring_point(outer,b,depth),ring_point(outer,a,depth)]
                mesh.quad(HULL, *(edge if depth < 0 else edge[::-1]))
            for radius in (inner, outer):
                edge = [ring_point(radius,a,-1.15),ring_point(radius,b,-1.15),
                        ring_point(radius,b,1.15),ring_point(radius,a,1.15)]
                mesh.quad(GIRDER, *(edge[::-1] if radius == inner else edge))
            mesh.beam(GIRDER,ring_point(inner,a,-1.25),ring_point(outer,a,-1.25),.15,.21)
            mesh.beam(GIRDER,ring_point(inner,a,-1.28),ring_point(outer,b,-1.28),.13,.16)
            if i % 3 != 1:
                mesh.beam(ARC,ring_point(inner+.13,a+.6,-1.28),ring_point(inner+.13,b-.6,-1.28),.16,.13)
        for degree in (start,stop):
            mesh.beam(AMBER,ring_point(inner,degree,-1.12),ring_point(outer,degree,-1.12),.34,2.28)
    # Crane bridge and pair of box trusses. Cab, mast and hoist have distinct silhouettes.
    for x in (-23, 17):
        for foot in (x-1.55,x+1.55):
            mesh.beam(GIRDER,(foot,0,40),(foot,8.3,40),.48,.72)
        for y in (0,2.6,5.2):
            mesh.beam(HULL,(x-1.5,y,40),(x+1.5,y+2.6,40),.22,.40)
    for y in (6.7,8.25):
        mesh.beam(GIRDER,(-26,y,40),(20,y,40),.32,.6)
    for x in range(-26,19,3):
        mesh.beam(HULL,(x,6.75,40),(x+2.9,8.2,40),.17,.35)
    mesh.shell(GIRDER,-11.7,5.9,6.16,8.52,38.95,39.6)
    mesh.label(-2.9,6.25,38.93,17.4,0)
    for x,height in ((-42,8),(-36,13),(31,9),(37,15)):
        mesh.shell(HULL,x-2.2,x+2.2,0,height,44,48)
        mesh.shell(GIRDER,x-2.42,x+2.42,height-.6,height,43.8,48.2)
        mesh.beam(GIRDER,(x,height,46),(x,height+3,46),.16,.16)
        mesh.beam(AMBER,(x,height+2.7,46),(x,height+3.15,46),.24,.24)


def freight_yard():
    mesh = YardMesh()
    mesh.floor(DECK,-34.48,34.48,-34.48,34.48,.009)
    for lane in (-2.05,2.05):
        mesh.floor(MARK,lane-.055,lane+.055,-27,28,.021)
        for z in range(-23,26,4):
            mesh.floor(AMBER,lane-.12,lane+.12,z,z+.40,.023)
    for x0,x1,z in ((-14,-2,-14),(2,17,2)):
        for dz in (-.75,.75):
            mesh.floor(MARK,x0,x1,z+dz-.055,z+dz+.055,.021)
    for x,z in ((-3,10),(5,5),(12,-13),(-8,22)):
        mesh.shell(HULL,x-1.406,x+1.406,.012,1.308,z-.756,z+.756)
        for end in (-.96,.96):
            mesh.shell(GIRDER,x+end-.09,x+end+.09,.015,1.318,z-.765,z+.765)
        mesh.label(x,.63,z-.772,1.60,3)
    warehouse(mesh,-14,-8,12,1,AMBER)
    warehouse(mesh,17,6,22,2,ARC)
    for step in range(8):
        z = -7+step*1.25
        mesh.floor(DECK,-6.49,-3.11,z-.621,z+.621,.4*(step+1)+.008)
        mesh.floor(MARK,-6.42,-3.18,z-.59,z-.50,.4*(step+1)+.012)
    # Roof housings match solid boxes in createOuterFacilityWorld.
    for x,z,w,d,top,lamp in ((-16,8,2.8,2.8,5.4,AMBER),(20,18,2.7,2.5,6.5,ARC)):
        mesh.shell(HULL,x-w-.009,x+w+.009,3.20,top+.009,z-d-.009,z+d+.009)
        mesh.shell(GIRDER,x-w-.017,x+w+.017,top-.33,top-.10,z-d-.017,z+d+.017)
        mesh.shell(lamp,x-w+.24,x+w-.24,top-.28,top-.20,z-d-.025,z-d-.02,False)
    ring_terminal(mesh)
    return mesh


def write_glb(mesh):
    data, views, accessors, primitives = bytearray(), [], [], []
    def blob(payload, target=None):
        data.extend(bytes(-len(data)%4))
        view = {"buffer":0, "byteOffset":len(data), "byteLength":len(payload)}
        if target is not None:
            view["target"] = target
        views.append(view)
        data.extend(payload)
        return len(views)-1
    for mat,(points,normals,uvs,indices) in enumerate(mesh.batches):
        attributes = {}
        for name,rows in (("POSITION",points),("NORMAL",normals),("TEXCOORD_0",uvs)):
            width = len(rows[0])
            raw = b"".join(struct.pack("<"+"f"*width,*r) for r in rows)
            item = {"bufferView":blob(raw,34962),"componentType":5126,"count":len(rows),"type":f"VEC{width}"}
            if name == "POSITION":
                item.update(min=list(map(min,zip(*rows))),max=list(map(max,zip(*rows))))
            attributes[name] = len(accessors)
            accessors.append(item)
        indices_view = blob(struct.pack(f"<{len(indices)}H",*indices),34963)
        primitives.append({"attributes":attributes,"indices":len(accessors),"material":mat})
        accessors.append({"bufferView":indices_view,"componentType":5123,"count":len(indices),"type":"SCALAR"})
    images = []
    def embedded(name, image):
        png = io.BytesIO()
        image.save(png,format="PNG",compress_level=9)
        images.append({"name":name,"bufferView":blob(png.getvalue()),"mimeType":"image/png"})
        return {"index":len(images)-1}
    materials = []
    for name,deck in (("station_enamel",False),("cargo_deck",True)):
        color,normal,mr = surface_maps(deck)
        materials.append({"name":name,"pbrMetallicRoughness":{
            "baseColorTexture":embedded(name+"_color",color),"metallicRoughnessTexture":embedded(name+"_mr",mr)},
            "normalTexture":embedded(name+"_normal",normal)})
    for name,color,rough,metal,emission in (
            ("graphite_girders",(.155,.201,.219),.6,.30,(0,0,0)),
            ("amber_dock_lamps",(1,.48,.10),.45,.05,(1,.34,.045)),
            ("ice_blue_transit_lamps",(.22,.78,.91),.4,.05,(.09,.75,.91)),
            ("worn_lane_paint",(.71,.62,.40),.88,.03,(0,0,0))):
        materials.append({"name":name,"pbrMetallicRoughness":{"baseColorFactor":[*color,1],
                          "roughnessFactor":rough,"metallicFactor":metal},"emissiveFactor":emission})
    art = embedded("freight_signage",sign_atlas(ROOT))
    materials.append({"name":"station_lightboxes","pbrMetallicRoughness":{"baseColorTexture":art,
                      "metallicFactor":0,"roughnessFactor":.75},"emissiveTexture":art,"emissiveFactor":[.46,.46,.42]})
    doc = {"asset":{"version":"2.0","generator":"Nemisis Helion freight cook"},"scene":0,"scenes":[{"nodes":[0]}],
           "nodes":[{"name":"helion_civil_freight_07","mesh":0}],
           "meshes":[{"name":"map_facility_trim_01_lod0","primitives":primitives}],
           "materials":materials,"images":images,"textures":[{"source":i,"sampler":0} for i in range(len(images))],
           "samplers":[{"magFilter":9729,"minFilter":9987,"wrapS":10497,"wrapT":10497}],
           "bufferViews":views,"buffers":[{"byteLength":len(data)}],"accessors":accessors}
    js = json.dumps(doc,separators=(",",":")).encode()
    js += b" "*(-len(js)%4)
    data.extend(bytes(-len(data)%4))
    OUT.write_bytes(struct.pack("<III",0x46546c67,2,28+len(js)+len(data))+struct.pack("<II",len(js),0x4e4f534a)
                    +js+struct.pack("<II",len(data),0x004e4942)+data)
    triangles = sum(len(batch[3])//3 for batch in mesh.batches)
    print(f"{OUT.name}: {triangles} triangles, {len(materials)} material batches, {len(images)} images, {OUT.stat().st_size} bytes")


if __name__ == "__main__":
    write_glb(freight_yard())
