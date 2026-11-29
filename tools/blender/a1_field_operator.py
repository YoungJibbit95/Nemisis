"""Model the Nysa field operator on the original A1 rest rig in Blender metres."""
import json
import math
import struct
import bpy
from mathutils import Vector
from a1_field_gloves import Surface, grain_materials, tube, line, mix_weights

ID = "chr_a1_stylized_operator_01"
PELVIS, SPINE, NECK, HEAD = "pelvis", "spine", "neck", "head"


def stabilize_hitbox_indices(path):
    """Blender 5.1 may enumerate the UV sphere's guide triangles in any order.

    Sort their oriented cycles without changing the vertex stream, winding, node
    or buffer layout. This only affects the named non-rendering head proxy.
    """
    data = bytearray(path.read_bytes())
    json_size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20 + json_size])
    binary_offset = 28 + json_size
    node = next(n for n in doc["nodes"] if n["name"] == "hitbox_" + ID + "_head")
    primitive, = doc["meshes"][node["mesh"]]["primitives"]
    index = doc["accessors"][primitive["indices"]]
    view = doc["bufferViews"][index["bufferView"]]
    scalar = {5121: "B", 5123: "H", 5125: "I"}[index["componentType"]]
    triangle = struct.Struct("<" + scalar * 3)
    if index["type"] != "SCALAR" or index["count"] % 3 or "byteStride" in view:
        raise ValueError("The head guide must contain tightly packed triangle indices")
    start = binary_offset + view.get("byteOffset", 0) + index.get("byteOffset", 0)
    offsets = range(start, start + triangle.size * (index["count"] // 3), triangle.size)
    cycles = []
    for offset in offsets:
        a, b, c = triangle.unpack_from(data, offset)
        cycles.append(min((a, b, c), (b, c, a), (c, a, b)))
    for offset, vertices in zip(offsets, sorted(cycles), strict=True):
        triangle.pack_into(data, offset, *vertices)
    path.write_bytes(data)


def pbr(name, rgb, roughness, metal=0):
    mat = bpy.data.materials.new("Nysa field operator | " + name)
    mat.diffuse_color = (*rgb, 1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    for key, value in (("Base Color", (*rgb, 1)), ("Roughness", roughness), ("Metallic", metal)):
        shader.inputs[key].default_value = value
    return mat


def fixed(bone):
    return {bone: 1}


def loft(surface, rows, weights, shape=.85, sides=28):
    """Closed shell with free cross-section at each anatomical station."""
    previous = None
    for i, (x, y, z, rx, ry) in enumerate(rows):
        ring = []
        for j in range(sides):
            angle = math.tau * j/sides
            sx, cy = math.sin(angle), math.cos(angle)
            ring.append((x+rx*math.copysign(abs(sx)**shape,sx),
                         y-ry*math.copysign(abs(cy)**shape,cy),z))
        current = surface.loop(ring, fixed(weights) if isinstance(weights,str) else weights[i])
        if previous is None:
            surface.cap(current, True)
        else:
            surface.join(previous, current, rows[i-1][2]*16, z*16, 4)
        previous=current
    surface.cap(previous,False)


def panel(surface, outline, y, thickness, bone, bevel=.075, crown=.004):
    """Cut and edge-break a stamped plate. Outline is a front-facing X/Z polygon."""
    cx=sum(x for x,z in outline)/len(outline)
    cz=sum(z for x,z in outline)/len(outline)
    # Counterclockwise in screen space gives normals toward the front (-Y).
    area=sum(x*v-u*z for (x,z),(u,v) in zip(outline,outline[1:]+outline[:1]))
    if area < 0:
        outline = list(reversed(outline))
    rings=[]
    for inset,depth in ((bevel,0),(0,thickness*.24),(0,thickness*.66),(bevel,thickness)):
        rings.append(surface.loop([(cx+(x-cx)*(1-inset), y-depth, cz+(z-cz)*(1-inset))
                                   for x,z in outline],fixed(bone)))
    surface.cap(rings[0],True)
    for lower, upper in zip(rings, rings[1:]):
        surface.join(lower, upper, 0, 1, 1)
    center=surface.loop([(cx,y-thickness-crown,cz)],fixed(bone))[0]
    for i,j in enumerate(rings[-1]):
        surface.faces.append((j,rings[-1][(i+1)%len(outline)],center))
        surface.face_uv.append(((0,0),(1,0),(.5,1)))


def arc_panel(surface, cx, cy, rows, bone, sides=20):
    """Wrap a shaped panel around a cylindrical shell. Each row sets its own sweep."""
    front, back = [], []
    for height,rx,ry,sweep0,sweep1,drop,*center in rows:
        dx,dy=center if center else (0,0)
        rings=[]
        for offset in (0,-.003):
            ring=[]
            for i in range(sides+1):
                a=math.radians(sweep0+(sweep1-sweep0)*i/sides)
                ring.append((cx+dx+(rx+offset)*math.sin(a),cy+dy-(ry+offset)*math.cos(a),
                             height + drop*(1-math.cos(a))))
            rings.append(surface.loop(ring,fixed(bone)))
        front.append(rings[0])
        back.append(rings[1])
    def face(indices):
        surface.faces.append(tuple(indices))
        surface.face_uv.append(((0,0),(1,0),(1,1),(0,1)))
    for j in range(len(rows)-1):
        for i in range(sides):
            face((front[j][i],front[j][i+1],front[j+1][i+1],front[j+1][i]))
            face((back[j][i+1],back[j][i],back[j+1][i],back[j+1][i+1]))
        face((front[j][0],front[j+1][0],back[j+1][0],back[j][0]))
        face((front[j+1][-1],front[j][-1],back[j][-1],back[j+1][-1]))
    for j in (0,len(rows)-1):
        for i in range(sides):
            indices=(front[j][i+1],front[j][i],back[j][i],back[j][i+1])
            face(indices if j==0 else reversed(indices))


def body(surfaces):
    # The suit follows obliques, waist, lower ribs, pectorals, clavicle, and neck.
    rows=[(0,.015,.76,.128,.084),(0,.008,.81,.174,.109),(0,.01,.895,.181,.118),
          (0,.005,.985,.160,.102),(0,.006,1.07,.157,.11),(0,.008,1.15,.18,.127),
          (0,.003,1.24,.212,.139),(0,.001,1.33,.232,.145),(0,.011,1.397,.239,.124),
          (0,.014,1.435,.209,.10),(0,.01,1.469,.109,.082),(0,0,1.482,.072,.067)]
    loft(surfaces["twill"],rows,[fixed(PELVIS)]*3+[mix_weights(PELVIS,SPINE,.45),mix_weights(PELVIS,SPINE,.8)]+[fixed(SPINE)]*7)
    # Quilted waist with overlapping circumferential belt and buckle.
    loft(surfaces["rubber"],[(0,.003,.924,.17,.115),(0,.003,.928,.18,.12),
         (0,.003,.977,.177,.118),(0,.003,.981,.167,.11)],PELVIS,.77)
    panel(surfaces["ceramic"],[(-.046,.935),(-.039,.968),(.04,.968),(.047,.94),(.037,.932),(-.039,.932)],
          -.12,.013,PELVIS,.12)
    panel(surfaces["binding"],[(-.028,.946),(-.023,.954),(.026,.954),(.021,.946)],-.134,.002,PELVIS)
    # Overlapping floating pectoral yoke over underlying structural harness.
    arc_panel(surfaces["rubber"],0,.005,[(1.135,.181,.14,-47,47,.028),(1.169,.208,.154,-61,61,.021),
        (1.312,.245,.16,-69,69,-.012),(1.413,.208,.124,-51,51,-.006)],SPINE)
    for sign in (-1,1):
        coords=[(.007,1.369),(.106,1.422),(.186,1.397),(.214,1.323),(.176,1.251),
                (.078,1.218),(.015,1.245)]
        coords=[(sign*x,z) for x,z in coords]
        # Curve the outside edge back around the rib cage.
        plate = surfaces["ceramic"]
        first = len(plate.points)
        panel(plate,coords,-.153,.014,SPINE,.09,.009)
        for i in range(first,len(plate.points)):
            x,y,z=plate.points[i]
            plate.points[i]=(x,y+.057*(abs(x)/.215)**2+.016*max(0,(z-1.36)/.07),z)
        line(surfaces["leather"],[(sign*.186,-.104,1.238),(sign*.196,-.083,1.345),
            (sign*.181,-.057,1.423),(sign*.152,.005,1.446),(sign*.159,.088,1.405),
            (sign*.148,.134,1.282)],.016,SPINE)
    # Field gauge set into the right breast and a single reflective serial stripe.
    panel(surfaces["rubber"],[(-.141,1.305),(-.136,1.342),(-.054,1.345),(-.050,1.31)],
          -.154,.016,SPINE)
    panel(surfaces["lens"],[(-.127,1.322),(-.124,1.334),(-.083,1.335),(-.083,1.324)],
          -.171,.003,SPINE)
    for i in range(3):
        x=.043+i*.014
        panel(surfaces["binding"],[(x,1.276),(x+.008,1.279),(x+.012,1.304),(x+.004,1.303)],
              -.166,.004,SPINE)
    for j in range(3):
        z=1.013+j*.052
        arc_panel(surfaces["olive"],0,0,[(z,.161+j*.006,.12+j*.006,-52,52,.017),
            (z+.008,.174+j*.006,.133+j*.006,-55,55,.015),
            (z+.043,.171+j*.006,.135+j*.006,-56,56,.012)],SPINE)
    loft(surfaces["rubber"],[(0,0,1.431,.094,.09),(0,0,1.444,.101,.09),
         (0,0,1.497,.09,.086),(0,-.001,1.534,.074,.07)],NECK)
    for z in (1.458,1.477,1.496):
        arc_panel(surfaces["olive"],0,0,[(z,.092,.088,-154,154,0),(z+.006,.092,.088,-154,154,0)],NECK,20)


def helmet(surfaces):
    # Sectioned shells taper to the brow, ear and mandibular planes.
    loft(surfaces["ceramic"],[(0,-.013,1.493,.071,.078),(0,-.02,1.511,.091,.097),
         (0,-.016,1.548,.111,.115),(0,-.004,1.602,.125,.137),
         (0,.001,1.657,.133,.142),(0,.008,1.715,.13,.137),
         (0,.011,1.762,.115,.122),(0,.013,1.798,.079,.094),
         (0,.012,1.816,.039,.056),(0,.012,1.82,.015,.022)],HEAD,.88,36)
    arc_panel(surfaces["rubber"],0,-.002,[(1.607,.134,.143,-82,82,.014),(1.62,.14,.152,-88,88,.016),
        (1.694,.141,.151,-101,101,.006),(1.708,.135,.146,-94,94,.004)],HEAD,28)
    arc_panel(surfaces["lens"],0,-.002,[(1.619,.141,.154,-75,75,.013),(1.63,.147,.158,-85,85,.016),
          (1.678,.148,.157,-94,94,.010),(1.694,.143,.154,-96,96,.004)],HEAD,32)
    for side in (-1,1):
        # Ventilated cheek guard and integrated communications hinge.
        angles=(10,90) if side==1 else (-90,-10)
        arc_panel(surfaces["ceramic"],0,-.002,[(1.523,.109,.119,*angles,.044),
            (1.555,.128,.135,*angles,.034),(1.609,.139,.148,*angles,.012)],HEAD,14)
        for k in range(3):
            a,b=(23,57) if side==1 else (-57,-23)
            z=1.556+k*.014
            arc_panel(surfaces["rubber"],0,-.002,[(z,.133+k*.002,.142+k*.002,a,b,.030),
                                              (z+.005,.134+k*.002,.143+k*.002,a,b,.030)],HEAD,9)
        for r, depth, mat in ((.055,.01,"rubber"),(.046,.019,"olive"),(.025,.022,"ceramic")):
            tube(surfaces[mat],[(side*.124,.012,1.64),(side*(.124+depth),.012,1.64)],
                 [r,r],[r,r],[fixed(HEAD)]*2,guide=(0,1,0),sides=20)
    # Centred seal and a practical copper extraction tab.
    panel(surfaces["rubber"],[(-.035,1.59),(.035,1.59),(.047,1.558),(.026,1.531),(-.026,1.531),(-.047,1.558)],
          -.13,.017,HEAD,.11)
    panel(surfaces["binding"],[(-.017,1.549),(.017,1.549),(.014,1.556),(-.014,1.556)],-.148,.002,HEAD)
    # Recess accent on the shell's rear side, clear of the primary brow/sight area.
    for sign in (-1,1):
        path=[(sign*.090,.066,1.770),(sign*.077,.076,1.779),(sign*.062,.081,1.782)]
        line(surfaces["olive"],path,.003,HEAD)



def limbs(surfaces,sign):
    side="R" if sign>0 else "L"
    upper,lower,hand=["%s.%s"%(key,side) for key in ("upper_arm","lower_arm","hand")]
    thigh,calf,foot=["%s.%s"%(key,side) for key in ("thigh","calf","foot")]
    # The single sleeve crosses each elbow, with fitted radius and painted blend weights.
    ar=[(.389,-.103,.627,.04,.039),(.401,-.093,.665,.044,.043),(.42,-.077,.743,.055,.050),
        (.448,-.057,.822,.063,.057),(.47,-.035,.914,.049,.05),(.476,-.016,.969,.054,.055),
        (.46,-.005,1.019,.061,.06),(.423,.005,1.112,.070,.071),
        (.373,.008,1.227,.076,.079),(.327,.007,1.316,.084,.088),
        (.284,.012,1.377,.088,.094),(.246,.013,1.411,.055,.063)]
    weights=[fixed(lower)]*4+[mix_weights(lower,upper,.18),mix_weights(lower,upper,.47),
            mix_weights(lower,upper,.75)]+[fixed(upper)]*4+[mix_weights(upper,SPINE,.4)]
    loft(surfaces["twill"],[(sign*x,y,z,rx,ry) for x,y,z,rx,ry in ar],weights,sides=24)
    loft(surfaces["olive"],[(sign*.389,-.103,.63,.042,.04),(sign*.392,-.103,.637,.048,.048),
        (sign*.401,-.095,.671,.048,.05),(sign*.401,-.092,.676,.044,.045)],lower)
    # The fitted closed shell follows the sleeve's sloping centreline and blends
    # to the spine with its uppermost garment ring when the shoulder rotates.
    shoulder=[(.341,.007,1.289,.089,.094),(.349,.008,1.295,.095,.101),
              (.328,.010,1.331,.101,.105),(.300,.013,1.372,.104,.109),
              (.270,.013,1.402,.095,.102),(.245,.013,1.424,.065,.077),
              (.224,.016,1.435,.028,.045)]
    blend=[fixed(upper)]*4+[mix_weights(upper,SPINE,.2),mix_weights(upper,SPINE,.4),mix_weights(upper,SPINE,.6)]
    loft(surfaces["ceramic"],[(sign*x,y,z,rx,ry) for x,y,z,rx,ry in shoulder],blend,shape=.85,sides=28)
    arc_panel(surfaces["olive"],sign*.345,.005,[(1.291,.099,.101,-93,93,.002),
        (1.302,.097,.102,-93,93,.002)],upper,20)
    xf=sign*.448
    panel(surfaces["olive"],[(xf-.035,.78),(xf+.029,.768),(xf+.052,.902),(xf+.031,.931),
                     (xf-.024,.925),(xf-.047,.851)],-.094,.012,lower)
    if sign < 0:
        panel(surfaces["rubber"],[(xf-.028,.813),(xf+.029,.813),(xf+.029,.887),(xf-.028,.887)],
              -.105,.015,lower)
        panel(surfaces["lens"],[(xf-.019,.833),(xf+.019,.833),(xf+.019,.875),(xf-.019,.875)],
              -.12,.003,lower)
    # Relaxed lightly flexed fingers with distinct lengths and opposing thumbs.
    xw=sign*.389
    loft(surfaces["leather"],[(xw,-.12,.544,.04,.028),(xw,-.117,.559,.048,.033),
         (xw,-.108,.604,.049,.034),(xw,-.1,.643,.038,.027)],hand,shape=.73,sides=18)
    for k,length in enumerate((.065,.081,.078,.061)):
        x=xw+sign*((k-1.5)*.021)
        yy=-.129+.010*abs(k-1.5)
        centers=[(x,yy,.559),(x,yy-.004,.544),(x,yy-.006,.559-length*.48),
                 (x-sign*.005,yy-.014,.558-length*.78),(x-sign*.013,yy-.017,.558-length)]
        tube(surfaces["leather"],centers,[.011,.012,.010,.009,.006],[.012,.013,.011,.009,.006],
             [fixed(hand)]*5,guide=(1,0,0),sides=10)
    tube(surfaces["leather"],[(xw-sign*.03,-.113,.612),(xw-sign*.047,-.13,.590),(xw-sign*.058,-.142,.563),
         (xw-sign*.055,-.148,.551)],[.016,.015,.012,.007],[.018,.017,.012,.007],[fixed(hand)]*4,
         guide=(1,0,0),sides=12)
    # Pants profile follows ankle, gastrocnemius, knee, thigh and pelvis.
    leg=[(.145,-.026,.135,.047,.061),(.146,-.018,.188,.053,.064),(.15,.004,.25,.065,.078),
         (.154,.008,.30,.071,.078),(.156,.003,.348,.064,.07),(.154,-.007,.385,.066,.071),
         (.151,-.012,.436,.077,.082),(.148,-.002,.515,.086,.092),(.141,.009,.601,.097,.103),
         (.136,.009,.691,.106,.109),(.127,.009,.788,.110,.114),(.115,.008,.858,.102,.109),
         (.11,.01,.903,.088,.102)]
    lw=[fixed(calf)]*4+[mix_weights(calf,thigh,.25),mix_weights(calf,thigh,.65)]+[fixed(thigh)]*4+[
        mix_weights(thigh,PELVIS,.20),mix_weights(thigh,PELVIS,.54),mix_weights(thigh,PELVIS,.80)]
    loft(surfaces["twill"],[(sign*x,y,z,rx,ry) for x,y,z,rx,ry in leg],lw,sides=26)
    cx=sign*.157
    for z,w,mat in ((.394,.07,"rubber"),(.410,.064,"olive")):
        panel(surfaces[mat],[(cx-w*.61,z-.045),(cx+w*.58,z-.043),(cx+w,z),
            (cx+w*.85,z+.055),(cx+w*.42,z+.073),(cx-w*.56,z+.068),(cx-w,z+.034),
            (cx-w*.93,z-.009)],-.082-(z-.394)*.45,.015,calf,.12,.009)
    arc_panel(surfaces["olive"],sign*.151,-.003,[(.215,.063,.075,-61,61,0),
        (.237,.068,.080,-69,69,0),(.324,.074,.084,-69,69,.005),(.345,.067,.079,-57,57,0)],calf)
    # Gaiter, outsole and broad tread blocks distinguish the toe/heel silhouette.
    bx=sign*.144
    loft(surfaces["rubber"],[(bx,-.071,.011,.065,.139),(bx,-.075,.019,.074,.149),
         (bx,-.075,.047,.075,.148),(bx,-.067,.056,.072,.137)],foot,.63,24)
    loft(surfaces["leather"],[(bx,-.07,.043,.074,.147),(bx,-.068,.066,.073,.142),
         (bx,-.048,.085,.071,.117),(bx,-.028,.108,.064,.087),
         (bx,-.019,.143,.058,.069),(bx,-.02,.185,.055,.065),(bx,-.02,.196,.05,.061)],foot,.78,24)
    for z,ry in ((.109,.091),(.144,.075),(.173,.071)):
        arc_panel(surfaces["olive"],bx,-.017,[(z,.063,ry,-80,80,0),(z+.009,.063,ry,-80,80,0)],foot)
    # A closed tool pouch over a lateral leg, with folded flap and branded pull tab.
    if sign > 0:
        arc_panel(surfaces["leather"],sign*.144,.001,[(.57,.096,.115,-4,86,0),
           (.593,.119,.129,-9,94,0),(.754,.125,.136,-9,94,0),
           (.773,.111,.126,-4,86,0)],thigh,16)
        arc_panel(surfaces["olive"],sign*.144,.001,[(.704,.124,.139,-8,93,.013),
           (.716,.13,.144,-8,93,.008),(.761,.127,.141,-7,92,.004)],thigh,16)
        line(surfaces["binding"],[(.183,-.133,.737),(.19,-.133,.717),(.194,-.131,.708)],.005,thigh)
    else:
        for j in range(2):
            arc_panel(surfaces["rubber"],sign*.135,.004,[(.665+j*.093,.11,.122,-95,5,0),
             (.678+j*.093,.11,.122,-95,5,0)],thigh,16)


def pack(surfaces):
    loft(surfaces["olive"],[(0,.149,1.021,.115,.045),(0,.151,1.052,.152,.084),
         (0,.16,1.13,.162,.095),(0,.154,1.33,.157,.096),(0,.131,1.398,.132,.088),
         (0,.125,1.418,.108,.068)],SPINE,.62)
    for j in range(4):
        z=1.101+j*.054
        arc_panel(surfaces["rubber"],0,.157,[(z,.167,.101,132,228,0),(z+.018,.166,.101,132,228,0)],SPINE)
    for sign in (-1,1):
        line(surfaces["ceramic"],[(sign*.115,.208,1.056),(sign*.156,.215,1.10),
            (sign*.154,.221,1.292),(sign*.131,.211,1.365)],.009,SPINE)
    line(surfaces["leather"],[(.084,.208,1.366),(.102,.17,1.421),(.147,.046,1.456),
        (.153,-.054,1.421),(.139,-.115,1.38)],.009,SPINE)


def lettering(surface, text, x, y, z, cap, bone):
    """Original single-stroke garment and equipment marks."""
    strokes={
        "N":[[(0,0),(0,1),(.7,0),(.7,1)]],"Y":[[(0,1),(.35,.52),(.71,1)],[(.35,.52),(.35,0)]],
        "S":[[(.70,.94),(.54,1),(.1,1),(0,.85),(.07,.59),(.62,.44),(.70,.30),(.67,.1),(.53,0),(.08,0),(0,.06)]],
        "A":[[(0,0),(.26,1),(.48,1),(.73,0)],[(.15,.36),(.62,.36)]],
        "0":[[(.10,0),(0,.15),(0,.85),(.10,1),(.59,1),(.7,.85),(.7,.15),(.59,0),(.1,0)]],
        "3":[[(.02,.95),(.16,1),(.57,1),(.7,.84),(.66,.62),(.48,.51),(.16,.51)],[(.47,.51),(.7,.37),(.7,.14),(.55,0),(.12,0),(.03,.06)]],
        "/":[[(0,0),(.56,1)]],
    }
    for char in text:
        for stroke in strokes[char]:
            pts=[(x+xx*cap,y,z+zz*cap) for xx,zz in stroke]
            tube(surface,pts,[cap*.050]*len(pts),[cap*.050]*len(pts),[fixed(bone)]*len(pts),
                 guide=(0,1,0),sides=6)
        x+=cap*.99


def garment_details(surfaces):
    # Soft shoulder yoke carries the weight around the neck. Chest plates sit on this webbing.
    for sign in (-1,1):
        line(surfaces["rubber"],[(sign*.096,-.071,1.445),(sign*.128,-.106,1.422),
             (sign*.156,-.120,1.4),(sign*.179,-.126,1.354)],.018,SPINE)
        # Three shallow embossing passes suggest a formed shell, not flat cut sheet.
        for dx in (0,.009):
            line(surfaces["olive"],[(sign*(.034+dx),-.168,1.264),(sign*(.073+dx),-.169,1.247),
                (sign*(.135+dx),-.154,1.263),(sign*(.162+dx),-.146,1.282)],.0018,SPINE)
        for x,z in ((.026,1.356),(.165,1.346),(.088,1.242)):
            xx=sign*x
            tube(surfaces["olive"],[(xx,-.174+.062*(x/.215)**2,z),(xx,-.178+.062*(x/.215)**2,z)],
                 [.004,.003],[.004,.003],[fixed(SPINE)]*2,guide=(1,0,0),sides=8)
    lettering(surfaces["olive"],"NYSA",.029,-.175,1.325,.024,SPINE)
    lettering(surfaces["ceramic"],"03",-.102,-.173,1.311,.009,SPINE)
    # Side-bound zip gusset and offset belt pockets contain communications tools.
    for sign in (-1,1):
        arc_panel(surfaces["leather"],sign*.125,-.037,[(.914,.077,.104,-52,51,0),
         (.928,.087,.112,-66,65,0),(.998,.085,.109,-64,63,0),(1.008,.077,.102,-56,52,0)],PELVIS,14)
        arc_panel(surfaces["olive"],sign*.125,-.037,[(.966,.090,.116,-63,65,.001),
          (.978,.091,.117,-63,65,0),(1.004,.084,.111,-63,65,0)],PELVIS,14)
        line(surfaces["rubber"],[(sign*.10,-.143,1.006),(sign*.126,-.149,1.01),(sign*.151,-.141,1.006)],.0025,PELVIS)
        # Lower edge of vest gains stitched binding and relief against the belly.
        line(surfaces["leather"],[(sign*.076,-.149,1.136),(sign*.13,-.116,1.151),
            (sign*.173,-.07,1.167),(sign*.182,.018,1.182)],.006,SPINE)
    # Angled welt crossing the upper sleeve and knee gusset. These panels conform
    # to the changing joint centres instead of leaving floating rigid cuffs.
    for sign in (-1,1):
        side="R" if sign>0 else "L"
        upper,lower,thigh,calf,hand,foot=[k+"."+side for k in
                                          ("upper_arm","lower_arm","thigh","calf","hand","foot")]
        outer=(20,135) if sign>0 else (-135,-20)
        ar=[(1.065,.061,.066,*outer,.032,sign*.443,.001),
            (1.078,.069,.070,*outer,.031,sign*.439,.001),
            (1.169,.077,.080,*outer,.018,sign*.400,.003),
            (1.213,.08,.081,*outer,.010,sign*.38,.005)]
        arc_panel(surfaces["olive"],0,0,ar,upper,16)
        for z,xc in ((1.17,.400),(1.186,.394)):
            arc_panel(surfaces["binding"],0,0,[(z,.080,.082,*outer,.012,sign*xc,.003),
                 (z+.004,.080,.082,*outer,.012,sign*(xc-.002),.003)],upper,14)
        # Broader angular cuff and side seam define the lower arm.
        line(surfaces["rubber"],[(sign*.432,-.125,.690),(sign*.468,-.108,.772),(sign*.485,-.085,.862),
                           (sign*.494,-.074,.906)],.003,lower)
        arc_panel(surfaces["rubber"],sign*.402,-.096,[(.661,.05,.054,-155,155,0),
                                             (.671,.05,.054,-155,155,0)],lower,22)
        # Glove has a contrasting knuckle guard backed by leather rather than exposed smooth fingers.
        cx=sign*.389
        arc_panel(surfaces["rubber"],cx,-.111,[(.571,.049,.036,-74,64,0),(.579,.050,.038,-72,70,0),
                                         (.613,.046,.038,-55,58,.006)],hand,16)
        for j in range(3):
            xx=cx+sign*(j-1)*.020
            line(surfaces["olive"],[(xx-.004,-.147,.581),(xx,-.150,.588),(xx+.005,-.147,.590)],
                 .004,hand)
        # Articulated trouser panels and three asymmetric compression folds at the knee.
        face=(-65,12) if sign>0 else (-12,65)
        arc_panel(surfaces["olive"],0,0,[(.466,.08,.086,*face,.011,sign*.152,-.01),
            (.485,.084,.091,*face,.013,sign*.151,-.01),(.575,.098,.11,*face,.016,sign*.143,.005),
            (.648,.105,.112,*face,.012,sign*.137,.01),(.715,.108,.116,*face,.005,sign*.132,.01)],thigh,16)
        for z,x,r in ((.484,.152,.084),(.507,.151,.087),(.536,.15,.091)):
            arc_panel(surfaces["twill"],sign*x,-.010,[(z,r,.093,-66,56,.013),(z+.004,r+.003,.096,-66,56,.013),
                                             (z+.012,r,.094,-60,47,.012)],thigh,16)
        for z in (.423,.442):
            cx=sign*.157
            line(surfaces["rubber"],[(cx-.043,-.108,z),(cx-.024,-.117,z-.004),(cx+.02,-.118,z-.003),
                        (cx+.043,-.106,z+.001)],.0024,calf)
        # Compass/talon recess on shin and robust layered toe protection.
        cx=sign*.148
        line(surfaces["rubber"],[(cx-sign*.034,-.067,.236),(cx-sign*.047,-.069,.269),
             (cx-sign*.036,-.076,.312)],.003,calf)
        bx=sign*.144
        arc_panel(surfaces["rubber"],bx,-.070,[(.046,.076,.15,-84,84,0),(.056,.075,.149,-83,83,0),
            (.073,.071,.135,-70,70,0),(.080,.068,.125,-50,50,0)],foot,22)
        for j in range(3):
            z=.099+j*.020
            y=-.144+j*.016
            line(surfaces["rubber"],[(bx-.048,y+.014,z+.008),(bx-.02,y,z),(bx+.032,y+.006,z+.01)],
                 .0038,foot)
            line(surfaces["rubber"],[(bx+.048,y+.014,z+.008),(bx+.02,y,z),(bx-.032,y+.006,z+.01)],.0038,foot)
    # The field repair pod has its own external lid and a lift handle.
    arc_panel(surfaces["ceramic"],0,.153,[(1.253,.161,.102,133,227,0),(1.272,.164,.108,127,233,0),
        (1.338,.157,.102,128,232,0),(1.365,.143,.09,136,224,0)],SPINE)
    line(surfaces["rubber"],[(-.055,.202,1.388),(-.051,.21,1.421),(-.036,.207,1.427),
        (.036,.207,1.427),(.051,.21,1.421),(.055,.203,1.388)],.008,SPINE)


def build_field_operator(rig):
    materials=grain_materials()
    materials.update(ceramic=pbr("ceramic shell",(.40,.46,.419),.50,.18),
                     olive=pbr("coated basalt",(.074,.106,.095),.59,.19),
                     lens=pbr("smoked blue visor",(.026,.124,.151),.23,.54))
    surfaces={key:Surface() for key in materials}
    body(surfaces)
    helmet(surfaces)
    for sign in (-1, 1):
        limbs(surfaces, sign)
    pack(surfaces)
    garment_details(surfaces)
    for name,surface in surfaces.items():
        obj=surface.mesh(ID+"_lod0_"+name,rig,materials[name])
        obj["construction"]="A1 Nysa survey suit, authored metric shells"
