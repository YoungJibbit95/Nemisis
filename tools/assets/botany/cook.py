"""Cook pinned Poly Haven glTF sources and replace transparency with geometry."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import struct
import urllib.request

import cv2
import numpy as np
import shapely


def digest(data):
    return hashlib.sha256(data).hexdigest()


def pinned_files(source, source_root, download):
    local_root = source_root / source['source_key']
    contents = {}
    for relative, expected in source['files'].items():
        path = local_root / relative
        if not path.is_file() and download:
            request = urllib.request.Request(expected['url'], headers={'User-Agent':'NemisisBotanyCook/1.0'})
            with urllib.request.urlopen(request, timeout=50) as connection:
                data = connection.read(expected['bytes'] + 1)
            if len(data) != expected['bytes'] or digest(data) != expected['sha256']:
                raise ValueError(f'Source integrity failed: {relative}')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        data = path.read_bytes()
        if len(data) != expected['bytes'] or digest(data) != expected['sha256']:
            raise ValueError(f'Source integrity failed: {path}')
        contents[relative] = data
    return contents


def accessor(doc, buffers, index):
    a = doc['accessors'][index]
    view = doc['bufferViews'][a['bufferView']]
    component = np.dtype({5121:'u1', 5123:'<u2', 5125:'<u4', 5126:'<f4'}[a['componentType']])
    width = {'SCALAR':1, 'VEC2':2, 'VEC3':3, 'VEC4':4}[a['type']]
    stride = view.get('byteStride', width * component.itemsize)
    offset = view.get('byteOffset', 0) + a.get('byteOffset', 0)
    return np.ndarray((a['count'], width), dtype=component, buffer=buffers[view['buffer']],
                      offset=offset, strides=(stride, component.itemsize))


def alpha_pixels(raw):
    mask = cv2.imdecode(np.frombuffer(raw, dtype='u1'), cv2.IMREAD_UNCHANGED)
    if mask.ndim == 3:
        mask = mask[:, :, 0]
    return mask.astype('f4') / np.iinfo(mask.dtype).max


def mask_polygon(alpha, resolution, cutoff, epsilon):
    height, width = alpha.shape
    scale = resolution / max(width, height)
    sampled = cv2.resize(alpha, (round(width * scale), round(height * scale)), interpolation=cv2.INTER_AREA)
    height, width = sampled.shape
    binary = (sampled >= cutoff).astype('u1')
    contours, tree = cv2.findContours(binary, cv2.RETR_CCOMP, cv2.CHAIN_APPROX_SIMPLE)
    shells = []
    def ring(index):
        part = cv2.approxPolyDP(contours[index], epsilon, True)[:, 0, :]
        if len(part) >= 3:
            return (part + .5) / [width, height]
    for index, (_, _, child, parent) in enumerate(tree[0]):
        if parent != -1:
            continue
        shell = ring(index)
        if shell is None:
            continue
        holes = []
        while child != -1:
            loop = ring(child)
            if loop is not None:
                holes.append(loop)
            child = tree[0, child, 0]
        fixed = shapely.make_valid(shapely.Polygon(shell, holes))
        shells.extend(x for x in shapely.get_parts(fixed) if x.geom_type in {'Polygon','MultiPolygon'})
    return shapely.union_all(shells), float(binary.mean())


def cut_uv_triangles(vertices, triangles, silhouette):
    original_uv = vertices[triangles, 6:8]
    source_area = np.linalg.det(original_uv[:, 1:] - original_uv[:, :1])
    nondegenerate = abs(source_area) >= 1e-12
    if np.min(original_uv) < -.001 or np.max(original_uv) > 1.001:
        raise ValueError(f'Masked UV extent outside atlas: {original_uv.min()}, {original_uv.max()}')
    shapely.prepare(silhouette)
    flat_uv = original_uv[~nondegenerate].reshape(-1,2)
    packed_uv = shapely.points(flat_uv)
    flat_inside = shapely.covers(silhouette,packed_uv).reshape(-1,3).all(axis=1)
    flat_keep = vertices[triangles[~nondegenerate][flat_inside]]
    triangles = triangles[nondegenerate]
    original_uv = original_uv[nondegenerate]
    source_area = source_area[nondegenerate]
    patches = shapely.polygons(original_uv)
    inside = shapely.covers(silhouette, patches)
    keep = np.concatenate((flat_keep,vertices[triangles[inside]]))
    partial_source = np.flatnonzero(~inside & shapely.intersects(silhouette, patches))
    if len(partial_source):
        intersections = shapely.intersection(patches[partial_source], silhouette)
        pieces, original_index = shapely.get_parts(intersections, return_index=True)
        valid = (shapely.get_type_id(pieces) == shapely.GeometryType.POLYGON) & (shapely.area(pieces) > 1e-12)
        triangulated = shapely.constrained_delaunay_triangles(pieces[valid])
        pieces, second_index = shapely.get_parts(triangulated, return_index=True)
        selected = partial_source[original_index[valid][second_index]]
        valid = shapely.area(pieces) > 1e-12
        selected = selected[valid]
        new_uv = shapely.get_coordinates(pieces[valid]).reshape((-1, 4, 2))[:, :3]
        wrong_winding = np.linalg.det(new_uv[:, 1:] - new_uv[:, :1]) * source_area[selected] < 0
        new_uv[wrong_winding] = new_uv[wrong_winding][:, [0,2,1]]
        uv = original_uv[selected]
        rhs = new_uv - uv[:, :1]
        u = uv[:, 1] - uv[:, 0]
        v = uv[:, 2] - uv[:, 0]
        b = (rhs[:, :, 0] * v[:, None, 1] - rhs[:, :, 1] * v[:, None, 0]) / source_area[selected, None]
        c = (u[:, None, 0] * rhs[:, :, 1] - u[:, None, 1] * rhs[:, :, 0]) / source_area[selected, None]
        weights = np.stack((1-b-c,b,c), axis=-1)
        generated = weights @ vertices[triangles[selected]]
        generated[:, :, 6:8] = new_uv
        keep = np.concatenate((keep, generated))
    flat = np.asarray(keep.reshape((-1, 8)), dtype='f4')
    normals = flat[:, 3:6]
    normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-9)
    _, ids, indices = np.unique(np.round(flat, 6), return_index=True, return_inverse=True, axis=0)
    indices = indices.reshape(-1, 3)
    triangle_points = flat[ids[indices], :3]
    areas = np.linalg.norm(np.cross(triangle_points[:,1]-triangle_points[:,0],triangle_points[:,2]-triangle_points[:,0]),axis=1)
    used, remapped = np.unique(indices[areas > 1e-10], return_inverse=True)
    return flat[ids[used]], remapped.reshape(-1,3)


def diffuse_fill(raw, alpha, cutoff):
    color = cv2.imdecode(np.frombuffer(raw, dtype='u1'), cv2.IMREAD_COLOR)
    empty = (alpha < cutoff).astype('u1')
    _, labels = cv2.distanceTransformWithLabels(empty, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
    empty = empty.astype(bool)
    lookup = np.zeros((labels.max()+1,3), dtype='u1')
    lookup[labels[~empty]] = color[~empty]
    color[empty] = lookup[labels[empty]]
    ok, encoded = cv2.imencode('.jpg', color, [cv2.IMWRITE_JPEG_QUALITY, 96, cv2.IMWRITE_JPEG_SAMPLING_FACTOR, cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
    if not ok:
        raise ValueError('Diffuse JPEG encoding failed')
    return encoded.tobytes()


def texture_slots(material):
    pbr = material['pbrMetallicRoughness']
    return [pbr['baseColorTexture'], material['normalTexture'], pbr['metallicRoughnessTexture']]


def write_glb(path, doc, geometry, material_indices, contents, alpha_images, cutoff, origin):
    output = {'asset':{'version':'2.0','generator':'Nemisis Botany Cook'},'scene':0,
              'scenes':[{'nodes':[0]}], 'nodes':[{'mesh':0,'name':path.stem}],
              'meshes':[{'name':path.stem,'primitives':[]}],
              'accessors':[], 'bufferViews':[], 'materials':[], 'textures':[], 'images':[],
              'samplers':[{'magFilter':9729,'minFilter':9987,'wrapS':10497,'wrapT':10497}]}
    binary = bytearray()
    def view(data, target=None):
        binary.extend(b'\0' * (-len(binary) % 4))
        start = len(binary)
        binary.extend(data)
        result = len(output['bufferViews'])
        entry = {'buffer':0,'byteOffset':start,'byteLength':len(data)}
        if target is not None:
            entry['target'] = target
        output['bufferViews'].append(entry)
        return result
    def array(values, width, component, dtype, target, limits=False):
        data = np.asarray(values, dtype=dtype).reshape((-1,width))
        a = dict(bufferView=view(data.tobytes(), target), componentType=component,
                 count=len(data), type=('SCALAR' if width == 1 else f'VEC{width}'))
        if limits:
            a.update(min=data.min(axis=0).tolist(), max=data.max(axis=0).tolist())
        result = len(output['accessors'])
        output['accessors'].append(a)
        return result
    texture_keys = {}
    for position, material_index in enumerate(material_indices):
        source = doc['materials'][material_index]
        material = copy.deepcopy(source)
        material.pop('extensions', None)
        material.pop('alphaCutoff', None)
        material['alphaMode'] = 'OPAQUE'
        material['doubleSided'] = True
        slots = texture_slots(material)
        for channel, slot in enumerate(slots):
            texture = doc['textures'][slot['index']]
            uri = doc['images'][texture['source']]['uri']
            slot.pop('extensions', None)
            slot.pop('texCoord', None)
            alpha = alpha_images.get(material_index) if channel == 0 else None
            key = (uri, material_index if alpha is not None else -1)
            if key not in texture_keys:
                image_data = contents[uri] if alpha is None else diffuse_fill(contents[uri], alpha, cutoff)
                output['images'].append({'bufferView':view(image_data), 'mimeType':'image/jpeg','name':Path(uri).stem})
                output['textures'].append({'sampler':0, 'source':len(output['images'])-1})
                texture_keys[key] = len(output['textures']) - 1
            slot['index'] = texture_keys[key]
        material['occlusionTexture'] = {'index':slots[2]['index']}
        output['materials'].append(material)
        vertices, triangles = geometry[position]
        positions = vertices[:,:3] - origin
        primitive = {'attributes':{
            'POSITION':array(positions, 3, 5126, '<f4', 34962, True),
            'NORMAL':array(vertices[:,3:6], 3, 5126, '<f4', 34962),
            'TEXCOORD_0':array(vertices[:,6:8], 2, 5126, '<f4', 34962)},
            'indices':array(triangles, 1, 5125, '<u4', 34963), 'material':position}
        output['meshes'][0]['primitives'].append(primitive)
    binary.extend(b'\0' * (-len(binary) % 4))
    output['buffers'] = [{'byteLength':len(binary)}]
    encoded = json.dumps(output,ensure_ascii=True,separators=(',',':')).encode('ascii')
    encoded += b' ' * (-len(encoded) % 4)
    blob = (struct.pack('<4sII', b'glTF', 2, 28+len(encoded)+len(binary)) +
            struct.pack('<I4s', len(encoded), b'JSON') + encoded +
            struct.pack('<I4s', len(binary), b'BIN\0') + binary)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(blob)
    return digest(blob), len(blob)


def cook(source, recipe, contents, source_root, output_root):
    reference = contents[source['geometry']]
    if 'blend' in recipe:
        import blender_geometry
        source_file = (source_root / source['source_key'] / recipe['blend']).resolve()
        doc, buffers = blender_geometry.geometry(source_file, recipe, reference)
    else:
        doc = json.loads(reference)
        buffers = [contents[b['uri']] for b in doc['buffers']]
    node = next(n for n in doc['nodes'] if n['name']==recipe['node'])
    if any(field in node for field in ('rotation','scale','matrix','children','skin')):
        raise ValueError(f"Unsupported transform on {recipe['node']}")
    geometry, material_indices, alpha_images, checks = [], [], {}, []
    cutoff = recipe.get('cutoff', .5)
    for primitive in doc['meshes'][node['mesh']]['primitives']:
        material_index = primitive['material']
        material = doc['materials'][material_index]
        slots = texture_slots(material)
        uv_mapping = [(t.get('texCoord',0), t.get('extensions',{}).get('KHR_texture_transform',{})) for t in slots]
        if any(mapping != uv_mapping[0] for mapping in uv_mapping[1:]):
            raise ValueError(f'Inconsistent PBR UV sets: {material["name"]}')
        uv_set, transform = uv_mapping[0]
        if transform.get('rotation',0) or transform.get('texCoord',uv_set) != uv_set:
            raise ValueError('Unsupported rotated/alternate texture transform')
        attrs = primitive['attributes']
        pos, normal, uv = [accessor(doc,buffers,attrs[name]) for name in ('POSITION','NORMAL',f'TEXCOORD_{uv_set}')]
        uv = uv * transform.get('scale',[1,1]) + transform.get('offset',[0,0])
        vertices = np.column_stack((pos,normal,uv))
        indices = accessor(doc,buffers,primitive['indices']).reshape(-1,3)
        check = {'source_triangles':len(indices)}
        if material.get('alphaMode','OPAQUE') != 'OPAQUE':
            alpha = alpha_pixels(contents[source['alpha'][material['name']]])
            alpha_images[material_index] = alpha
            mask, reference_coverage = mask_polygon(alpha, recipe.get('mask_resolution',768), cutoff, recipe.get('epsilon', .65))
            vertices, indices = cut_uv_triangles(vertices, indices, mask)
            uv = vertices[indices,6:8]
            sample = uv.mean(axis=1)
            hh, ww = alpha.shape
            px = np.minimum((sample[:,0]*ww).astype('i4'),ww-1)
            py = np.minimum((sample[:,1]*hh).astype('i4'),hh-1)
            check.update(mask_coverage=round(reference_coverage,6), retained_triangle_centroid_coverage=round(float((alpha[py,px]>=cutoff).mean()),6))
            if not len(vertices) or check['retained_triangle_centroid_coverage'] < .96:
                raise ValueError(f"Silhouette fidelity check failed: {source['source_key']} {check}")
        if np.any(np.linalg.norm(vertices[:,3:6],axis=1) < .99):
            a,b,c = np.swapaxes(vertices[indices,:3],0,1)
            face = np.cross(b-a,c-a)
            keep = np.linalg.norm(face,axis=1) > 1e-10
            used, reuse = np.unique(indices[keep],return_inverse=True)
            vertices = vertices[used]
            indices = reuse.reshape(-1,3)
            normals = vertices[:,3:6]
            invalid = np.linalg.norm(normals,axis=1) < .99
            weighted = np.zeros_like(normals)
            for i in range(3):
                np.add.at(weighted,indices[:,i],face[keep])
            normals[invalid] = weighted[invalid]
            lengths = np.linalg.norm(normals,axis=1)
            normals[lengths <= 1e-10] = [0,1,0]
            lengths[lengths <= 1e-10] = 1
            normals /= lengths[:,None]
        check['cooked_triangles'] = len(indices)
        geometry.append((vertices,indices))
        material_indices.append(material_index)
        checks.append(check)
    positions = np.concatenate([vertices[:,:3] for vertices, _ in geometry])
    low, high = positions.min(axis=0), positions.max(axis=0)
    origin = np.array([(low[0]+high[0])*.5,low[1],(low[2]+high[2])*.5])
    id = recipe['id']
    output = Path(f'assets/generated/botany/{id}.glb')
    triangles = sum(check['cooked_triangles'] for check in checks)
    if triangles > recipe['triangle_budget']:
        raise ValueError(f"{id} exceeds triangle budget {recipe['triangle_budget']}: {triangles}")
    texture_uris = {doc['images'][doc['textures'][slot['index']]['source']]['uri']
                    for i in material_indices for slot in texture_slots(doc['materials'][i])}
    image_contents = dict(contents)
    dimensions = {}
    for uri in sorted(texture_uris):
        image = cv2.imdecode(np.frombuffer(contents[uri],dtype='u1'),cv2.IMREAD_COLOR)
        if 'wood_texture_side' in recipe and 'leaves' not in uri:
            side = recipe['wood_texture_side']
            image = cv2.resize(image,(side,side),interpolation=cv2.INTER_AREA)
            okay, data = cv2.imencode('.jpg',image,[cv2.IMWRITE_JPEG_QUALITY,96,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
            if not okay:
                raise ValueError(f'Cannot resize wood texture {uri}')
            image_contents[uri] = data.tobytes()
        dimensions[uri] = [image.shape[1],image.shape[0]]
    cooked_sha, cooked_bytes = write_glb(output_root/output,doc,geometry,material_indices,image_contents,alpha_images,cutoff,origin)
    report = {'id':id,'category':'environment','source':source['page'],'export':output.as_posix(),
              'scale_meters':True,'runtime_up_axis':'Y','gameplay_forward_axis':'+Z','origin':'bottom center',
              'dimensions_m':[round(float(value),5) for value in high-low],'collision':'visual_only','sockets':[],'lods':[],
              'license':source['license'],'license_url':source['license_url'],'authors':source['authors'],
              'external_assets':[source['page']],'generated_by':'tools/assets/botany/cook.py',
              'sha256':cooked_sha,'bytes':cooked_bytes,'near_triangles':triangles,'material_count':len(geometry),
              'textures_2k':sum(size == [2048,2048] for size in dimensions.values()),
              'texture_dimensions':dimensions,
              'rgba8_full_mip_upper_mib':round(sum(x*y for x,y in dimensions.values()) * 16/3 / 2**20,3),
              'source_node':recipe['node'],'cutout_checks':checks}
    (output_root/output.with_suffix('.metadata.json')).write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(f'{id}: {triangles:,} triangles, {cooked_bytes:,} bytes',flush=True)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    parser.add_argument('--manifest',type=Path,default=Path(__file__).with_name('sources.json'))
    parser.add_argument('--report',type=Path,required=True)
    parser.add_argument('--download',action='store_true')
    parser.add_argument('--asset',action='append',default=[],help='Optional cook selection by output ID')
    args = parser.parse_args()
    manifest = json.loads(args.manifest.read_text(encoding='utf-8'))
    selection = set(args.asset)
    reports = []
    cv2.setNumThreads(1)
    for source in manifest['sources']:
        selected = [recipe for recipe in source['recipes'] if not selection or recipe['id'] in selection]
        if not selected:
            continue
        contents = pinned_files(source,args.source_root,args.download)
        for recipe in selected:
            reports.append(cook(source,recipe,contents,args.source_root,args.output_root))
    if selection and selection != {r['id'] for r in reports}:
        raise ValueError('Unknown output ID in --asset')
    args.report.write_text(json.dumps({'assets':reports},indent=2)+'\n',encoding='utf-8',newline='\n')


if __name__ == '__main__':
    main()
