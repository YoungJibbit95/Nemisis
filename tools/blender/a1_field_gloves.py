"""Author the A1 field operator's skinned utility gloves and flight sleeves.

Hand patterns are in metres relative to each cooked grip. R, F and U mean
physical camera-right, weapon-forward and up. The existing A1 socket rest
basis converts these offsets to the rig's original Blender authoring space.
"""

import math

import bpy
from mathutils import Matrix, Quaternion, Vector


ASSET = "chr_a1_fp_arms_01"
SOCKET = {"R": (.122, .810, -.420), "L": (-.122, .690, -.424)}
COLORS = {
    "twill": (.040, .082, .078),
    "leather": (.121, .057, .030),
    "rubber": (.021, .027, .030),
    "binding": (.493, .259, .067),
}
ROUGHNESS = {"twill": .84, "leather": .61, "rubber": .73, "binding": .61}
SIDES = ("R", "L")


def grip_basis(side):
    """Place the palm frame against the rifle with a neutral fitted wrist.

    The native hip arm mount, rifle mount and elbow poles are expressed here
    before the A1 source's offline Z half-turn. Solving the wrist is iterative
    because the marker is offset on the hand, not at the end of the forearm.
    """
    shoulder,elbow,wrist = (Vector(p) for p in (
        ((.235,.060,-.205),(.205,.455,-.315),(.125,.775,-.405))
        if side=="R" else ((-.235,.055,-.215),(-.245,.430,-.330),(-.122,.655,-.408))))
    marker = Vector(SOCKET[side])
    target = Vector((.09,.16,-.20) if side=="R" else (.09,.4986,-.1417))
    pole = Vector((.45 if side=="R" else -.45,0,-1))
    l1,l2 = (elbow-shoulder).length,(wrist-elbow).length
    rotation = Quaternion()
    for _ in range(24):
        fitted_wrist = target+rotation@(wrist-marker)
        line = fitted_wrist-shoulder
        distance = line.length
        line.normalize()
        along = (l1*l1-l2*l2+distance*distance)/(2*distance)
        normal = (pole-line*pole.dot(line)).normalized()
        fitted_elbow = shoulder+line*along+normal*math.sqrt(max(0,l1*l1-along*along))
        upper_rotation = (elbow-shoulder).rotation_difference(fitted_elbow-shoulder)
        lower_rotation = (upper_rotation@(wrist-elbow)).rotation_difference(fitted_wrist-fitted_elbow)
        rotation = lower_rotation@upper_rotation
    return rotation.inverted().to_matrix() @ Matrix.Rotation(math.pi,3,"Z")


GRIP_BASIS = {side:grip_basis(side) for side in SIDES}


def grip_point(side, rfu):
    r, f, u = rfu
    return Vector(SOCKET[side])+GRIP_BASIS[side]@Vector((-r,-f,u))


def mix_weights(first, second, t):
    return {first: 1 - t, second: t}


class Surface:
    """One skinned draw primitive per fabric and hand."""
    def __init__(self):
        self.points = []
        self.weights = []
        self.faces = []
        self.face_uv = []

    def loop(self, points, weights):
        start = len(self.points)
        self.points.extend(points)
        self.weights.extend([weights] * len(points))
        return list(range(start, len(self.points)))

    def join(self, low, high, y0, y1, repeats):
        for i, vertex in enumerate(low):
            j = (i + 1) % len(low)
            u0, u1 = i * repeats / len(low), (i + 1) * repeats / len(low)
            self.faces.append((vertex, low[j], high[j], high[i]))
            self.face_uv.append(((u0,y0), (u1,y0), (u1,y1), (u0,y1)))

    def cap(self, loop, reverse):
        ring = list(reversed(loop)) if reverse else loop
        self.faces.append(ring)
        self.face_uv.append(tuple((.5+.5*math.cos(i*math.tau/len(ring)),
                                   .5+.5*math.sin(i*math.tau/len(ring))) for i in range(len(ring))))

    def mesh(self, name, rig, mat):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.points, [], self.faces)
        mesh.update()
        uv = mesh.uv_layers.new(name="Fabric grain")
        for face, uvs in zip(mesh.polygons, self.face_uv):
            face.use_smooth = True
            for corner, coord in zip(face.loop_indices, uvs):
                uv.data[corner].uv = coord
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        obj.parent = rig
        mesh.materials.append(mat)
        groups = {}
        for vertex, weights in enumerate(self.weights):
            for joint, value in weights.items():
                if value <= 0:
                    continue
                if joint not in groups:
                    groups[joint] = obj.vertex_groups.new(name=joint)
                groups[joint].add([vertex], value, "REPLACE")
        mod = obj.modifiers.new("A1 deform rig", "ARMATURE")
        mod.object = rig
        return obj


def tube(surface, centers, widths, depths, weights, *, guide=(0,0,1), sides=12,
         shape=1.0, repeats=1.0, grain=.045, rim=True):
    """Variable-radius loft with a continuously transported cross-section."""
    centers = [Vector(p) for p in centers]
    axis = Vector(guide)
    prev = None
    distance = 0.0
    for i, center in enumerate(centers):
        direction = (centers[min(i+1, len(centers)-1)] - centers[max(i-1,0)]).normalized()
        axis -= direction * axis.dot(direction)
        if axis.length < .0001:
            axis = direction.orthogonal()
        axis.normalize()
        across = direction.cross(axis).normalized()
        ring = []
        for j in range(sides):
            c, s = math.cos(math.tau*j/sides), math.sin(math.tau*j/sides)
            a = math.copysign(abs(c)**shape,c) * widths[i]
            b = math.copysign(abs(s)**shape,s) * depths[i]
            ring.append(center + axis*a + across*b)
        loop = surface.loop(ring, weights[i])
        if prev is None:
            if rim:
                surface.cap(loop, True)
        else:
            following = distance + (center-centers[i-1]).length/grain
            surface.join(prev, loop, distance, following, repeats)
            distance = following
        prev = loop
    if rim:
        surface.cap(prev, False)


def smooth_path(points, divisions=3):
    pts = [Vector(p) for p in points]
    result = []
    for i in range(len(pts)-1):
        a,b,c,d = pts[max(i-1,0)], pts[i], pts[i+1], pts[min(i+2,len(pts)-1)]
        for step in range(divisions):
            t = step/divisions
            result.append(.5*((2*b) + (-a+c)*t + (2*a-5*b+4*c-d)*t*t + (-a+3*b-3*c+d)*t*t*t))
    return result + [pts[-1]]


def interpolate(values, t):
    p = max(0.0, min(t, 1.0)) * (len(values)-1)
    i = min(int(p), len(values)-2)
    return values[i] + (values[i+1]-values[i])*(p-i)


def line(surface, points, radius, joint):
    path = smooth_path(points)
    tube(surface, path, [radius]*len(path), [radius]*len(path), [{joint:1}]*len(path), sides=6)


def grain_materials():
    """Portable tangent-space fabric normal. Colour and roughness are valid scalar fallbacks."""
    n = 96
    im = bpy.data.images.new("A1 diagonal twill normal", n, n, alpha=False)
    im.colorspace_settings.name = "Non-Color"
    def h(x,y):
        phi = math.tau / 8
        crossing = math.sin(phi*(x+y)/3)
        return .22*(1+crossing)*math.cos(phi*x) + .22*(1-crossing)*math.sin(phi*y)
    pixels = []
    for y in range(n):
        for x in range(n):
            normal = Vector((h(x-1,y)-h(x+1,y), h(x,y-1)-h(x,y+1), 1)).normalized()
            pixels.extend([.5+.5*v for v in normal] + [1.])
    im.pixels.foreach_set(pixels)
    im.pack()
    result = {}
    for key, color in COLORS.items():
        mat = bpy.data.materials.new(f"A1 field kit | {key}")
        mat.diffuse_color = (*color, 1)
        mat.use_nodes = True
        pbr = mat.node_tree.nodes.get("Principled BSDF")
        pbr.inputs["Base Color"].default_value = (*color, 1)
        pbr.inputs["Roughness"].default_value = ROUGHNESS[key]
        if key in ("twill", "binding"):
            tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
            tex.image = im
            normal = mat.node_tree.nodes.new("ShaderNodeNormalMap")
            normal.inputs["Strength"].default_value = .34
            mat.node_tree.links.new(tex.outputs["Color"], normal.inputs["Color"])
            mat.node_tree.links.new(normal.outputs["Normal"], pbr.inputs["Normal"])
        result[key] = mat
    return result


# Knuckle, proximal fold, second fold and fingertip. The index of the right
# glove extends along the side; the remaining fingers close around the grip.
def digits(side):
    if side == "R":
        result = {"index": [(.026,.010,.027),(.024,.034,.031),(.020,.058,.029),(.016,.080,.026)]}
        for name, u, length in (("middle",.007,.027),
                                        ("ring",-.012,.024),("little",-.030,.016)):
            f = .002 + .25*u
            result[name] = [(.027,f,u), (.020,f+length,u-.003),
                            (-.003,f+length+.006,u-.006),(-.019,f+.009,u-.006)]
        result["thumb"] = [(.019,-.027,.007),(.002,-.031,.025),
                           (-.015,-.014,.032),(-.016,.012,.037)]
    else:
        result = {}
        for name, f, reach in (("index",.038,.052),("middle",.018,.060),
                               ("ring",-.001,.054),("little",-.019,.039)):
            result[name] = [(-.029,f,-.010),(-.008,f+.002,-.011),(.017,f+.002,-.002),
                            (.032,f+.002,.017),(.028,f+.001,reach-.014)]
        result["thumb"] = [(-.027,-.020,.000),(-.036,-.012,.019),
                           (-.033,.006,.038),(-.027,.031,.047)]
    return result


def finger_joints(rig, paths):
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    for side, names in paths.items():
        for name, pts in names.items():
            parent = rig.data.edit_bones[f"hand.{side}"]
            for i, t in enumerate((0., .36, .69)):
                bone = rig.data.edit_bones.new(f"{name}.{i+1:02d}.{side}")
                bone.head = interpolate(pts,t)
                bone.tail = interpolate(pts,(.36,.69,1.)[i])
                bone.parent = parent
                bone.use_connect = i > 0
                parent = bone
    bpy.ops.object.mode_set(mode="OBJECT")


def finger_skin(name, side, t):
    joints = [f"hand.{side}"] + [f"{name}.{i:02d}.{side}" for i in (1,2,3)]
    for i, bend in enumerate((0., .36, .69)):
        if t < bend - .085:
            return {joints[i]:1}
        if t < bend + .085:
            f = (t-bend+.085)/.17
            return mix_weights(joints[i], joints[i+1], f*f*(3-2*f))
    return {joints[-1]:1}


def make_finger(surf, side, digit, path):
    radius = {"thumb":.0125,"index":.0097,"middle":.0101,"ring":.0096,"little":.0083}[digit]
    centers = [interpolate(path,t/24) for t in range(25)]
    widths, depths = [], []
    for i in range(25):
        t = i/24
        r = radius * interpolate([1.20,1.06,.98,.93,.88,.81,.79,.72],t)
        tip = math.sqrt(max(.03,1-((t-.88)/.12)**2)) if t>.88 else 1.
        widths.append(r*tip)
        depths.append(r*tip*.89)
    guide = GRIP_BASIS[side]@Vector((0,0,1) if side=="R" else (0,1,0))
    ws = [finger_skin(digit, side,t/24) for t in range(25)]
    tube(surf["leather"],centers,widths,depths,ws,guide=guide,shape=.86)
    # Stitched dorsal pieces and low transverse welts leave the fingertip and
    # palm side supple. Their surfaces follow each finger around its grip.
    for first,last in ((2,6),(9,14),(17,22)):
        top, span, thick = [],[],[]
        for i in range(first,last+1):
            direction=(centers[i+1]-centers[i-1]).normalized()
            if side=="R":
                outward=centers[i]-grip_point(side,(0,.001,0))
                outward-=GRIP_BASIS[side].col[2]*outward.dot(GRIP_BASIS[side].col[2])
            else:
                outward=centers[i]-grip_point(side,(0,0,.023))
                outward-=GRIP_BASIS[side].col[1]*outward.dot(GRIP_BASIS[side].col[1])
            outward-=direction*outward.dot(direction)
            if outward.length < .0001:
                outward=direction.orthogonal()
            outward.normalize()
            t=(i-first)/(last-first)
            width=widths[i]*.72*(.38+.62*math.sin(math.pi*t)**.45)
            top.append(centers[i]+outward*(depths[i]*.94))
            span.append(width)
            thick.append(.0009+.00075*math.sin(math.pi*t))
        # The cross guide is across the knuckle, to lay the long piece flat.
        width_axis=(top[-1]-top[0]).cross(outward).normalized()
        tube(surf["rubber"],top,span,thick,ws[first:last+1],guide=width_axis,sides=10,shape=.76)
    for at in (7,15):
        cs=[interpolate(centers,(at+offset)/24) for offset in (-.16,0,.16)]
        tube(surf["leather"],cs,[widths[at]*k for k in (1.005,1.085,1.005)],
             [depths[at]*k for k in (1.005,1.085,1.005)],[ws[at]]*3,guide=guide,shape=.86)



def back_panel(surf, side, centers, widths, depths, guide, joint):
    """Cut the cloth back and stitched piping to the actual curved leather last."""
    outward = GRIP_BASIS[side] @ Vector((-1 if side=="R" else 1,0,0))
    axis = Vector(guide)
    previous = None
    edges = [[],[]]
    for i,center in enumerate(centers):
        direction = (centers[min(i+1,len(centers)-1)]-centers[max(0,i-1)]).normalized()
        axis = (axis-direction*axis.dot(direction)).normalized()
        across = direction.cross(axis)
        top = math.atan2(outward.dot(across)*depths[i],outward.dot(axis)*widths[i])
        arc = math.radians((42,61,72,72,62,36)[i])
        corners = []
        for j in range(13):
            angle = top+arc*(j/6-1)
            c,s = math.cos(angle),math.sin(angle)
            radial = axis*(widths[i]*math.copysign(abs(c)**.78,c))+across*(depths[i]*math.copysign(abs(s)**.78,s))
            corners.append(center+radial+radial.normalized()*.0014)
        strip = surf["twill"].loop(corners,{joint:1})
        for k,j in enumerate((0,12)):
            edges[k].append(corners[j])
        if previous:
            for j in range(12):
                surf["twill"].faces.append((previous[j],previous[j+1],strip[j+1],strip[j]))
                surf["twill"].face_uv.append(((j/6,i/3),((j+1)/6,i/3),((j+1)/6,(i+1)/3),(j/6,(i+1)/3)))
        previous = strip
    for points in edges:
        for i in (1,2,3):
            a,b = points[i:i+2]
            line(surf["binding"],[a.lerp(b,.12),a.lerp(b,.78)],.00064,joint)


def palm(surf, side):
    joint = f"hand.{side}"
    if side=="R":
        centers = [(.043,-.065,-.027),(.038,-.049,-.023),(.030,-.034,-.010),
                   (.025,-.019,-.004),(.025,-.005,-.001),(.026,.009,-.002)]
        ws = [.024,.031,.038,.040,.040,.031]
        ds = [.020,.025,.025,.022,.018,.011]
        guide = (0,0,1)
    else:
        centers = [(-.060,-.061,-.026),(-.055,-.044,-.025),(-.048,-.026,-.019),
                   (-.042,-.012,-.013),(-.037,.004,-.010),(-.033,.015,-.010)]
        ws = [.023,.027,.032,.037,.037,.029]
        ds = [.018,.020,.021,.020,.017,.011]
        guide = (0,1,.14)
    guide = GRIP_BASIS[side]@Vector(guide)
    points = [grip_point(side,p) for p in centers]
    tube(surf["leather"],points,ws,ds,[{joint:1}]*len(points),guide=guide,shape=.78,sides=20)
    back_panel(surf,side,points,ws,ds,guide,joint)
    # Low protective ridges on the back of the metacarpals, in two rows,
    # spaced to let the glove fold between the knuckles.
    for i in range(4):
        if side=="R":
            u = -.029 + .016*i
            shape = [(.042,-.018,u),(.044,-.010,u+.002),(.043,.001,u+.003),(.038,.009,u+.003)]
        else:
            f = -.026 + .015*i
            shape = [(-.053,f-.012,-.015),(-.050,f-.005,-.018),(-.041,f+.002,-.020),(-.034,f+.005,-.019)]
        path = [grip_point(side,p) for p in shape]
        tube(surf["rubber"],path,[.003,.007,.007,.003],[.002,.004,.004,.002],
             [{joint:1}]*4,guide=guide,sides=12,shape=.72)
    return centers[0]


def sleeve(surf, rig, side, heel):
    upper,lower,hand = (f"{name}.{side}" for name in ("upper_arm","lower_arm","hand"))
    elbow = rig.data.bones[lower].head_local.copy()
    cuff = grip_point(side,heel)
    # Fit the actual cuff in bind space. Its short flexible transition is
    # skinned between the original lower-arm and wrist joints.
    tail = elbow+(elbow-cuff).normalized()*.125
    centers,radii,depths,weights = [],[],[],[]
    for i in range(35):
        t = i/34
        p = tail.lerp(cuff,t)
        # Lean into the elbow and flatten towards the glove binding.
        p.z -= .012*math.sin(math.pi*t)
        if t < .22:
            w = mix_weights(upper,lower,.76+.24*t/.22)
        elif t < .76:
            w = {lower:1}
        else:
            k = (t-.76)/.24
            w = mix_weights(lower,hand,k*k*(3-2*k))
        radius = interpolate([.063,.060,.055,.054,.049,.043,.037,.029],t)
        fold = .0024*math.sin(t*math.pi*27+.5)*math.sin(math.pi*t)
        centers.append(p)
        radii.append(radius+fold)
        depths.append(.82*radius+fold)
        weights.append(w)
    tube(surf["twill"],centers,radii,depths,weights,guide=(1,0,0),sides=24,repeats=5.,grain=.026)
    # Offset the welt and forearm reinforcement along the actual surface frame.
    arm_axis = (cuff-tail).normalized()
    outward = Vector((1 if side=="R" else -1,0,0))
    outward = (outward-arm_axis*outward.dot(arm_axis)).normalized()
    tangent = arm_axis.cross(outward)
    loops = (17,19,22,25,27,29)
    panel = [centers[k]+outward*(radii[k]-.001) for k in loops]
    tube(surf["rubber"],panel,[.006,.014,.019,.018,.013,.004],[.002,.004,.005,.005,.004,.002],
         [weights[k] for k in loops],guide=tangent,sides=14,shape=.78)
    for i in range(3):
        k=19+3*i
        path=[centers[j]+outward*(radii[j]+.004)+tangent*.004 for j in (k,k+1)]
        line(surf["binding"],path,.0009,lower)
    axis = (cuff-elbow).normalized()
    center = grip_point(side,heel)
    cuff_points = [center+axis*k for k in (-.014,-.012,-.006,.001,.004)]
    tube(surf["rubber"],cuff_points,[.029,.031,.032,.030,.028],[.026,.027,.027,.026,.025],
         [{hand:1}]*5,guide=(1,0,0),sides=20,shape=.82)
    for k in (-.010,-.006):
        cs=[center+axis*(k+d) for d in (-.0012,0,.0012)]
        tube(surf["binding"],cs,[.031,.032,.031],[.027,.028,.027],[{hand:1}]*3,guide=(1,0,0),sides=20,shape=.82)



def build_field_gloves(rig):
    mats = grain_materials()
    paths = {side:{k:smooth_path([grip_point(side,p) for p in v]) for k,v in digits(side).items()} for side in SIDES}
    finger_joints(rig,paths)
    for side in SIDES:
        surfaces = {key:Surface() for key in COLORS}
        heel = palm(surfaces,side)
        for name,path in paths[side].items():
            make_finger(surfaces,side,name,path)
        sleeve(surfaces,rig,side,heel)
        for key,surface in surfaces.items():
            surface.mesh(f"{ASSET}_lod0_{key}_{side.lower()}",rig,mats[key])
