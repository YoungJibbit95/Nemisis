"""Aurelia Belvedere colonnade, in metres and Y-up, cooked from original Portici artwork."""
import argparse
from hashlib import sha256
import json
from math import cos, sin, pi
from pathlib import Path
import sys

NAME = 'env_aur_loggiato_belvedere'
SCRIPT = 'tools/assets/aurelia/loggiato.py'
ORIGIN = (-76.6, 0, 12)
POSTS = (-2.9, 0, 2.9)
SIDES = (-1.76, 1.76)
FLOOR = .0602


def build(Surface, cross, sub):
    class Masonry(Surface):
        def quad(self, tile, p, q, r, s, levels=(0,1,2)):
            tangent = sub(q,p)
            normal = cross(tangent,sub(s,p))
            base = len(self.vertices)
            uv = (((tile%4+.025)/4,(tile//4+.975)/4),
                  ((tile%4+.975)/4,(tile//4+.975)/4),
                  ((tile%4+.975)/4,(tile//4+.025)/4),
                  ((tile%4+.025)/4,(tile//4+.025)/4))
            for v,t in zip((p,q,r,s),uv):
                self.vertex(v,t,normal,tangent,-1)
            for level in levels:
                self.levels[level].extend(((base,base+1,base+2),(base,base+2,base+3)))

        def box(self,tile,x0,x1,y0,y1,z0,z1,levels=(0,1,2)):
            self.quad(tile,(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1),levels)
            self.quad(tile,(x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0),levels)
            self.quad(tile,(x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1),levels)
            self.quad(tile,(x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0),levels)
            self.quad(tile,(x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0),levels)
            self.quad(tile,(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1),levels)

        def wedge(self,tile,cx,cy,inner,outer,z0,z1,a,b,levels):
            poly=[(cx+inner*cos(a),cy+inner*sin(a)),
                  (cx+outer*cos(a),cy+outer*sin(a)),
                  (cx+outer*cos(b),cy+outer*sin(b)),
                  (cx+inner*cos(b),cy+inner*sin(b))]
            front=[(x,y,z1) for x,y in poly]
            back=[(x,y,z0) for x,y in poly]
            self.quad(tile,*front,levels)
            self.quad(tile,*reversed(back),levels)
            # Adjacent wedge ends touch. Keep just the curved intrados and extrados.
            for i in (1,3):
                j=(i+1)%4
                self.quad(tile,back[i],back[j],front[j],front[i],levels)

    m=Masonry()
    for x in POSTS:
        for z in SIDES:
            # A flush plinth covers the support box on all four sides.
            m.box(4,x-.22,x+.22,FLOOR-.012,FLOOR+.075,z-.22,z+.22)
            m.box(3,x-.205,x+.205,FLOOR+.075,.34,z-.205,z+.205)
            m.box(3,x-.195,x+.195,.34,2.38,z-.195,z+.195)
            m.box(4,x-.205,x+.205,2.38,2.49,z-.205,z+.205)
            m.box(3,x-.22,x+.22,2.49,2.59,z-.22,z+.22)
            m.box(4,x-.22,x+.22,.31,.34,z-.22,z+.22,(0,1))
            # Mortar joints and a stone collar give the piers a human scale.
            for y in (.70,1.08,1.46,1.84,2.22):
                m.box(4,x-.199,x+.199,y,y+.009,z-.199,z+.199,(0,))
            for y in (2.43,2.54):
                m.box(12,x-.218,x+.218,y,y+.023,z-.223,z-.204,(0,1))
                m.box(12,x-.218,x+.218,y,y+.023,z+.204,z+.223,(0,1))
    for z in SIDES:
        for x in (-1.45,1.45):
            # Arch geometry is separately tessellated at each distance.
            for tier,count in ((0,14),(1,8),(2,4)):
                for i in range(count):
                    a=i*pi/count
                    b=(i+1)*pi/count
                    m.wedge(3 if i%4 else 4,x,2.52,1.255,1.43,z-.185,z+.185,a,b,(tier,))
        m.box(4,-3.15,3.15,3.94,4.045,z-.23,z+.23)
        m.box(3,-3.15,3.15,4.045,4.135,z-.25,z+.25)
    # Cross ties and an open timber lattice shade the passage with visible sky.
    for x in POSTS:
        m.box(5,x-.12,x+.12,4.11,4.19,-1.98,1.98)
        for z in SIDES:
            m.box(13,x-.14,x+.14,4.15,4.22,z-.19,z+.19,(0,))
    for i in range(25):
        x=-3.0+i*.25
        levels=(0,1,2) if i%4==0 else (0,1) if i%2==0 else (0,)
        m.box(5,x-.035,x+.035,4.24,4.335,-1.94,1.94,levels)
    # Narrow longitudinal battens are visible from either end.
    for z in (-1.18,0,1.18):
        m.box(5,-3.15,3.15,4.18,4.245,z-.045,z+.045)
    return m


def objects():
    out=[dict(id='loggiato-belvedere',name='Loggiato | Belvedere',kind='mesh',
              position=list(ORIGIN),assetId=NAME,rotationDegrees=[0,0,0],scale=[1,1,1])]
    for i,x in enumerate(POSTS):
        for j,z in enumerate(SIDES):
            low,high=FLOOR-.01,2.58
            out.append(dict(id=f'loggiato-belvedere-pier-{i}-{j}',name='Loggiato | Pilastro',
                kind='box',position=[round(ORIGIN[0]+x,4),(low+high)/2,ORIGIN[2]+z],
                halfExtents=[.185,(high-low)/2,.185],blocksMovement=True,
                textureAssetId='tex_acg_limestone_check_basecolor',textureTiling=2))
    return out


def cook(root, output):
    sys.path.insert(0,str(root/'tools/assets/aurelia'))
    from approdo import pack
    from approdo_geometry import Surface, cross, sub
    from portici_material import atlas
    m=build(Surface,cross,sub)
    colors=atlas()
    material=dict(name='Loggiato | Pietra e legno',
        pbrMetallicRoughness=dict(baseColorTexture={'index':0},metallicRoughnessTexture={'index':2},metallicFactor=0),
        normalTexture={'index':1},occlusionTexture={'index':2})
    spec=dict(materials=[material],textures=[{'source':i} for i in range(3)],
              images=[dict(mimeType='image/jpeg' if i==0 else 'image/png',bufferView=i) for i in range(3)])
    raw,dimensions=pack(NAME,spec,colors,[m])
    path=Path('assets/generated/aurelia')/(NAME+'.glb')
    (output/path).parent.mkdir(parents=True,exist_ok=True)
    (output/path).write_bytes(raw)
    counts=[len(s) for s in m.levels]
    assert counts[0]>counts[1]>counts[2] and all(x<y for x,y in zip(counts,(12000,5000,1800)))
    meta=dict(id=NAME,source=SCRIPT,export=path.as_posix(),category='environment',scale_meters=True,
        runtime_up_axis='Y',gameplay_forward_axis='+Z',origin='Belvedere centre at park ground level',
        dimensions_m=dimensions,collision='visual_only',sockets=[],triangles=counts[0],
        index_lod_triangles=counts,lods=[NAME+f'_lod{i}' for i in range(3)],
        texture_sizes=[[1024,1024]]*3,license='Original Nemisis artwork',external_assets=[],sha256=sha256(raw).hexdigest())
    (output/path).with_suffix('.metadata.json').write_bytes((json.dumps(meta,indent=2)+'\n').encode())
    row=dict(id=NAME,kind='mesh',source=SCRIPT,cooked=path.as_posix(),streamable=True,priority=51,
             estimated_bytes=len(raw),tags=['environment','aurelia','original','pbr',
                                            'object:Architecture','category:Architecture/Facades'])
    delta=dict(rows=[row],add=objects(),replace={},remove=[])
    (output/'delta.json').write_bytes((json.dumps(delta,indent=2)+'\n').encode())
    print(NAME,counts,dimensions,len(raw),meta['sha256'])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    args=parser.parse_args()
    cook(args.source_root,args.output_root)
