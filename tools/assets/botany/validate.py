"""Check staged opaque botany GLBs and emit an import-ready catalog array."""
import argparse
import json
from pathlib import Path
import struct

import cv2
import numpy as np

from cook import accessor, digest


def check_asset(root, metadata):
    info = json.loads(metadata.read_bytes())
    path = root / info['export']
    raw = path.read_bytes()
    if digest(raw) != info['sha256'] or len(raw) != info['bytes']:
        raise ValueError(f'Cooked digest/size mismatch: {path.name}')
    magic, version, size, json_size, chunk = struct.unpack_from('<4sIII4s',raw)
    if (magic, version, size, chunk) != (b'glTF',2,len(raw),b'JSON'):
        raise ValueError(f'Invalid GLB header: {path.name}')
    doc = json.loads(raw[20:20+json_size])
    bin_size, chunk = struct.unpack_from('<I4s',raw,20+json_size)
    data = raw[28+json_size:]
    if bin_size != len(data) or chunk != b'BIN\0' or doc.get('extensionsUsed'):
        raise ValueError(f'Invalid GLB bin/extensions: {path.name}')
    if len(doc['nodes'])!=1 or len(doc['meshes'])!=1 or len(doc['materials'])!=info['material_count']:
        raise ValueError(f'Unexpected transform/material structure: {path.name}')
    extents, triangle_count, image_ids, image_sizes = [], 0, [], []
    for primitive in doc['meshes'][0]['primitives']:
        material = doc['materials'][primitive['material']]
        if material['alphaMode'] != 'OPAQUE' or not material['doubleSided']:
            raise ValueError(f'Requires material transparency or culling: {path.name}')
        pbr = material['pbrMetallicRoughness']
        if pbr['metallicRoughnessTexture']['index'] != material['occlusionTexture']['index']:
            raise ValueError(f'ORM bindings differ: {path.name}')
        attrs = primitive['attributes']
        pos,norm,uv = (accessor(doc,[data],attrs[key]) for key in ('POSITION','NORMAL','TEXCOORD_0'))
        index = accessor(doc,[data],primitive['indices'])
        if len(norm)!=len(pos) or len(uv)!=len(pos) or len(index)%3 or index.max()>=len(pos):
            raise ValueError(f'Bad mesh accessor counts: {path.name}')
        if not all(np.isfinite(values).all() for values in (pos,norm,uv)):
            raise ValueError(f'Non-finite mesh data: {path.name}')
        if np.max(abs(np.linalg.norm(norm,axis=1)-1)) > .01:
            raise ValueError(f'Non-unit normals: {path.name}')
        triangle_count += len(index)//3
        extents.append([pos.min(axis=0),pos.max(axis=0)])
    lo = np.min([low for low,_ in extents],axis=0)
    hi = np.max([high for _,high in extents],axis=0)
    if triangle_count != info['near_triangles'] or abs(lo[1]) > 1e-5 or not np.allclose(hi-lo,info['dimensions_m'],atol=2e-5):
        raise ValueError(f'Triangle count or bottom origin mismatch: {path.name}')
    for image in doc['images']:
        view = doc['bufferViews'][image['bufferView']]
        start = view.get('byteOffset',0)
        contents = data[start:start+view['byteLength']]
        decoded = cv2.imdecode(np.frombuffer(contents,dtype='u1'),cv2.IMREAD_UNCHANGED)
        if image['mimeType']!='image/jpeg' or decoded.ndim!=3 or decoded.shape[2]!=3:
            raise ValueError(f'Expected RGB JPEG PBR image: {path.name}')
        image_ids.append(digest(contents))
        image_sizes.append([decoded.shape[1],decoded.shape[0]])
    return info, image_ids, image_sizes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',required=True,type=Path)
    parser.add_argument('--catalog',required=True,type=Path)
    parser.add_argument('--report',required=True,type=Path)
    args = parser.parse_args()
    entries,checks,texture_set,meadow_atlas = [],[],{},None
    for metadata in sorted((args.root/'assets/generated/botany').glob('*.metadata.json')):
        info, hashes, sizes = check_asset(args.root,metadata)
        key = info['id']
        tags = ['environment','botany','polyhaven','foliage','cc0']
        groups = [('fern',['plant','fern','forest']),('grass',['plant','grass','ground-cover']),
                  ('celandine',['plant','wildflower','ground-cover']),('shrub',['plant','bush','shrub','forest']),
                  ('tree',['tree','forest']),('meadow_mat',['plant','grass','ground-cover','tileable'])]
        tags += next((group for token,group in groups if token in key),['plant'])
        entries.append({'id':key,'kind':'mesh','source':info['generated_by'],'cooked':info['export'],
                        'streamable':True,'priority':42,'estimated_bytes':info['bytes'],'tags':tags})
        checks.append({'id':key,'sha256':info['sha256'],'triangles':info['near_triangles'],
                       'dimensions_m':info['dimensions_m'],'texture_sizes':sizes,'texture_hashes':hashes,
                       'blades_per_m2':info.get('blades_per_square_meter'),'cutout_checks':info.get('cutout_checks')})
        texture_set.update(dict(zip(hashes,sizes)))
        if 'meadow_mat' in key:
            if meadow_atlas and meadow_atlas != hashes:
                raise ValueError('Meadow density levels use different texture bytes')
            meadow_atlas = hashes
    if not entries:
        raise ValueError('No cooked assets')
    args.catalog.write_text(json.dumps(entries,indent=2)+'\n',encoding='utf-8',newline='\n')
    serialized = {'assets':checks,'unique_texture_byte_digests':len(texture_set),
                  'unique_rgba8_full_mip_upper_mib':round(sum(w*h for w,h in texture_set.values())*16/3/2**20,3)}
    args.report.write_text(json.dumps(serialized,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(f'{len(entries)} validated GLBs; {len(texture_set)} unique image byte digests')


if __name__ == '__main__':
    main()
