"""Verify the Belvedere arcade and its six exact physical piers."""
from hashlib import sha256
import json

from loggiato import NAME, SCRIPT, POSTS, SIDES, objects
from verify_approdo import intersections
from verify_giardino import KIT, parse_glb, check_triangles
from verify_riva import stream
from world_precision import same_scalar, same_vector


def require(ok, message):
    if not ok:
        raise ValueError('Loggiato: '+message)


def verify_loggiato_scene(world):
    by_id={o['id']:o for o in world}
    expected=objects()
    for ref in expected:
        key=ref['id']
        require(key in by_id,key+' missing')
        actual=by_id[key]
        for field in ('id','name','kind'):
            require(actual.get(field)==ref[field],key+' '+field)
        for field in ('position','rotationDegrees','scale','halfExtents'):
            if field in ref:
                require(field in actual and same_vector(actual[field],ref[field]),key+' '+field)
        for field in ('blocksMovement','assetId','textureAssetId','textureTiling'):
            if field in ref:
                require(actual.get(field)==ref[field],key+' '+field)
        if ref['kind']=='box':
            require(same_vector(actual.get('rotationDegrees',(0,0,0)),(0,0,0)),key+' rotation')
            z=actual['position'][2]
            extent=actual['halfExtents'][2]
            require(z+extent<10.61 or z-extent>13.39,key+' capsule lane')
            # Studio rounds centre and extent separately to float32. Their
            # stored bits are checked above. Check the design height before rounding.
            require(same_scalar(ref['position'][1]-ref['halfExtents'][1],.0502),key+' footing')
    additional={o['id'] for o in world if o['id'].startswith('loggiato-belvedere')}
    require(additional=={o['id'] for o in expected},'unexpected extra assembly')
    return {o['id'] for o in expected if o['kind']=='box'}


def verify_loggiato(root,world,catalog,verify_mesh):
    verify_loggiato_scene(world)
    row=catalog[NAME]
    file=root/KIT/(NAME+'.glb')
    raw=file.read_bytes()
    meta=json.loads(file.with_suffix('.metadata.json').read_bytes())
    require(row['source']==meta['source']==SCRIPT and row['id']==meta['id']==NAME,'identity')
    require(row['cooked']==meta['export']==file.relative_to(root).as_posix(),'path')
    require(row['estimated_bytes']==len(raw) and sha256(raw).hexdigest()==meta['sha256'],'digest')
    require(meta['license']=='Original Nemisis artwork' and meta['external_assets']==[],'rights')
    require(meta['collision']=='visual_only' and 'collision-box' not in row['tags'],'collision')
    verify_mesh(raw,meta,NAME)
    doc,views=parse_glb(raw)
    p,=doc['meshes'][0]['primitives']
    pos=stream(doc,views,p['attributes']['POSITION'],'3f')
    normals=stream(doc,views,p['attributes']['NORMAL'],'3f')
    for lod,index in enumerate([p['indices'],*p['extras']['novacoreIndexLods']]):
        ids=[i for i, in stream(doc,views,index,'H')]
        check_triangles(pos,normals,ids,NAME)
        for i in ids:
            _,y,z=pos[i]
            require(not .06<y<1.8 or abs(z)>=1.54-1.e-5,'visual capsule lane')
        # Check supports in the exported index streams. A reduced roof must
        # retain both bearing courses even where the slats thin out.
        for x in POSTS:
            for z in SIDES:
                hits=list(intersections(pos,ids,x,z))
                require(min(hits)<.0602 and max(hits)>4.18,'unsupported pier or tie')
            hits=list(intersections(pos,ids,x,0))
            for y in (4.11,4.19,4.18,4.245):
                require(any(abs(h-y)<.00001 for h in hits),'missing roof bearer')
        for n in range(0,25,2**lod):
            hits=list(intersections(pos,ids,-3+.25*n,1.18))
            for y in (4.18,4.245,4.24,4.335):
                require(any(abs(h-y)<.00001 for h in hits),'unsupported roof slat')
        require(len(ids)//3==meta['index_lod_triangles'][lod],'LOD triangles')
    print('Loggiato verified one mesh, three LODs, six piers and a clear 3.08 m passage')
