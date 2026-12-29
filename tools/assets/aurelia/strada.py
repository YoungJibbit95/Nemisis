"""Cook a photographic gravel path overlay and reuse the original garden myrtle.

Run with --source-root <project> --output-root <empty directory>.
Only existing, pinned CC0 inputs are used. Coordinates are metres, Y up.
"""
import argparse
import hashlib
import io
import json
import math
from pathlib import Path
import sys

import numpy as np
from PIL import Image

ASSET = 'env_aur_strada_belvedere'
SCRIPT = 'tools/assets/aurelia/strada.py'
SOILS = ('env_aur_selva_rocky_terrain_02', 'env_aur_selva_forrest_ground_01')
PINS = ('99153848451c3b6a0f5151a3cfb6cd13e855b1df4b6b5dc466f0623d474e7431',
        '1fd042ae00c0e2564e3a0509d2882f14201a1ec1384633dea249e700651da634')
OLD = ('aur-0480','aur-0481','aur-0482','aur-0483')
START = -87.9
END = -60.05
MIDDLE = (START+END)/2
HEIGHT = .0602


def smooth(q):
    q = np.clip(q,0,1)
    return q*q*(3-2*q)


def atlas(scans):
    """The 2048 pixels cover 27.85 m, with 512 pixels over four metres."""
    rng=np.random.default_rng(600723)
    H,W=512,2048
    y,x=(np.indices((H,W),dtype=np.float32)+.5)
    wx=START+x/W*(END-START)
    wz=10.06+y/H*3.88

    def field(w,h):
        grid=Image.fromarray(rng.normal(size=(h,w)).astype('f'))
        return np.asarray(grid.resize((W,H),Image.Resampling.BICUBIC))

    def sample(k,channel,u,v):
        doc,views=scans[k]
        blob=views[doc['images'][channel]['bufferView']]
        arr=np.asarray(Image.open(io.BytesIO(blob)).convert('RGB'))
        h,w=arr.shape[:2]
        return arr[(v*h).astype(np.int32)%h,(u*w).astype(np.int32)%w].astype('f')

    cloud=field(17,7); speck=field(256,96); grain=field(W,H)
    a=(wx+87.9)*.39+(wz-12)*.08
    b=(wz-10.06)*.39-(wx+87.9)*.08
    c=(wx+87.9)*.31-(wz-12)*.13
    d=(wz-10.06)*.31+(wx+87.9)*.13
    rocky=sample(0,0,a,b)
    earth=sample(1,0,c,d)
    dry=smooth((wx+84.5)/21.5 + .055*cloud)
    shade=(.50*rocky[:,:,0]+.37*rocky[:,:,1]+.13*rocky[:,:,2])
    stone=(shade*1.07+29)[...,None]*[1.04,1.00,.91]
    soil=earth*[.84,.77,.66]
    color=stone*(1-dry[...,None]*.58)+soil*dry[...,None]*.58
    # A softly worn central lane and two wandering, damp margins.
    centre=np.exp(-((wz-12.0)/.9)**4)
    edges=smooth((np.abs(wz-12)-1.0)*1.8+.10*cloud)
    moisture=(1-dry)*(.28+.26*edges)
    color*=1-moisture[...,None]*[.28,.25,.19]
    color+=(centre*(3.5+speck*3)-edges*(5+cloud*2)+grain*3)[...,None]

    # Small worn chips, without a repeating square or regular printed pattern.
    relief=.12*grain+.26*speck+.13*cloud
    rough=201-65*moisture+10*grain+7*speck
    ao=239-10*edges+5*speck
    for i in range(38):
        xx=rng.uniform(-87.4,-60.6); zz=rng.uniform(10.3,13.7)
        radx=rng.uniform(.09,.26);radz=rng.uniform(.04,.1)
        q=((wx-xx)/radx)**2+((wz-zz)/radz)**2
        mark=np.exp(-q*2)*rng.uniform(.06,.13)
        color*=1-mark[...,None]
        rough-=mark*27
        relief-=mark*.34
    gy,gx=np.gradient(relief)
    n0=sample(0,2,a,b);n1=sample(1,2,c,d)
    norm=n0*(1-dry[...,None])+n1*dry[...,None]
    normal=np.stack([-(gx*.7)+(norm[:,:,0]-128)*.003,
                     -(gy*.7)+(norm[:,:,1]-128)*.003,
                     np.ones((H,W),dtype='f')],-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    outputs=(np.uint8(np.clip(color,0,255)),
             np.uint8(np.clip(np.stack([ao,rough,np.zeros((H,W))],-1),0,255)),
             np.uint8(np.clip(normal*127+128,0,255)))
    data=[]
    for i,(pixels,size) in enumerate(zip(outputs,((2048,512),(512,128),(1024,256)))):
        img=Image.fromarray(pixels).resize(size,Image.Resampling.LANCZOS)
        b=io.BytesIO();img.save(b,'JPEG' if i==0 else 'PNG',quality=95,subsampling=0)
        data.append(b.getvalue())
    return data


def surface(Surface):
    mesh=Surface()
    nx,nz=56,16
    def point(i,j):
        x=START+(END-START)*i/nx
        t=j/nz
        # Weathered, irregular perimeter overlaps the old gravel by a few
        # centimetres. The outer vertices remain under the previous surface.
        z=10.035+3.93*t + .035*math.sin(1.7*x)*abs(2*t-1)
        # Both ends and both lateral edges sit under the established surface.
        feather=float(smooth(min(i,nx-i)/2))*float(smooth(min(j,nz-j)))
        y=HEIGHT-.0016+.0033*feather+.00028*math.sin(1.7*x)*math.sin(8*z)*feather
        return (x-MIDDLE,y,z-12)
    for j in range(nz+1):
        for i in range(nx+1):
            p=point(i,j)
            mesh.vertex(p,(i/nx,j/nz),(0,1,0),(1,0,0),-1)
    for level,step in enumerate((1,2,4)):
        for j in range(0,nz,step):
            for i in range(0,nx,step):
                a=j*(nx+1)+i;b=a+step;c=a+step*(nx+1);d=c+step
                mesh.levels[level].extend(((a,c,b),(b,c,d)))
    return mesh


def cook(root,out):
    sys.path.insert(0,str(root/'tools/assets/aurelia'))
    from approdo import pack
    from approdo_geometry import Surface
    from verify_giardino import parse_glb
    base=root/'assets/generated/aurelia'
    scans=[]; credits=[]
    for key,pin in zip(SOILS,PINS):
        file=base/(key+'.glb');raw=file.read_bytes()
        if hashlib.sha256(raw).hexdigest()!=pin:raise ValueError('CC0 source changed: '+key)
        meta=json.loads(file.with_suffix('.metadata.json').read_bytes())
        if meta['license']!='CC0-1.0':raise ValueError('Missing CC0 license: '+key)
        scans.append(parse_glb(raw));credits.append(meta['attribution'])
    images=atlas(scans)
    mat={'name':'Belvedere | mineralischer Kies und trockener Boden',
         'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicRoughnessTexture':{'index':1},'metallicFactor':0},
         'normalTexture':{'index':2},'occlusionTexture':{'index':1}}
    spec={'materials':[mat],'textures':[{'source':i}for i in range(3)],
          'images':[{'mimeType':'image/jpeg' if i==0 else 'image/png','bufferView':i}for i in range(3)]}
    terrain=surface(Surface)
    raw,span=pack(ASSET,spec,images,[terrain])
    rel=Path('assets/generated/aurelia')/(ASSET+'.glb')
    file=out/rel;file.parent.mkdir(parents=True,exist_ok=True);file.write_bytes(raw)
    triangles=[len(s)for s in terrain.levels]
    meta={'id':ASSET,'source':SCRIPT,'export':rel.as_posix(),'category':'environment',
          'scale_meters':True,'runtime_up_axis':'Y','gameplay_forward_axis':'+Z','origin':'world-path-centre',
          'dimensions_m':span,'collision':'visual_only','sockets':[],'lods':[ASSET+f'_lod{i}'for i in range(3)],
          'triangles':triangles[0],'index_lod_triangles':triangles,'texture_sizes':[[2048,512],[512,128],[1024,256]],
          'license':'CC0-1.0','attribution':credits,'input_sha256':dict(zip(SOILS,PINS)),
          'external_assets':[x['source']for x in credits],'sha256':hashlib.sha256(raw).hexdigest()}
    file.with_suffix('.metadata.json').write_bytes((json.dumps(meta,indent=2)+'\n').encode())
    row={'id':ASSET,'kind':'mesh','source':SCRIPT,'cooked':rel.as_posix(),'streamable':True,'priority':45,
         'estimated_bytes':len(raw),'tags':['environment','aurelia','cc0','pbr','object:Terrain','category:Nature/Ground']}
    obj={'id':'strada-belvedere','name':'Belvedere | Geschliffener Kies','kind':'mesh','assetId':ASSET,
         'position':[MIDDLE,0,12],'rotationDegrees':[0,0,0],'scale':[1,1,1]}
    world=json.loads((root/'configs/maps/aurelia-study.world.json').read_bytes())['objects']
    by_id={o['id']:o for o in world}
    assert all(by_id[k]['assetId'] in ('env_aur_shrub_a','env_aur_shrub_c','env_aur_myrtle') for k in OLD)
    replace={k:dict(by_id[k],assetId='env_aur_myrtle') for k in OLD}
    delta={'rows':[row],'add':[obj],'replace':replace,'remove':[]}
    (out/'delta.json').write_bytes((json.dumps(delta,indent=2)+'\n').encode())
    print(ASSET,triangles,span,len(raw),meta['sha256'])
    print('Four myrtle positions retained. Transforms and IDs unchanged.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source-root',required=True,type=Path)
    p.add_argument('--output-root',required=True,type=Path)
    a=p.parse_args();a.output_root.mkdir(parents=True,exist_ok=True);cook(a.source_root,a.output_root)
