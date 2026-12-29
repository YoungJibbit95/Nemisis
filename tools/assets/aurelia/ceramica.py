"""Cook the original hand-thrown maiolica workshop for Aurelia's Fornace courtyard."""
import argparse
from hashlib import sha256
from io import BytesIO
import json
from math import cos, sin, tau
from pathlib import Path
import sys


SCRIPT = 'tools/assets/aurelia/ceramica.py'
NAME = 'env_aur_ceramica'
ORIGIN = (-40., 0., -17.)
ALL, MID, NEAR = (0, 1, 2), (0, 1), (0,)
OAK, WALNUT, STONE, LIME, BLUE, HONEY, ROSE, SUN = range(8)
CLAY, SEA, INDIGO, AMBER, IRON, CHALK, BOARD, COTTO = range(8, 16)

# z at object pivot, floor y, width, depth in metres
COUNTERS = [('banco', 1.20, 0., 2.20, 1.), ('loggia', -5.94, 3.24, 2., .80)]
BENCH = -6.19
BACK = -6.65


def atlas():
    """Original 4 x 4 atlas. Six texels of edge extension per cell at mip zero."""
    import numpy as np
    from PIL import Image
    rng = np.random.default_rng(14015)
    n = 244
    v, u = (np.indices((n, n), dtype='f')+.5)/n
    edge = np.minimum.reduce([u, v, 1-u, 1-v])
    maps = [np.zeros((1024, 1024, 3), dtype='uint8') for _ in range(3)]

    def noise(w=n, h=n):
        src = Image.fromarray(rng.normal(size=(h, w)).astype('f'))
        return np.asarray(src.resize((n, n), Image.Resampling.BICUBIC))

    def tile(index, color, height, roughness, ao=248):
        y, x = divmod(index, 4)
        section = np.s_[y*256:(y+1)*256, x*256:(x+1)*256]
        gy, gx = np.gradient(height)
        normal = np.stack([-gx, -gy, np.ones_like(gx)], 2)
        normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
        orm = np.stack(np.broadcast_arrays(ao, roughness, 0), 2)
        for target, layer in zip(maps, [color, 128+normal*127, orm]):
            target[section] = np.pad(np.clip(layer, 0, 255), ((6, 6), (6, 6), (0, 0)), 'edge')

    def stain(base, amount):
        return np.add(base, amount[..., None])

    # Split boards with knots, worn shellac and lime dust in the open grain.
    for i, base in [(OAK, [145, 92, 56]), (WALNUT, [86, 51, 32]),
                    (BOARD, [107, 72, 49]), (IRON, [66, 59, 52])]:
        fibres = noise(9, 204)
        knot = np.hypot((u-.35)*1.6, v-.42)
        swirl = np.sin((v+.12*np.exp(-10*knot))*295+noise(4, 14))
        worn = (noise(5, 6)+fibres*.3+np.maximum(0, .07-edge)*18).clip(0, 3)
        cracks = (fibres < -1.6).astype('f')
        tint = fibres*9+noise(6, 13)*7+swirl*5-22*cracks+worn*16+noise()*4
        if i == BOARD:
            joints = ((u*10) % 1 < .045)
            tint = noise(172, 5)*8+noise(11, 3)*10-41*joints-42*(v**5+(1-v)**6)
        tile(i, stain(base, tint), tint*.011, 138+worn*28+fibres*4, 240-48*cracks)

    # Used work surface with pot-foot rings, pinholes, lime deposits and shallow cuts.
    for i, base in [(STONE, [211, 183, 144]), (LIME, [182, 149, 109])]:
        grit = noise()
        chip = (grit < -2.05) | (noise(84, 79) < -2.05)
        value = 7*grit + noise(9, 11)*8 + noise(32, 30)*5 - chip*32
        if i == STONE:
            for x, y, r in [(.29,.65,.099), (.65,.29,.118), (.679,.31,.117)]:
                ring = np.abs(np.hypot((u-x)*2, v-y)-r)
                value -= np.clip((.012-ring)*1800, 0, 19)*(noise(12, 12) > -.6)
            for _ in range(18):
                x, y, slope = rng.random(3)
                value -= 14*((abs(v-y+(u-x)*slope*3)<.003) & (abs(u-x)<.06))
        tile(i, stain(base, value), value*.014, 167+grit*11+chip*23, 246-40*chip)

    # A hand-painted quartered flower with brush streaks, pinholes and cobalt edges.
    cream, blue, teal, amber = [235,217,174], [32,62,104], [36,118,117], [223,148,42]
    for i in (BLUE, HONEY, ROSE, SUN):
        x = (u*4 % 1 if i in (BLUE, HONEY) else u)-.5
        y = v-.5
        r = np.hypot(x, y) + noise(31, 24)*.003
        a = np.arctan2(y, x)
        band = np.maximum(abs(x), abs(y))
        ochre = i in (HONEY, SUN)
        ground, petals = (amber, blue) if ochre else (blue, teal)
        flower = np.where((r < .43)[..., None], cream, ground)
        flower[(r < .32+.075*np.cos(8*a)) & (r > .12)] = petals
        flower[(r < .27+.034*np.cos(8*a)) & (abs(np.sin(4*a))<.32)] = cream
        flower[(r < .153) | (abs(r-.407)<.012)] = teal if ochre else amber
        flower[(r < .083) | (abs(r-.374)<.007)] = ground
        flower[r < .046] = cream
        if i in (BLUE, HONEY):
            seam = np.clip((band-.468)*34, 0, 1)
            flower[seam>.52] = [130,112,89]
        else:
            seam = np.zeros_like(v)
            flower[r>.453] = cream
        flecks = noise()
        brush = noise(19, 28)+noise(53, 47)*.48
        glaze = stain(flower, 7*brush+4*flecks)
        glaze[flecks > 2.5] = [157,90,54]
        tile(i, glaze, -seam*1.6+.03*flecks+.13*brush, 68+brush*9+seam*118, 248-48*seam)

    # Circumferential brushwork follows the clay profile from foot to lip.
    for i, base in [(CLAY, [176, 88, 52]), (SEA, teal), (INDIGO, cream),
                    (AMBER, amber), (CHALK, [224,201,158]), (COTTO, [149,94,66])]:
        dust = noise()
        line = noise(3, 92)
        pooling = noise(31, 7)
        wash = 5*dust+line*6+noise(8, 11)*7+pooling*4
        color = stain(base, wash)
        if i in (SEA, INDIGO, AMBER):
            wave = v + .005*noise(10, 4)
            ornament = abs(wave-.55+.089*np.sin(tau*u*7)) < .023
            stripe = (abs(wave-.285)<.032) | (abs(wave-.792)<.022) | (abs(wave-.86)<.015)
            mark = stripe | ornament | (abs(wave-.55-.089*np.sin(tau*u*7)) < .019)
            color[mark] = stain(blue if i == INDIGO else cream, wash)[mark]
            color[wave>.91] = stain([156,76,45], wash)[wave>.91]
        if i == COTTO:
            # Cotto under the workshop roof, darkened in the kiln and flecked with slip.
            wash += 13*noise(7,8)+9*noise(23,21)+4*dust
            wash += 38*(dust>2.25)-31*(dust < -2.13)
            wash += 17*np.maximum(0,noise(13,16)-1.21)
            color = stain(base, wash)
        tile(i, color, .006*wash+.045*line, (188 if i in (CLAY, COTTO) else 68)+pooling*10)

    output = []
    for i, pixels in enumerate(maps):
        buf = BytesIO()
        Image.fromarray(pixels).save(buf, 'PNG' if i else 'JPEG', quality=94, subsampling=0)
        output.append(buf.getvalue())
    return output

def build(Surface, cross, sub):
    m = Surface()

    def uv(tile, u, v):
        return ((tile%4*256+6.5+243*u)/1024, (tile//4*256+6.5+243*v)/1024)

    def quad(tile, a, b, c, d, levels):
        t = sub(b, a)
        n = cross(t, sub(d, a))
        start = len(m.vertices)
        for p, (u, v) in zip((a, b, c, d), [(0,1), (1,1), (1,0), (0,0)]):
            m.vertex(p, uv(tile, u, v), n, t, -1)
        for i in levels:
            m.levels[i].extend(((start, start+1, start+2), (start, start+2, start+3)))

    def box(tile, x, y, z, width, height, depth, levels=ALL, *, bottom=True, top=True):
        a,b = x-width/2, x+width/2
        c,d = z-depth/2, z+depth/2
        h = y+height
        spans = 3 if tile in (BLUE,HONEY) else 1
        for i in range(spans):
            l, r = a+width*i/spans, a+width*(i+1)/spans
            quad(tile, (l,y,d), (r,y,d), (r,h,d), (l,h,d), levels)
            quad(tile, (r,y,c), (l,y,c), (l,h,c), (r,h,c), levels)
        quad(tile, (b,y,d), (b,y,c), (b,h,c), (b,h,d), levels)
        quad(tile, (a,y,c), (a,y,d), (a,h,d), (a,h,c), levels)
        if top:
            quad(tile, (a,h,d), (b,h,d), (b,h,c), (a,h,c), levels)
        if bottom:
            quad(tile, (a,y,c), (b,y,c), (b,y,d), (a,y,d), levels)

    def disc(tile, x, y, z, radius, depth, *, sign=0, levels=MID, segments=16):
        # sign +/- 1 for the faience relief facing either side of the counter.
        n = (0,0,sign) if sign else (0,1,0)
        tangent = (1,0,0)
        def point(u, v, w):
            if sign:
                return x+u, y+sign*v, z+w*sign
            return x+u, y+w, z-v
        start = m.vertex(point(0,0,depth), uv(tile,.5,.5), n, tangent, -1)
        for k in range(segments):
            c, s = cos(tau*k/segments), sin(tau*k/segments)
            m.vertex(point(radius*c,radius*s,depth), uv(tile,.5+.5*c,.5-.5*s), n, tangent, -1)
        for i in levels:
            stride = (1, 2, 4)[i]
            for k in range(0, segments, stride):
                j = (k+stride)%segments
                m.levels[i].append((start,start+1+k,start+1+j))
                if depth:
                    a, b = tau*k/segments, tau*j/segments
                    quad(CHALK if sign else IRON,
                         point(radius*cos(a),radius*sin(a),0), point(radius*cos(b),radius*sin(b),0),
                         point(radius*cos(b),radius*sin(b),depth), point(radius*cos(a),radius*sin(a),depth), (i,))

    def counter(z, y, w, d, upstairs):
        # The full depth load-bearing carcass surrounds the WorldBox by 4 mm.
        # Recessed back panels have kiln-fired inlays and wooden corner stiles.
        box(BOARD if upstairs else LIME, 0,y,z,w+.008,1.096,d+.008,bottom=False,top=False)
        box(STONE, 0,y+1.096,z,w+.068,.088,d+.068)
        box(WALNUT if upstairs else LIME, 0,y,z,w+.042,.134,d+.042,MID,bottom=False)
        box(OAK if upstairs else STONE, 0,y+.134,z,w+.053,.035,d+.053,MID)
        box(HONEY if upstairs else BLUE, 0,y+.86,z,w+.026,.196,d+.026,top=False,bottom=False)
        for h in (.84, 1.054):
            box(WALNUT, 0,y+h,z,w+.041,.042,d+.041,MID)
        for side in (-1, 1):
            face = z+side*d*.5
            for x in (-w*.5+.057, w*.5-.057):
                box(OAK,x,y+.169,face+side*.014,.102,.681,.038,MID)
                for h in (.21,.79):
                    box(IRON,x,y+h,face+side*.034,.016,.016,.007,NEAR)
            for x in (-w*.27, 0, w*.27):
                r = .249 if x == 0 else .19
                disc(SUN if upstairs == (x == 0) else ROSE, x,y+.509,face+side*.003,r,.026,
                     sign=side,segments=24)
            # Narrow stone framing on each end.
            box(OAK, side*(w/2+.011),y+.17,z,.024,.68,.069,MID)
            box(IRON, side*(w/2+.025),y+.51,z,.01,.054,.072,NEAR)

    # Reuse seam vertices and whole profile rings across the three index levels.
    # Values are radius, elevation measured from the supporting surface.
    bottle = [( .55,0),(.55,.065),(.82,.18),(1,.48),(.94,.63),(.40,.81),
              (.33,.93),(.43,.965),(.42,1),(.26,1),(.25,.87)]
    bowl = [(.43,0),(.43,.12),(.75,.4),(1,.91),(1,1),(.9,.98),(.66,.49),(.35,.25)]
    jar = [(.7,0),(.7,.065),(.96,.41),(1,.65),(.83,.82),(.61,.91),
           (.72,.94),(.71,1),(.56,1),(.53,.86)]
    plate = [(.57,0),(.6,.15),(.91,.42),(1,.84),(1,1),(.88,.9),(.6,.37)]

    def pot(tile, x, y, z, radius, height, shape, *, far=False, segments=12, stack=False):
        if shape is bottle:
            cut = [0,3,5,8,10]
        elif shape is jar:
            cut = [0,3,5,7,9]
        elif shape is plate:
            cut = [0,2,3,4,5,6]
        else:
            cut = [0,4,len(shape)-1]
        top = 4 if shape is bowl or shape is plate else len(shape)-3
        base = len(m.vertices)
        for j, (r, h) in enumerate(shape):
            dr, dh = sub(shape[min(j+1,len(shape)-1)],shape[max(0,j-1)])
            for k in range(segments+1):
                a = tau*k/segments
                s,c = sin(a), cos(a)
                p = (x+radius*r*s,y+height*h,z+radius*r*c)
                m.vertex(p,uv(tile,k/segments,1-h), (s*height*dh,-radius*dr,c*height*dh), (c,0,-s), -1)
        _, last_h = shape[-1]
        center = m.vertex((x,y+height*last_h,z), uv(tile,.5,.5), (0,1,0), (1,0,0), -1)
        for i, rings in enumerate([range(len(shape)),cut,[0,3,top]]):
            if i == 2 and not far:
                break
            stride = (1,2,3)[i]
            for k in range(0,segments,stride):
                for a,b in zip(rings,rings[1:]):
                    lo,hi = base+a*(segments+1)+k,base+b*(segments+1)+k
                    m.levels[i].extend(((lo,lo+stride,hi),(hi,lo+stride,hi+stride)))
                if not stack:
                    rim = base+rings[-1]*(segments+1)+k
                    m.levels[i].append((center,rim,rim+stride))
        return y+height*last_h

    def handle(x,y,z,r,h,side,tile):
        # A pulled loop, pressed back into the neck and shoulder of a thrown bottle.
        path = [(.315,.89),(.70,.927),(1.04,.885),(1.22,.792),
                (1.22,.69),(1.12,.601),(.961,.537)]
        # Use a radial cross-section perpendicular to the local path.
        def ring(j):
            u,v = path[j]
            du,dv = sub(path[min(j+1,len(path)-1)],path[max(j-1,0)])
            ux,uy = side*du*r,dv*h
            f = .013/(ux*ux+uy*uy)**.5
            return [(x+side*u*r-d*uy*f,y+v*h+d*ux*f,z+e*.014)
                    for d,e in ((1,-1),(1,1),(-1,1),(-1,-1))]
        for k in range(len(path)-1):
            a,b = ring(k),ring(k+1)
            for j in range(4):
                quad(tile,a[j-1],a[j],b[j],b[j-1],MID)

    for key,z,y,w,d in COUNTERS:
        counter(z,y,w,d,key=='loggia')

    # Rear credenza and the plank back carry separate, fully embedded solids.
    box(WALNUT, 0,0,BENCH,4.416,.842,1.016,bottom=False,top=False)
    box(STONE, 0,.842,BENCH,4.46,.092,1.06)
    box(BOARD, 0,.934,BACK,4.36,1.454,.132, bottom=False)
    box(OAK, 0,2.388,-6.451,4.422,.064,.544)
    for k in range(5):
        cx = (k-2)*.864
        box(OAK,cx,.083,-5.673,.808,.676,.049,MID)
        box(BOARD,cx,.152,-5.637,.68,.527,.025,MID)
        for dx in (-.351,.351):
            box(WALNUT,cx+dx,.134,-5.636,.034,.56,.042,NEAR)
        box(IRON,cx,.569,-5.61,.183,.035,.038,MID)
        for h in (.162,.607):
            box(IRON,cx-.378,h,-5.638,.081,.047,.03,NEAR)

    # Dresser uprights, two deep shelf bays, open central niche over the wheel.
    for x in (-2.125,-.778,.778,2.125):
        box(OAK,x,.934,-6.372,.087,1.454,.453)
        box(WALNUT,x,.942,-6.356,.126,.112,.48,MID)
    for side in (-1,1):
        for h in (1.376,1.861):
            box(OAK,1.451*side,h,-6.375,1.277,.052,.457)
            box(WALNUT,1.451*side,h,-6.146,1.277,.024,.025,MID)
    box(OAK,0,1.861,-6.375,1.478,.052,.457)

    # Glazed pitchers, storage jars and nested glazed service ware.
    for x,t,h,r,s in [
            (-1.84,SEA,.394,.153,bottle),(-1.48,INDIGO,.31,.16,jar),(-1.10,CLAY,.38,.16,jar),
            (-.53,AMBER,.33,.13,bottle),(-.21,INDIGO,.39,.148,bottle),(.22,SEA,.313,.14,jar),
            (.55,CLAY,.237,.105,jar),(1.04,INDIGO,.35,.146,bottle),(1.4,AMBER,.345,.142,bottle),
            (1.84,SEA,.418,.177,jar)]:
        pot(t,x,1.913,-6.368,r,h,s,far=True)
        if s is bottle and x in (-1.84,-.53,1.04,1.4):
            handle(x,1.913,-6.368,r,h,-1 if x<0 else 1,CHALK if t==INDIGO else CLAY)

    for x,h in [(-1.085,.934),(-1.84,1.428),(1.77,1.428),(1.112,.934)]:
        for index in range(4):
            h = pot((INDIGO, SEA, CHALK, INDIGO)[index],x,h,-6.355,.178,.065,plate,stack=index<3)

    for x,t,h,r,s in [
            (-1.822,AMBER,.325,.166,jar),(-1.45,INDIGO,.355,.141,bottle),
            (-1.391,SEA,.343,.142,bottle),(-1.02,SEA,.302,.13,bottle),
            (1.1,CLAY,.362,.151,jar),(1.45,CLAY,.212,.133,bowl),
            (1.54,AMBER,.367,.145,bottle),(1.875,INDIGO,.244,.145,bowl)]:
        shelf = 1.428 if -1.40 < x < 1.5 else .934
        pot(t,x,shelf,-6.357,r,h,s,far=True)

    # Hand wheel, a wet unfired vessel and slip bowls on the bench.
    disc(IRON, -.21,.934,-6.115,.193,.085,levels=ALL,segments=24)
    disc(IRON,-.21,1.019,-6.115,.315,.046,levels=ALL,segments=24)
    pot(CLAY,-.21,1.065,-6.115,.165,.313,jar,far=True,segments=24)
    pot(CHALK,-.694,.934,-5.961,.134,.119,bowl)
    pot(SEA,1.14,.934,-5.924,.135,.125,bowl)
    pot(CLAY,1.493,.934,-5.926,.129,.114,bowl)
    pot(AMBER,-1.689,.934,-5.963,.149,.158,bowl)
    pot(INDIGO,.424,.934,-6.368,.112,.188,jar)
    # Brush ferrules and stained tips emerge from the open jar.
    for i, dx in enumerate([-.037,.004,.033]):
        x = .424+dx
        z = -6.363+(.018 if i==1 else -.012)
        h = 1.326+i*.042
        box(OAK,x,1.093,z,.015,h-1.093,.017,MID)
        box(IRON,x,h,z,.027,.039,.022,NEAR)
        box((SEA,CHALK,CLAY)[i],x,h+.039,z,.032,.054,.024,NEAR)
    for i in range(3):
        box(OAK,.519,.934,-5.864-i*.056,.28+i*.06,.024,.03,NEAR)
    return m


def objects():
    yield dict(id='ceramica-bottega', name='Ceramica | Bottega della Fornace', kind='mesh',
               assetId=NAME, position=list(ORIGIN), rotationDegrees=[0,0,0], scale=[1,1,1])

    def solid(key, z, y, w, h, d, texture):
        return dict(id=f'ceramica-{key}-core', name=f'Ceramica | {key.capitalize()}', kind='box',
                    position=[ORIGIN[0],round(y+h/2,4),round(ORIGIN[2]+z,4)],
                    halfExtents=[w/2,h/2,d/2], blocksMovement=True,
                    textureAssetId='tex_acg_'+texture+'_basecolor',textureTiling=2)

    for key,z,y,w,d in COUNTERS:
        yield solid(key,z,y,w,1.18,d,'limestone_check')
    yield solid('tornio',BENCH,0,4.4,.93,1.,'wood_parquet')
    yield solid('credenza',BACK,.93,4.34,1.455,.088,'wood_parquet')


def validate(mesh):
    import numpy as np
    counts = [len(t) for t in mesh.levels]
    if not (counts[0]>counts[1]>counts[2] and all(x<y for x,y in zip(counts,(16000,6000,750)))):
        raise ValueError(f'Unexpected workshop LOD budgets {counts}')
    positions, normals, coords, tangents = (np.asarray(v) for v in zip(*mesh.vertices))
    if (len(positions)>65535 or not all(np.isfinite(v).all() for v in (positions,normals,coords,tangents))
            or coords.min()<0 or coords.max()>1):
        raise ValueError('Invalid workshop vertex stream')
    for triangles in mesh.levels:
        ids = np.asarray(triangles)
        a,b,c = positions[ids].transpose(1,0,2)
        cross = np.cross(b-a,c-a)
        if (np.any(np.linalg.norm(cross,axis=1)<1e-8)
                or np.any((cross*normals[ids].mean(axis=1)).sum(axis=1)<=0)):
            raise ValueError('Degenerate or inverted workshop triangle')
        points = positions[ids.ravel()]
        ground, upper = points[points[:,1]<3], points[points[:,1]>=3]
        for group, floor, limit in [(ground,0,3.3),(upper,3.24,-5.30)]:
            if (abs(group[:,1].min()-floor)>1e-6 or np.max(np.abs(group[:,0]))>2.98
                    or group[:,2].max()>limit or group[:,2].min()<-6.8):
                raise ValueError('Workshop extends beyond its footprint')
        for _, z,y,w,d in COUNTERS:
            counter = points[np.abs(points[:,2]-z)<d/2+.1]
            counter = counter[(counter[:,1]>=y) & (counter[:,1]<y+1.3)]
            if abs(counter[:,1].min()-y)>1e-6 or abs(counter[:,1].max()-y-1.18)>.005:
                raise ValueError('Counter disconnected from the floor or cover solid')
    return counts


def pave(m):
    """Continue exterior stone through two thresholds into a fired-clay workshop.

    The perimeter follows the stairs. The tiled walking surface is 3 to 6 mm
    above the same contact plane as the original street.
    """
    from random import Random
    rng = Random(19770219)

    def tile(index, x0, x1, z0, z1, y, tiers, chamfer=0., crop=False):
        if chamfer:
            c = chamfer
            corners = [(x0+c,z1),(x1-c,z1),(x1,z1-c),(x1,z0+c),
                       (x1-c,z0),(x0+c,z0),(x0,z0+c),(x0,z1-c)]
        else:
            corners = [(x0,z1),(x1,z1),(x1,z0),(x0,z0)]
        a = b = 0.
        span = 1.
        if crop:
            a,b,span = rng.uniform(0,.29),rng.uniform(0,.29),rng.uniform(.52,.70)
        start = len(m.vertices)
        for x,z in corners:
            u = (x-x0)/(x1-x0)*span+a
            v = (z-z0)/(z1-z0)*span+b
            uv = ((index%4*256+6.5+243*u)/1024, (index//4*256+6.5+243*v)/1024)
            m.vertex((x,y,z),uv,(0,1,0),(1,0,0),-1)
        for lod in tiers:
            m.levels[lod].extend((start,start+j,start+j+1) for j in range(1,len(corners)-1))

    def panel(x0,x1,z0,z1,nx,nz,central=False):
        # Exposed grout and simplified distant face are never coplanar.
        tile(IRON,x0,x1,z0,z1,.003,MID)
        tile(LIME if central else COTTO,x0,x1,z0,z1,.005,(2,))
        dx, dz = (x1-x0)/nx, (z1-z0)/nz
        for j in range(nz):
            for i in range(nx):
                x,z = x0+dx*i,z0+dz*j
                border = central and (i in (0,nx-1) or j in (0,nz-1))
                if border:
                    material = ROSE if i in (0,nx-1) and j in (0,nz-1) else CLAY
                else:
                    if central:
                        material = rng.choice((LIME,LIME,LIME,STONE))
                    elif min(nx,nz)==1:
                        material = LIME
                    elif i in (0,nx-1) or j in (0,nz-1):
                        material = CLAY
                    elif i in (1,nx-2) or j in (1,nz-2):
                        material = ROSE if i in (1,nx-2) and j in (1,nz-2) else LIME
                    else:
                        material = COTTO
                bounds = (x+.004,x+dx-.004,z+.004,z+dz-.004,rng.uniform(.005,.006))
                if central and not border:
                    tile(material,*bounds,NEAR,.051,True)
                    tile(material,*bounds,(1,),crop=True)
                    if i>1 and j>1:
                        # Blue and amber cabochons sit in the clipped corners.
                        k = AMBER if (i+j)%6==0 else SEA
                        start = len(m.vertices)
                        for u,v in ((0,1),(1,0),(0,-1),(-1,0)):
                            uv = ((k%4*256+128+28*u)/1024,(k//4*256+99+19*v)/1024)
                            m.vertex((x+.05*u,.005,z+.05*v),uv,(0,1,0),(1,0,0),-1)
                        m.levels[0].extend(((start,start+1,start+2),(start,start+2,start+3)))
                else:
                    tile(material,*bounds,MID,crop=(material!=ROSE))

    panel(-3.08,3.08,-3.20,4,14,16,True)
    panel(-5.84,5.84,-7.34,-3.20,24,9)
    panel(-5.84,5.84,4,7.31,24,7)
    panel(-1.60,1.60,7.31,7.77,7,1)
    panel(5.84,6.24,4.45,7.15,1,6)
    return m



def cook(root, output):
    sys.path.insert(0,str(root/'tools/assets/aurelia'))
    from approdo import pack
    from approdo_geometry import Surface, cross, sub
    mesh = build(Surface,cross,sub)
    validate(mesh)
    pave(mesh)
    counts = [len(t) for t in mesh.levels]
    if not all(n < cap for n, cap in zip(counts, (16000,6000,750))):
        raise ValueError(f'Paved workshop exceeds budget {counts}')
    material = dict(name='Ceramica | Maiolica, argilla e noce',
                    pbrMetallicRoughness=dict(baseColorTexture={'index':0},
                        metallicRoughnessTexture={'index':2},metallicFactor=0),
                    normalTexture={'index':1},occlusionTexture={'index':2})
    spec = dict(materials=[material],textures=[{'source':i} for i in range(3)],
                images=[dict(mimeType='image/jpeg' if i==0 else 'image/png',bufferView=i) for i in range(3)])
    raw, dimensions = pack(NAME,spec,atlas(),[mesh])
    path = Path('assets/generated/aurelia')/(NAME+'.glb')
    meta = dict(id=NAME,source=SCRIPT,export=path.as_posix(),category='environment',scale_meters=True,
                runtime_up_axis='Y',gameplay_forward_axis='+Z',origin='Fornace centre at courtyard floor',
                dimensions_m=dimensions,collision='visual_only',sockets=[],triangles=counts[0],
                index_lod_triangles=counts,lods=[NAME+f'_lod{i}' for i in range(3)],
                texture_sizes=[[1024,1024]]*3,license='Original Nemisis artwork',external_assets=[],
                sha256=sha256(raw).hexdigest())
    row = dict(id=NAME,kind='mesh',source=SCRIPT,cooked=path.as_posix(),streamable=True,priority=51,
               estimated_bytes=len(raw),tags=['environment','aurelia','original','pbr',
                                             'object:Market','category:Architecture/Market'])
    delta = dict(rows=[row],add=list(objects()),replace={},remove=[])
    (output/path).parent.mkdir(parents=True,exist_ok=True)
    (output/path).write_bytes(raw)
    (output/path).with_suffix('.metadata.json').write_bytes((json.dumps(meta,indent=2)+'\n').encode())
    (output/'delta.json').write_bytes((json.dumps(delta,indent=2)+'\n').encode())
    print(NAME, counts, dimensions, len(raw), meta['sha256'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    args = parser.parse_args()
    cook(args.source_root,args.output_root)
