"""Cook static building and architecture assets from pinned CC0 source files."""

import argparse
import copy
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import subprocess
import tempfile

import numpy as np
from PIL import Image


ROOT = Path(__file__).resolve().parents[3]
KIT = Path('assets/generated/architecture')
SCRIPT = 'tools/assets/architecture/cook.py'
LIMIT = 25 * 1024**2


def digest(data):
    return hashlib.sha256(data).hexdigest()


def write_json(path, data):
    path.write_text(json.dumps(data, indent=2) + '\n', encoding='utf-8', newline='\n')


def files(item, cache, download):
    folder = cache if item['provider'] == 'Mint' else cache / item['key']
    result = {}
    for name, spec in item['files'].items():
        path = folder / name
        if not path.resolve().is_relative_to(folder.resolve()):
            raise ValueError(f'Invalid source path: {name}')
        if not path.is_file() and download:
            url = spec['url']
            if not (re.fullmatch(r'https://cdn\.mint\.gg/owned-artifacts/[a-f0-9]{64}', url) or
                    re.fullmatch(r'https://dl\.polyhaven\.org/file/ph-assets/Models/[a-z0-9_./]+', url)):
                raise ValueError(f'Unexpected asset URL: {url}')
            path.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=path.parent) as temp:
                target = Path(temp) / path.name
                subprocess.run(['curl', '--disable', '--fail', '--silent', '--show-error', '--location',
                                '--proto', '=https', '--proto-redir', '=https', '--max-time', '120',
                                '--max-filesize', str(spec['bytes']), '--output', str(target), url], check=True)
                data = target.read_bytes()
                if len(data) != spec['bytes'] or digest(data) != spec['sha256']:
                    raise ValueError(f'{item["key"]}/{name}: source download has changed')
                target.replace(path)
        else:
            data = path.read_bytes()
        if len(data) != spec['bytes'] or digest(data) != spec['sha256']:
            raise ValueError(f'{item["key"]}/{name}: source cache has changed')
        result[name] = data
    return result


def source_document(item, raw):
    model = raw[item['model']]
    if item['model'].endswith('.glb'):
        magic, version, length, json_size, kind = struct.unpack_from('<IIIII', model)
        if (magic, version, length, kind) != (0x46546C67, 2, len(model), 0x4E4F534A):
            raise ValueError('Invalid source GLB')
        return json.loads(model[20:20+json_size]), model[28+json_size:]
    doc = json.loads(model)
    if len(doc['buffers']) != 1:
        raise ValueError('Expected one architecture source buffer')
    return doc, raw[doc['buffers'][0]['uri']]



def tangent_frames(arrays, indices):
    """Keep both tangent signs where mirrored UV islands share a vertex."""
    faces = indices.reshape(-1, 3).copy()
    position = arrays['POSITION'][faces]
    uv = arrays['TEXCOORD_0'][faces]
    dx, dy = position[:, 1] - position[:, 0], position[:, 2] - position[:, 0]
    du, dv = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]
    det = du[:, 0] * dv[:, 1] - du[:, 1] * dv[:, 0]
    valid = np.abs(det) > 1e-12
    mirrored = det < -1e-12
    count = len(arrays['POSITION'])
    shared = np.intersect1d(faces[valid & ~mirrored], faces[mirrored])
    duplicates = np.arange(count)
    duplicates[shared] = np.arange(count, count + len(shared))
    faces[mirrored] = duplicates[faces[mirrored]]
    for key, values in arrays.items():
        arrays[key] = np.concatenate((values, values[shared]))
    normals = arrays['NORMAL']
    inv = np.divide(1, det, out=np.zeros_like(det), where=valid)[:, None]
    tangent = (dx * dv[:, 1:2] - dy * du[:, 1:2]) * inv
    bitangent = (dy * du[:, 0:1] - dx * dv[:, 0:1]) * inv
    t_sum, b_sum = np.zeros_like(normals), np.zeros_like(normals)
    np.add.at(t_sum, faces.ravel(), np.repeat(tangent, 3, axis=0))
    np.add.at(b_sum, faces.ravel(), np.repeat(bitangent, 3, axis=0))
    t_sum -= (t_sum * normals).sum(axis=1, keepdims=True) * normals
    empty = np.linalg.norm(t_sum, axis=1) < 1e-8
    axis = np.eye(3)[np.argmin(np.abs(normals[empty]), axis=1)]
    t_sum[empty] = np.cross(axis, normals[empty])
    basis = t_sum / np.linalg.norm(t_sum, axis=1, keepdims=True)
    sign = np.where((np.cross(normals, basis) * b_sum).sum(axis=1) < 0, -1, 1)
    arrays['TANGENT'] = np.column_stack((basis, sign))
    return faces.reshape(-1, 1)


def pack(item, doc, binary, raw):
    buffer = bytearray()
    views, accessors, primitives, materials, images, textures, samplers = [], [], [], [], [], [], []
    mat_ids, img_ids, tex_ids, sampler_ids = {}, {}, {}, {}
    texture_sizes = set()
    position_batches = []
    np_types = {5123: '<u2', 5125: '<u4', 5126: '<f4'}
    widths = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
    triangles = 0

    def source_view(index):
        v = doc['bufferViews'][index]
        if v['buffer'] != 0 or 'byteStride' in v:
            raise ValueError('Expected the pinned tightly packed vertex data')
        begin = v.get('byteOffset', 0)
        return binary[begin:begin + v['byteLength']]

    def source_array(i):
        a = doc['accessors'][i]
        if 'sparse' in a or a.get('normalized'):
            raise ValueError('Unexpected sparse or normalized source accessor')
        return np.frombuffer(source_view(a['bufferView']), dtype=np_types[a['componentType']],
                             count=a['count'] * widths[a['type']], offset=a.get('byteOffset', 0)).reshape(a['count'], -1)

    def append_view(data, target=None):
        buffer.extend(bytes(-len(buffer) % 4))
        desc = dict(buffer=0, byteOffset=len(buffer), byteLength=len(data))
        if target is not None:
            desc['target'] = target
        views.append(desc)
        buffer.extend(data)
        return len(views) - 1

    def append_array(value, kind, component, name):
        output = np.ascontiguousarray(value, dtype=np_types[component])
        accessor = dict(bufferView=append_view(output.tobytes(), 34963 if kind == 'SCALAR' else 34962),
                        componentType=component, type=kind, count=len(output))
        if name == 'POSITION':
            accessor.update(min=output.min(axis=0).tolist(), max=output.max(axis=0).tolist())
        accessors.append(accessor)
        return len(accessors) - 1

    def texture_reference(reference):
        tex_i = reference['index']
        if tex_i not in tex_ids:
            texture = copy.deepcopy(doc['textures'][tex_i])
            img_i = texture['source']
            if img_i not in img_ids:
                image = doc['images'][img_i]
                payload = raw[image['uri']] if 'uri' in image else source_view(image['bufferView'])
                with Image.open(io.BytesIO(payload), formats=['JPEG','PNG']) as decoded:
                    texture_sizes.add(decoded.size)
                    mime = Image.MIME[decoded.format]
                img_ids[img_i] = len(images)
                images.append(dict(bufferView=append_view(payload), mimeType=mime))
            texture['source'] = img_ids[img_i]
            if 'sampler' in texture:
                sampler_i = texture['sampler']
                if sampler_i not in sampler_ids:
                    sampler_ids[sampler_i] = len(samplers)
                    samplers.append(doc['samplers'][sampler_i])
                texture['sampler'] = sampler_ids[sampler_i]
            tex_ids[tex_i] = len(textures)
            textures.append(texture)
        reference['index'] = tex_ids[tex_i]

    def material(i):
        if i not in mat_ids:
            content = copy.deepcopy(doc['materials'][i])
            # Keep the core PBR signals. The shutter's vendor IOR and specular modifiers
            # are omitted so it uses the same opaque path as other local architecture.
            content.pop('extensions', None)
            pbr = content.get('pbrMetallicRoughness', {})
            for block, keys in ((pbr, ('baseColorTexture', 'metallicRoughnessTexture')),
                                (content, ('normalTexture', 'occlusionTexture', 'emissiveTexture'))):
                for key in keys:
                    if key in block:
                        texture_reference(block[key])
            mat_ids[i] = len(materials)
            materials.append(content)
        return mat_ids[i]

    angle = np.deg2rad(item.get('yaw_degrees', 0))
    cos, sin = np.cos(angle), np.sin(angle)
    rotation = np.array([[cos,0,sin],[0,1,0],[-sin,0,cos]])
    retained = []
    for node in doc['nodes']:
        if node['name'] not in item['nodes']:
            continue
        if set(node) - {'name','mesh','translation'}:
            raise ValueError(f'Unexpected source node transform: {node["name"]}')
        for p in doc['meshes'][node['mesh']]['primitives']:
            if p.get('mode',4) != 4:
                raise ValueError('Expected indexed triangles')
            arrays = {key: source_array(i) for key,i in p['attributes'].items()}
            points = (arrays['POSITION'] + node.get('translation', [0,0,0])) @ rotation.T
            arrays['POSITION'] = points
            normals = arrays['NORMAL'] @ rotation.T
            normal_length = np.linalg.norm(normals, axis=1, keepdims=True)
            if np.any(normal_length < 1e-8):
                raise ValueError('Invalid source normals')
            arrays['NORMAL'] = normals / normal_length
            idx = source_array(p['indices']).reshape(-1,3)
            t = points[idx]
            kept = np.linalg.norm(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]), axis=1)>1e-10
            position_batches.append(points)
            retained.append((p['material'],arrays,idx[kept].reshape(-1,1)))
    if not retained:
        raise ValueError('No requested source geometry')
    position = np.concatenate(position_batches)
    low, high = position.min(axis=0), position.max(axis=0)
    scale = item.get('width_m', float(high[0]-low[0]))/(high[0]-low[0])
    origin = (low+high)/2
    origin[1] = low[1]
    for mat, arrays, idx in retained:
        arrays['POSITION'] = (arrays['POSITION'] - origin)*scale
        if not all(np.isfinite(a).all() for a in arrays.values()):
            raise ValueError('Invalid source coordinates')
        idx = tangent_frames(arrays, idx)
        attribs = {key: append_array(value,f'VEC{value.shape[1]}',5126,key) for key,value in arrays.items()}
        indices = append_array(idx,'SCALAR',5123 if idx.max()<65535 else 5125,'INDICES')
        primitives.append(dict(attributes=attribs, indices=indices, material=material(mat)))
        triangles += len(idx)//3
    name = item['id']
    out = dict(asset=dict(version='2.0', generator='Nemisis architecture cook'), scene=0,
               scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0)],
               meshes=[dict(name=name, primitives=primitives)], materials=materials, images=images,
               textures=textures, buffers=[dict(byteLength=len(buffer))], bufferViews=views, accessors=accessors)
    if samplers:
        out['samplers'] = samplers
    header = json.dumps(out,separators=(',',':')).encode()
    header += b' '*(-len(header)%4)
    buffer.extend(bytes(-len(buffer)%4))
    payload = (struct.pack('<III',0x46546C67,2,len(header)+len(buffer)+28)
               + struct.pack('<II',len(header),0x4E4F534A)+header
               + struct.pack('<II',len(buffer),0x004E4942)+buffer)
    if len(payload) >= LIMIT:
        raise ValueError(f'{name}: exceeds individual runtime file budget')
    return payload, triangles, ((high-low)*scale).round(5).tolist(), sorted(texture_sizes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT/'build/architecture-cache')
    parser.add_argument('--download', action='store_true')
    parser.add_argument('--output-root',type=Path,default=ROOT)
    parser.add_argument('--records',type=Path)
    args = parser.parse_args()
    sources = json.loads(Path(__file__).with_name('sources.json').read_text(encoding='utf-8'))
    (args.output_root/KIT).mkdir(parents=True,exist_ok=True)
    records=[]
    for item in sources['models']:
        raw=files(item,args.cache,args.download)
        doc,binary=source_document(item,raw)
        payload,triangles,dimensions,texture_sizes=pack(item,doc,binary,raw)
        name=item['id']
        path=KIT/(name+'.glb')
        dest=args.output_root/path
        dest.write_bytes(payload)
        write_json(dest.with_suffix('.metadata.json'),dict(
            id=name,source=SCRIPT,export=path.as_posix(),category='environment',scale_meters=True,runtime_up_axis='Y',
            gameplay_forward_axis='+Z',origin='base_center',dimensions_m=dimensions,target_dimensions_m=dimensions,
            collision='visual_only',sockets=[],lods=[],triangles=triangles,texture_sizes=texture_sizes,
            license='CC0-1.0',external_assets=[item['page']],sha256=digest(payload)))
        tags=['environment','architecture','building',item['provider'].lower().replace(' ',''),'cc0',*item['tags']]
        records.append(dict(id=name,kind='mesh',source=SCRIPT,cooked=path.as_posix(),streamable=True,
                            priority=42,estimated_bytes=len(payload),tags=tags))
        print(name, dimensions, triangles, texture_sizes, len(payload), flush=True)
    if args.records:
        write_json(args.records,records)


if __name__=='__main__':
    main()
