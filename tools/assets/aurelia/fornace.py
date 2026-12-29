"""Cook Fornace's open cortile, two stair flights and pottery loggia in metres.

The plan uses X relative to the centre line, Y up, and the street's Z datum.
The mesh origin is (-40,0,-17). Existing street paving carries the ground floor.
"""
import argparse
from hashlib import sha256
import json
from math import cos, sin, pi, dist
from pathlib import Path
import sys

NAME = 'env_aur_fornace'
SCRIPT = 'tools/assets/aurelia/fornace.py'
ORIGIN = (-40, 0, -17)
STONE = 'tex_acg_limestone_check_basecolor'
LIME = 'tex_thd_aur_clay_plaster_basecolor'
ALL, MID, CLOSE = (0, 1, 2), (0, 1), (0,)


def plan():
    # A None tile designates an exposed, textured WorldBox. All other cores
    # sit just inside their finish and never supply a second visible surface.
    yield 'vic-fornace-core', 0, (-6.24, 6.24, 0, 14.3, -24.77, -24.34)
    yield 'portale-w', 0, (-6.24, -1.60, 0, 3.08, -9.69, -9.23)
    yield 'portale-e', 0, (1.60, 6.24, 0, 3.08, -9.69, -9.23)
    yield 'portale-key', 3, (-1.6, 1.6, 2.92, 3.08, -9.69, -9.23)
    yield 'portale-top', 0, (-6.24, 6.24, 3.08, 14.3, -9.69, -9.23)
    yield 'ombra', 5, (-5.84, 5.84, 2.96, 3.22, -12.64, -9.69)
    yield 'loggia', 4, (-5.84, 5.84, 2.955, 3.24, -24.34, -20.2)
    yield 'parapetto', 1, (-3.28, 3.28, 3.24, 4.12, -20.45, -20.2)
    yield 'galleria', 5, (-5.84, 5.84, 6.30, 6.52, -24.34, -20.2)
    yield 'ala-nord', 1, (-5.84,5.84,6.52,14.30,-24.34,-20.79)
    yield 'ala-sud', 1, (-5.84,5.84,3.22,14.30,-13.21,-9.69)
    for side, s in (('w', -1), ('e', 1)):
        a,b = sorted((s*3.1,s*5.84))
        yield side+'-ala', 1, (a,b,6.52,14.30,-20.79,-13.21)
        a,b = sorted((s*3.08,s*3.32))
        yield side+'-colonna', 3, (a,b,4.12,6.30,-20.45,-20.2)
        lo, hi = sorted((s*5.84, s*6.24))
        # The paired loggia windows have unglazed openings for a real firing line.
        yield side+'-davanzale', 0, (lo, hi, 0, 4.13, -24.34, -12.55)
        yield side+'-spalla', 0, (lo, hi, 4.13, 5.99, -24.34, -22.86)
        yield side+'-pilastro', 0, (lo, hi, 4.13, 5.99, -20.04, -9.69)
        yield side+'-piani', 0, (lo, hi, 5.99, 14.3, -24.34, -9.69)
        if side == 'w':
            yield 'w-bottega', 0, (lo, hi, 0, 4.13, -12.55, -9.69)
        else:
            yield 'e-porta', 0, (lo, hi, 0, 2.9, -9.85, -9.69)
            yield 'e-arco', 0, (lo, hi, 2.9, 4.13, -12.55, -9.69)
        for i in range(18):
            top, z = (i+1)*.18, -13-i*.40
            x0, x1 = sorted((s*3.32, s*5.84))
            yield f'scala-{side}-{i+1:02}', None, (x0, x1, 0, top, z-.4, z)
            a, b = sorted((s*3.08, s*3.32))
            yield f'sponda-{side}-{i+1:02}', 1, (a, b, 0, top+.85, z-.4, z)


def objects():
    yield dict(id='vic-fornace', name='Piazza | Fornace', kind='mesh', position=list(ORIGIN),
               rotationDegrees=[0, 0, 0], scale=[1, 1, 1], assetId=NAME)
    for key, tile, (l, r, b, t, n, f) in plan():
        assert r>l and t>b and f>n, key
        # Conceal the structure along the normal of wide surfaces. Keep the
        # ends flush where the masonry abuts a neighbouring panel.
        dx = dy = dz = 0 if tile is None else .004
        if key in ('vic-fornace-core','ala-sud','ala-nord','portale-top'):
            dz=.042
        elif key.endswith(('-pilastro','-piani','-ala')):
            dx=.042
        elif key in ('ombra','galleria'):
            dy=.042
        elif key=='loggia':
            dy=0  # The fired tile finish is 3 mm above the structural deck.
        pos = (-40+(l+r)/2, (b+t)/2, (n+f)/2)
        half = ((r-l)/2-dx, (t-b)/2-dy, (f-n)/2-dz)
        yield dict(id=key if key.startswith('vic-') else 'fornace-'+key,
                   name='Fornace | '+key, kind='box', blocksMovement=True,
                   position=[round(v,5) for v in pos], halfExtents=[round(v,5) for v in half],
                   textureAssetId=LIME if tile==0 else STONE, textureTiling=2)


def build(Surface, cross, sub):
    class Shell(Surface):
        side = 0
        def face(self, tile, points, levels=ALL):
            if self.side:
                points = [((z+17,y,-17-x),(-x,y,-34-z),(-z-17,y,x-17))[self.side-1] for x,y,z in points]
            # Break up long planar wall runs in metre-sized plaster panels.
            # At grazing angles a single triangle spanning a whole facade
            # also loses depth precision against the concealed WorldBox.
            p,q,r,s=points
            if tile in (0,1,5,4) and min(dist(p,q),dist(p,s))>.48 and abs(p[1]-q[1]) < 1e-6 and abs(s[1]-r[1]) < 1e-6:
                nu,nv=max(1,round(dist(p,q)/2.52)),max(1,round(dist(p,s)/2.72))
                if nu*nv>1:
                    if 2 in levels:
                        self.panel(tile,points,(2,))
                        levels=tuple(i for i in levels if i!=2)
                    if not levels:
                        return
                    def at(i,j):
                        return tuple(a+(b-a)*i/nu+(c-a)*j/nv for a,b,c in zip(p,q,s))
                    for i in range(nu):
                        for j in range(nv):
                            quad=(at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1))
                            self.panel(tile,quad,levels,i%2,j%2)
                    return
            self.panel(tile,points,levels)

        def panel(self,tile,points,levels,flip_u=False,flip_v=False):
            p, q, _, s = points
            u = sub(q, p)
            normal = cross(u, sub(s, p))
            if flip_u:
                u=tuple(-v for v in u)
            base = len(self.vertices)
            for (x,y,z), (a,b) in zip(points, ((0,1),(1,1),(1,0),(0,0))):
                if flip_u: a=1-a
                if flip_v: b=1-b
                uv = ((tile%4+.025+.95*a)/4, (tile//4+.025+.95*b)/4)
                self.vertex((x,y,z+17),uv,normal,u,1 if flip_u!=flip_v else -1)
            for level in levels:
                self.levels[level].extend(((base,base+1,base+2),(base,base+2,base+3)))

        def box(self,tile,l,r,b,t,n,f,levels=ALL,faces='FBLRTD'):
            if 'F' in faces: self.face(tile,((l,b,f),(r,b,f),(r,t,f),(l,t,f)),levels)
            if 'B' in faces: self.face(tile,((r,b,n),(l,b,n),(l,t,n),(r,t,n)),levels)
            if 'L' in faces: self.face(tile,((l,b,n),(l,b,f),(l,t,f),(l,t,n)),levels)
            if 'R' in faces: self.face(tile,((r,b,f),(r,b,n),(r,t,n),(r,t,f)),levels)
            if 'T' in faces: self.face(tile,((l,t,f),(r,t,f),(r,t,n),(l,t,n)),levels)
            if 'D' in faces: self.face(tile,((l,b,n),(r,b,n),(r,b,f),(l,b,f)),levels)
    m = Shell()
    for key, tile, bounds in plan():
        if tile is None:
            continue
        if key in ('ala-nord','ala-sud','w-ala','e-ala'):
            faces={'ala-nord':'F','ala-sud':'BD','w-ala':'RD','e-ala':'LD'}[key]
            m.box(tile,*bounds,faces=faces)
        elif key == 'loggia':
            m.box(tile,-5.84,5.84,2.95,3.243,-24.34,-20.2,faces='FLRBD')
        elif key=='vic-fornace-core':
            m.box(tile,*bounds,faces='FBLR')
        elif key=='portale-top':
            m.box(tile,*bounds,faces='FBLR')
        elif key.endswith('-piani'):
            m.box(tile,*bounds,faces='LRD')
        elif key.endswith(('-davanzale','-pilastro','-spalla','-bottega')):
            a,b,y,t,z,f=bounds
            m.box(tile, a if a<0 else a-.043, b if b>0 else b+.043, y,t,z,f,faces='LRFTB')
        elif key.startswith('sponda-'):
            m.box(tile,*bounds,faces='FLRT')
        else:
            m.box(tile,*bounds)
    detail(m)
    ornament(m)
    return m


def arch(m, x, r, spring, rise, top, n, f):
    """Segmental lime arch with recessed soffit, independent cut-stone ring."""
    for level,count in enumerate((13,7,5)):
        for i in range(count):
            def points(j):
                a = pi*j/count
                u,v = cos(a),sin(a)
                return (x+r*u, spring+rise*v), (x+(r+.16)*u, spring+(rise+.16)*v)
            (a,b), (c,d) = points(i)
            (e,g), (h,k) = points(i+1)
            index=(level,)
            m.face(1,((e,g,f),(a,b,f),(a,top,f),(e,top,f)),index)
            m.face(1,((a,b,n),(e,g,n),(e,top,n),(a,top,n)),index)
            m.face(3,((e,g,n),(a,b,n),(a,b,f),(e,g,f)),index)
            key = i == count//2
            y = f+(.10 if key else .055)
            mat = 4 if key or (i%4==0 and level==0) else 3
            m.face(mat,((e,g,y),(a,b,y),(c,d,y),(h,k,y)),index)
            m.face(mat,((e,g,f),(a,b,f),(a,b,y),(e,g,y)),index)
            m.face(mat,((h,k,y),(c,d,y),(c,d,f),(h,k,f)),index)


def window(m,x,b,z,code,inside=False):
    """Dark return, painted six-light sash, two leaves set back from the sill."""
    width=.48 if inside else .56
    t=b+(1.40 if inside else 1.68)
    l,r=x-width,x+width
    m.box(9+code%2,l,r,b,t,z,z+.016,faces='F')
    m.box(4,l-.13,r+.13,b-.09,b,z,z+.24,faces='FLRTD')
    m.box(3,l-.105,r+.105,t,t+.105,z,z+.13,MID,'FLRTD')
    for s in (-1,1):
        a,bx=sorted((x+s*width,x+s*(width+.1)))
        m.box(3,a,bx,b,t,z,z+.105,MID,'FLR')
        if not inside and code%6!=1:
            # One drawn shutter, or a pair with dark side reveals.
            closed=code%5==2 and s>0
            u=x+s*(width+.10)
            v=x+s*(.05 if closed else width+.51)
            a,bx=sorted((u,v))
            m.box(6+int(code%7==3),a,bx,b+.025,t-.025,z,z+.136,
                  faces='F')
            m.box(5,a,bx,b+.025,t-.025,z,z+.136,MID,'LRTD')
            if not closed:
                m.box(13,a,bx,b+.14,b+.174,z+.135,z+.15,CLOSE,'F')
    if not inside:
        m.box(5,x-.028,x+.028,b,t,z+.016,z+.065,CLOSE,'FLR')
        m.box(3,l-.15,r+.15,t+.105,t+.155,z,z+.18,CLOSE,'FLRTD')


def band(m,x0,x1,y,z,levels=MID):
    count=max(1, round((x1-x0)/.72))
    for j in range(count):
        a=x0+j*(x1-x0)/count
        b=x0+(j+1)*(x1-x0)/count
        m.box(12,a,b,y,y+.175,z,z+.01,levels,'F')


def elevations(m):
    # Side 0 faces the square, then clockwise around the centreline.
    for side in range(4):
        m.side=side
        w, depth = (7.77,6.24) if side%2 else (6.24,7.77)
        z=depth-17
        centres=(-5.8,-2.9,0,2.9,5.8) if side%2 else (-4.65,-1.55,1.55,4.65)
        for floor in range(4):
            for i,x in enumerate(centres):
                if floor==0 and side%2 and (x>2 if side==1 else x<-2):
                    continue
                window(m,x,3.83+floor*2.83,z,i+floor*5+side*7)
        for y in (3.13,6.26,14.18):
            m.box(3,-w-.12,w+.12,y,y+.12,z,z+.12,faces='FTD')
            m.box(4,-w-.08,w+.08,y-.044,y,z,z+.08,MID,'FD')
        if side in (0,2):
            for x in (-4.54,4.54):
                window(m,x,.68,z,side+int(x))
        elif side==1:
            for x in (-2.72,.42,3.08,5.91):
                window(m,x,.72,z,int(x+4))
        else:
            for x in (-3.38,3.33,5.91):
                window(m,x,.72,z,int(x+5))
        for s in (-1,1):
            # Alternating corner stones and plinths.
            for j in range(15):
                if side==1 and s<0 and j<8: continue
                a,b=sorted((s*(w-(.35 if (j+side)%2 else .49)),s*w))
                m.box(4 if j%5==0 else 3,a,b,j*.404,j*.404+.393,z,z+.044,
                      CLOSE,'FLRT')
        if side%2:
            x=4.45 if side==1 else -4.45
            m.box(3,x-1.54,x+1.54,4.08,4.16,z-.46,z+.21,faces='FBLRTD')
            m.box(3,x-1.54,x+1.54,5.97,6.13,z-.46,z+.18,faces='FBLRTD')
            for s in (-1,1):
                u=x+s*1.48
                m.box(3,u-.078,u+.078,4.15,5.98,z-.466,z+.09,faces='FLRB')
                u=x+s*1.91
                m.box(6,u-.31,u+.31,4.18,5.97,z,z+.132,faces='FLRTD')
            band(m,x-1.52,x+1.52,3.88,z)
        if side in (0,1):
            r=1.6 if side==0 else 1.35
            x=0 if side==0 else -5.8
            for s in (-1,1):
                u=x+s*(r+.09)
                m.box(3,u-.09,u+.09,0,2.18,z,z+.125,faces='FLRT')
                m.box(4,u-.104,u+.104,2.09,2.195,z,z+.166,MID,'FLRTD')
            arch(m,x,r,2.19,.67,2.92 if not side else 2.90,z-(.46 if not side else .4),z)
        if side==3:
            # Old ivy and awning use the deeper ashlar skin of the former shop.
            m.box(14,6.00,7.77,0,3.55,z,z+.284,faces='FLRT')
            m.box(4,-1.67,1.67,0,3.20,z,z+.272,faces='FLRT')
            m.box(5,-1.36,1.36,0,2.49,z+.272,z+.29,MID,'F')
            for i in range(4):
                a=-1.31+i*.66
                m.box(10,a,a+.63,.42,2.41,z+.29,z+.32,MID,'F')
            band(m,-1.32,1.32,.19,z+.295)
    m.side=0


def roof(m):
    # A hipped, open ring. The four pitches drain away from the courtyard.
    for i in range(4):
        m.side=i
        w,d=(8.11,6.58) if i%2 else (6.58,8.11)
        a,b=(3.79,3.1) if i%2 else (3.1,3.79)
        m.face(15,((-w,14.57,d-17),(w,14.57,d-17),(a,16.02,b-17),(-a,16.02,b-17)))
        m.box(2,-a,a,14.3,16.02,b-17,b-16.85,faces='B')
        m.box(5,-a-.04,a+.04,15.98,16.10,b-17.08,b-16.85,faces='FBTD')
        m.box(3,-w,w,14.30,14.57,d-17.42,d-17,faces='FD')
        m.box(5,-w,w,14.54,14.62,d-17,d-16.95,MID,'FTD')
    m.side=0
    for i,(x,z) in enumerate(((-4.55,-21.0),(4.48,-14.5),(-4.62,-15.8))):
        y=16.30-.21*i
        m.box(14,x-.37,x+.37,14.8,y,z-.32,z+.32,faces='FBLR')
        m.box(3,x-.46,x+.46,y,y+.13,z-.41,z+.41)
        for a in (x-.18,x+.18):
            m.box(2,a-.12,a+.12,y+.13,y+.44,z-.12,z+.12,faces='FBLRT')
            m.box(13,a-.15,a+.15,y+.44,y+.51,z-.15,z+.15,MID)


def detail(m):
    # The upper wings leave a real skylight over the work tables.
    elevations(m)
    roof(m)
    for i in range(4):
        m.side=i
        w, d = (3.79, 3.10) if i%2 else (3.10, 3.79)
        for floor in range(3):
            for x in (-1.49,1.49):
                window(m,x,6.99+floor*2.7,-17-d,3*floor+i,True)
        m.box(3,-w,w,6.51,6.69,-17-d,-16.88-d,faces='FTD')
    m.side=0
    # Deep rear arcade supported by the two stair cheeks.
    for s in (-1,1):
        x=s*3.2
        m.box(3,x-.156,x+.156,5.30,5.48,-20.49,-20.13,faces='FBLRTD')
        m.box(4,x-.174,x+.174,4.09,4.19,-20.50,-20.15,faces='FBLRTD')
        for i in range(18):
            y=(i+1)*.18+.85
            z=-13-i*.40
            m.box(3,x-.139,x+.139,y,y+.042,z-.4,z,faces='FLRT')
            a,b=sorted((s*3.07,s*3.08))
            m.box(12,a,b,y-.14,y-.035,z-.40,z,MID,'L' if s>0 else 'R')
    arch(m,0,3.08,5.43,.78,6.30,-20.45,-20.20)
    for s in (-1,1):
        arch(m,s*4.58,1.26,5.43,.75,6.30,-20.45,-20.20)
    arch(m,0,3.08,2.34,.53,2.95,-20.45,-20.20)
    # Sawn beams supporting the eaves and sheltered shelf.
    for j in range(11):
        x=(j-5)*1.07
        levels=MID if j%2 else ALL
        m.box(5,x-.079,x+.079,2.78,2.96,-12.95,-9.69,levels,'FLRD')
        m.box(5,x-.074,x+.074,6.14,6.30,-24.34,-20.12,levels,'FLRD')
        if abs(j-5)<3:
            m.box(5,x-.074,x+.074,2.81,2.95,-24.34,-20.45,MID,'LRD')
    m.box(3,-3.08,3.08,4.12,4.155,-20.49,-20.16,faces='FBTD')
    band(m,-3.06,3.06,3.79,-20.20)
    band(m,-5.84,5.84,3.023,-20.2)
    m.box(3,-5.84,5.84,3.181,3.243,-20.2,-20.174,faces='FTD')
    # A divided tile field avoids rescaling the floor pattern over the entire deck.
    for i in range(8):
        for j in range(3):
            x=-5.84+i*1.46
            z=-24.34+1.38*j
            m.box(14,x,x+1.46,3.237,3.243,z,z+1.38,faces='T')
    for s in (-1,1):
        x=4.46*s
        window(m,x,3.95,-24.34,int(x),True)
        window(m,x,.71,-24.34,int(x),True)
    # Stone architraves, double shutters on the inside of the front wing.
    m.side=2
    for i in (-1,1):
        window(m,i*4.54,.68,-24.31,7,True)
    for i in (-1,0,1):
        window(m,i*2.17,3.88,-20.79,2+i,True)
    band(m,-5.84,5.84,3.53,-20.79)
    m.side=0


def workshop_atlas():
    """Portici finishes plus the kiln's own brush lettering, coppi and floral tiles."""
    from io import BytesIO
    from PIL import Image, ImageDraw
    import numpy as np
    from portici_material import atlas

    layers=[np.asarray(Image.open(BytesIO(img))).copy() for img in atlas()]
    rng=np.random.default_rng(43019)
    y,x=(np.indices((256,256),dtype='f')+.5)/256
    grit=rng.standard_normal((256,256))

    def insert(cell,color,height,roughness,ao=246):
        i,j=divmod(cell,4)
        section=np.s_[i*256:(i+1)*256,j*256:(j+1)*256]
        gy,gx=np.gradient(height)
        n=np.stack((-gx,-gy,np.ones_like(gx)),axis=2)
        n/=np.linalg.norm(n,axis=2,keepdims=True)
        for layer,data in zip(layers,(color,128+127*n,
                                     np.stack(np.broadcast_arrays(ao,roughness,x*0),axis=2))):
            layer[section]=np.clip(data,0,255).astype('uint8')

    # Hand-drawn sign assembled from the kiln's own engraved letter paths.
    strokes=[
        [[(1,10),(1,0),(7,0)],[(1,5),(5,5)]],
        [[(1,2),(3,0),(5,0),(7,2),(7,8),(5,10),(3,10),(1,8),(1,2)]],
        [[(1,10),(1,0),(5,0),(7,2),(7,4),(5,6),(1,6)],[(4,6),(7,10)]],
        [[(1,10),(1,0),(7,10),(7,0)]],
        [[(0,10),(4,0),(8,10)],[(2,6),(6,6)]],
        [[(7,2),(5,0),(3,0),(1,2),(1,8),(3,10),(5,10),(7,8)]],
        [[(7,0),(1,0),(1,10),(7,10)],[(1,5),(6,5)]]]
    image=Image.new('L',(1024,256))
    draw=ImageDraw.Draw(image)
    for i,paths in enumerate(strokes):
        for path in paths:
            draw.line([(119+115*i+12*a,68+12*b) for a,b in path],fill=255,width=14,joint='curve')
    letters=np.asarray(image.resize((256,256),Image.Resampling.LANCZOS))/255.
    edge=np.minimum.reduce([(x-.04)*4,(.96-x)*4,y-.06,.94-y])
    border=(edge<.046)|((edge>.078)&(edge<.106))
    paint=np.maximum(letters,border)
    color=np.array((235.,211.,162.))+paint[...,None]*(-194,-142,-79)
    insert(11,color+grit[...,None]*5,paint*.6+grit*.035,101+grit*7)
    ridge=np.maximum(0,np.cos(x*2*pi*40))
    joint=np.mod(y*12,1)
    variation=rng.normal(0,10,(12,40))[(y*12).astype(int),(x*40).astype(int)]
    wear=variation+grit*6+ridge*18-joint*19-26*(joint<.08)
    insert(15,[159,77,52]+wear[...,None],ridge*1.12+joint*1.5+grit*.05,181+variation)

    dx,dy=(x-.5)*2,(y-.5)*2
    distance=np.hypot(dx,dy)
    angle=np.arctan2(dx,dy)
    flower=distance<.47+.19*np.cos(8*angle)
    motif=np.where(flower[...,None],[226,146,50],[233,215,179])
    motif[(distance>.72)|(distance<.21)]=[33,81,91]
    motif[(distance>.79)&(distance<.84)]=[235,204,154]
    insert(8,motif+grit[...,None]*5,.4*flower+grit*.035,91+grit*7)
    result=[]
    for i,layer in enumerate(layers):
        out=BytesIO()
        Image.fromarray(layer).save(out,'PNG' if i else 'JPEG',quality=94,subsampling=0)
        result.append(out.getvalue())
    return result


def ornament(m):
    # Plaques are set on the wall over each vaulted entrance.
    for i,x,z in ((0,0,-9.23),(1,-5.80,-10.76)):
        m.side=i
        m.box(5,x-1.11,x+1.11,3.238,3.823,z,z+.185,faces='FLRTD')
        m.box(11,x-1.06,x+1.06,3.263,3.798,z+.185,z+.20,faces='F')
        for s in (-1,1):
            u=x+s*1.40
            m.box(8,u-.218,u+.218,3.312,3.748,z,z+.14,MID,'FLRTD')
    # The dado and ceramic band continue along each sloping stair wall.
    for i,sign in ((1,1),(3,-1)):
        m.side=i
        z=-22.794
        for j in range(10):
            a,b=sign*(-4+j*.72),sign*(-4+(j+1)*.72)
            p,q=.92+j*.324,.92+(j+1)*.324
            if a>b:
                a,b,p,q=b,a,q,p
            for tile,y,h,offset in ((2,-.92,.8,.012),(12,-.12,.18,.018),(3,.06,.053,.026)):
                m.face(tile,((a,p+y,z+offset),(b,q+y,z+offset),
                             (b,q+y+h,z+offset),(a,p+y+h,z+offset)),MID)
        # Floral medallions set in local stone, above the damp zone.
        for j in range(3):
            u=sign*(-2.55+j*2.07)
            y=2.84+j*.93
            m.box(3,u-.397,u+.397,y-.397,y+.397,z,z+.05,MID,'FLRTD')
            m.box(8,u-.36,u+.36,y-.36,y+.36,z+.05,z+.06,MID,'F')
    m.side=2
    band(m,-3.04,3.04,3.81,-13.55)
    m.side=0
    for s in (-1,1):
        for i in range(3):
            x=s*(2.15+.565*i)
            m.box(8,x-.218,x+.218,1.71,2.146,-9.23,-9.208,MID,'F')
    # Panelled lime plaster protects the loggia's work wall under the joists.
    for j in range(6):
        x=-3.6+j*1.2
        m.box(14,x,x+1.2,3.24,4.35,-24.34,-24.317,MID,'F')
    band(m,-3.6,3.6,4.35,-24.317)
    m.box(5,-3.6,3.6,4.525,4.565,-24.34,-24.274,MID,'FTD')


def cook(root, output):
    sys.path.insert(0,str(root/'tools/assets/aurelia'))
    from approdo import pack
    from approdo_geometry import Surface, cross, sub
    m=build(Surface,cross,sub)
    colors=workshop_atlas()
    material=dict(name='Fornace | Intonaco, maiolica e cotto',
        pbrMetallicRoughness=dict(baseColorTexture={'index':0},metallicRoughnessTexture={'index':2},metallicFactor=0),
        normalTexture={'index':1},occlusionTexture={'index':2})
    spec=dict(materials=[material],textures=[{'source':i} for i in range(3)],
              images=[dict(mimeType='image/jpeg' if i==0 else 'image/png',bufferView=i) for i in range(3)])
    raw,dimensions=pack(NAME,spec,colors,[m])
    path=Path('assets/generated/aurelia')/(NAME+'.glb')
    (output/path).parent.mkdir(parents=True,exist_ok=True)
    (output/path).write_bytes(raw)
    counts=[len(s) for s in m.levels]
    assert counts[0]>counts[1]>counts[2] and all(x<y for x,y in zip(counts,(12216,9512,5936))), counts
    meta=dict(id=NAME,source=SCRIPT,export=path.as_posix(),category='environment',scale_meters=True,
        runtime_up_axis='Y',gameplay_forward_axis='+Z',origin='centre of court at street level',
        dimensions_m=dimensions,collision='visual_only',sockets=[],triangles=counts[0],
        index_lod_triangles=counts,lods=[NAME+f'_lod{i}' for i in range(3)],
        texture_sizes=[[1024,1024]]*3,license='Original Nemisis artwork',external_assets=[],sha256=sha256(raw).hexdigest())
    (output/path).with_suffix('.metadata.json').write_bytes((json.dumps(meta,indent=2)+'\n').encode())
    row=dict(id=NAME,kind='mesh',source=SCRIPT,cooked=path.as_posix(),streamable=True,priority=51,
             estimated_bytes=len(raw),tags=['environment','aurelia','original','pbr',
                                            'object:Architecture','category:Architecture/Facades'])
    mesh, core, *added = objects()
    delta=dict(rows=[row],add=added,replace={o['id']:o for o in (mesh,core)},remove=[])
    (output/'delta.json').write_bytes((json.dumps(delta,indent=2)+'\n').encode())
    print(NAME, counts, dimensions, len(raw), meta['sha256'])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    args=parser.parse_args()
    cook(args.source_root,args.output_root)
