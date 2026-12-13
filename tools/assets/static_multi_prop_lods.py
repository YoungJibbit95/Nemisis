"""Append source-bound index LODs to selected primitives of a rigid GLB."""

import copy
import ctypes as c
import hashlib
import json
from math import ceil, cos, isfinite, radians, sin
import os
from pathlib import Path
import stat
import struct
import zlib

import cv2
import numpy as np

from static_prop_lods import encode, open_glb


MAGIC = b'NCLD\x01\0\0\0'
RECIPE_HEADER = struct.Struct('<8s32sI')
PRIMITIVE_HEADER = struct.Struct('<4I')
INDEX_TYPES = {5123: np.dtype('<u2'), 5125: np.dtype('<u4')}
VIEWS = ((165, 240), (80, 115))  # last visible size on color, then shadow tier
YAWS = range(0, 360, 45)
ELEVATIONS = (0, 25, -25)
SUPERSAMPLING = 4
MIN_IOU = .99


def rigid_primitives(doc):
    if len(doc['meshes']) != 1 or len(doc['buffers']) != 1:
        raise ValueError('Expected one rooted static mesh with multiple material primitives')
    nodes = doc['nodes']
    roots = doc['scenes'][doc.get('scene', 0)]['nodes']
    mesh_nodes = [i for i, node in enumerate(nodes) if 'mesh' in node]
    if len(mesh_nodes) != 1 or mesh_nodes[0] not in roots or nodes[mesh_nodes[0]]['mesh'] != 0:
        raise ValueError('Bake the rigid mesh to a single scene root')
    primitives = doc['meshes'][0]['primitives']
    if doc.get('skins') or doc.get('animations') or any(p.get('targets') for p in primitives):
        raise ValueError('Use a pose-aware LOD validator for deformable meshes')
    if any(p.get('mode', 4) != 4 or 'indices' not in p for p in primitives):
        raise ValueError('All primitives must be indexed triangle geometry')
    return nodes[mesh_nodes[0]], primitives


def accessor(doc, data, index, width, dtypes):
    a = doc['accessors'][index]
    type_name = 'SCALAR' if width == 1 else f'VEC{width}'
    if (a['type'] != type_name or a['componentType'] not in dtypes
            or a.get('sparse') or a.get('normalized')):
        raise ValueError(f'Unsupported rigid mesh accessor {index}')
    view = doc['bufferViews'][a['bufferView']]
    dtype = dtypes[a['componentType']]
    byte_width = dtype.itemsize * width
    intra = a.get('byteOffset', 0)
    stride = view.get('byteStride', byte_width)
    start = view.get('byteOffset', 0) + intra
    last = intra + stride * (a['count'] - 1) + byte_width
    if (view.get('buffer', 0) != 0 or a['count'] < 1 or min(intra, start) < 0
            or stride < byte_width or last > view['byteLength'] or start-intra+last > len(data)):
        raise ValueError(f'Accessor {index} exceeds its buffer view')
    return np.ndarray((a['count'], width), dtype, data, start, (stride, dtype.itemsize))


def positions_from(doc, data, primitive):
    return accessor(doc, data, primitive['attributes']['POSITION'], 3, {5126: np.dtype('<f4')})


def indices_from(doc, data, reference):
    return accessor(doc, data, reference, 1, INDEX_TYPES).ravel()


def file_identity(path):
    try:
        info = path.stat()
    except FileNotFoundError:
        return None
    if not stat.S_ISREG(info.st_mode):
        raise ValueError(f'Expected a regular file: {path}')
    return (info.st_dev, info.st_ino) if info.st_ino else None


def require_separate_paths(inputs, outputs):
    """Guard both resolved paths and file identities, including hard links."""
    protected_paths = {path.resolve(): path for path in inputs}
    identities = {}
    for path in protected_paths:
        identity = file_identity(path)
        if identity is not None:
            identities[identity] = protected_paths[path]
    for path in outputs:
        resolved = path.resolve()
        identity = file_identity(resolved)
        if (resolved in protected_paths or identity in identities
                or any(resolved in other.parents or other in resolved.parents for other in protected_paths)):
            raise ValueError(f'Output aliases an input or another output: {path}')
        if path.is_symlink():
            raise ValueError(f'Output must not be a symbolic link: {path}')
        protected_paths[resolved] = path
        if identity is not None:
            identities[identity] = path


def maximum_recipe_size(doc, data, primitives):
    limit = RECIPE_HEADER.size
    for primitive in primitives:
        # Read through the accessor's bounds validation before using its count
        # as a resource limit. Two decreasing triangle streams have at most
        # N-3 and N-6 indices, respectively, measured at 32 bits each.
        count = len(indices_from(doc, data, primitive['indices']))
        if count % 3:
            raise ValueError('Near index count is not a triangle multiple')
        if count >= 9:
            limit += PRIMITIVE_HEADER.size + 4 * (2 * count - 9)
    return limit


def read_recipe(recipe, limit):
    # Allow generous encoder overhead for a single zlib frame while bounding
    # both the initial read and decompressed output by the near topology.
    max_packed = limit + limit // 16 + 64
    with recipe.open('rb') as stream:
        if os.fstat(stream.fileno()).st_size > max_packed:
            raise ValueError('Compressed recipe exceeds the near-derived length limit')
        packed = stream.read(max_packed + 1)
    if len(packed) > max_packed:
        raise ValueError('Compressed recipe exceeds the near-derived length limit')
    decoder = zlib.decompressobj()
    try:
        payload = decoder.decompress(packed, limit + 1)
    except zlib.error as error:
        raise ValueError('Malformed compressed recipe') from error
    if len(payload) > limit or decoder.unconsumed_tail:
        raise ValueError('Decoded recipe exceeds the near-derived length limit')
    if not decoder.eof or decoder.unused_data:
        raise ValueError('Recipe must contain one complete zlib stream with no trailing data')
    return packed, payload


def source_digest(path):
    return hashlib.sha256(path.read_bytes()).digest()


def check_stream(indices, previous, vertices):
    if (not 0 < len(indices) < previous or len(indices) % 3 or indices.max() >= vertices):
        raise ValueError('Each tier must contain fewer valid triangles than the preceding tier')


def generate(source, recipe, library, levels_by_primitive, options=32):
    require_separate_paths([source, library], [recipe])
    doc, data = open_glb(source)
    _, primitives = rigid_primitives(doc)
    if not levels_by_primitive:
        raise ValueError('Select one or more primitives')
    if any('novacoreIndexLods' in p.get('extras', {}) for p in primitives):
        raise ValueError('Generate recipes from a near-only source')
    lib = c.CDLL(str(library.resolve()))
    simplify = lib.meshopt_simplifyWithAttributes
    ptr, size = c.c_void_p, c.c_size_t
    simplify.restype = size
    simplify.argtypes = [ptr, ptr, size, ptr, size, size, ptr, size, ptr, size, ptr, size,
                         c.c_float, c.c_uint, c.POINTER(c.c_float)]
    weights = np.array([.06, .06, .06, .20, .20], dtype='<f4')
    payload = bytearray(RECIPE_HEADER.pack(MAGIC, source_digest(source), len(levels_by_primitive)))
    report = []
    for number, levels in sorted(levels_by_primitive.items()):
        if (not 0 <= number < len(primitives) or len(levels) != 2 or not 0 < levels[1][0] < levels[0][0] < 1
                or any(not isfinite(error) or error < 0 for _, error in levels)):
            raise ValueError(f'Invalid reduction plan for primitive {number}')
        p = primitives[number]
        f32 = {5126: np.dtype('<f4')}
        pos = np.ascontiguousarray(positions_from(doc, data, p))
        normal = accessor(doc, data, p['attributes']['NORMAL'], 3, f32)
        uv = accessor(doc, data, p['attributes']['TEXCOORD_0'], 2, f32)
        if not len(pos) == len(normal) == len(uv):
            raise ValueError(f'Mismatched attribute counts in primitive {number}')
        attributes = np.column_stack((normal, uv)).astype('<f4')
        indices = indices_from(doc, data, p['indices']).astype('<u4')
        if (len(indices) % 3 or indices.max() >= len(pos)
                or not np.isfinite(pos).all() or not np.isfinite(attributes).all()):
            raise ValueError(f'Invalid near topology or vertex data in primitive {number}')
        output = np.empty_like(indices)
        component = 5123 if len(pos) <= 65536 else 5125
        streams, counts, errors = [], [], []
        previous = len(indices)
        for fraction, error_limit in levels:
            error = c.c_float()
            count = simplify(output.ctypes.data, indices.ctypes.data, len(indices), pos.ctypes.data, len(pos), 12,
                             attributes.ctypes.data, 20, weights.ctypes.data, 5, None,
                             max(3, 3 * int(len(indices) * fraction / 3)), error_limit, options, c.byref(error))
            if count > len(output):
                raise ValueError('Meshoptimizer output exceeds its result buffer')
            cut = output[:count]
            check_stream(cut, previous, len(pos))
            streams.append(cut.astype(INDEX_TYPES[component]).tobytes())
            counts.append(count)
            errors.append(round(error.value, 8))
            previous = count
        payload.extend(PRIMITIVE_HEADER.pack(number, component, *counts))
        for stream in streams:
            payload.extend(stream)
        report.append({'primitive': number, 'requested': levels, 'componentType': component,
                       'triangles': [len(indices)//3, *(n//3 for n in counts)], 'relative_errors': errors})
    recipe.parent.mkdir(parents=True, exist_ok=True)
    recipe.write_bytes(zlib.compress(payload, 9))
    return report


def attach(source, destination, recipe):
    require_separate_paths([source, recipe], [destination])
    doc, raw = open_glb(source)
    _, primitives = rigid_primitives(doc)
    packed, payload = read_recipe(recipe, maximum_recipe_size(doc, raw, primitives))
    if len(payload) < RECIPE_HEADER.size:
        raise ValueError('Truncated recipe header')
    version, near_hash, n = RECIPE_HEADER.unpack_from(payload)
    if version != MAGIC or near_hash != source_digest(source) or not 0 < n <= len(primitives):
        raise ValueError('Version, primitive count, or near SHA-256 does not match the recipe')
    if any('novacoreIndexLods' in p.get('extras', {}) for p in primitives):
        raise ValueError('Use a near-only GLB as input')
    data = bytearray(raw)
    cursor = RECIPE_HEADER.size
    last = -1
    for _ in range(n):
        if cursor + PRIMITIVE_HEADER.size > len(payload):
            raise ValueError('Truncated recipe primitive')
        number, component, *counts = PRIMITIVE_HEADER.unpack_from(payload, cursor)
        cursor += PRIMITIVE_HEADER.size
        if not last < number < len(primitives) or component not in INDEX_TYPES:
            raise ValueError('Out-of-order primitive or unsupported index component type')
        last = number
        p = primitives[number]
        levels = []
        vertices = doc['accessors'][p['attributes']['POSITION']]['count']
        previous = doc['accessors'][p['indices']]['count']
        dtype = INDEX_TYPES[component]
        for count in counts:
            end = cursor + count * dtype.itemsize
            if end > len(payload):
                raise ValueError('Truncated LOD index stream')
            stream = payload[cursor:end]
            check_stream(np.frombuffer(stream, dtype=dtype), previous, vertices)
            data.extend(b'\0' * (-len(data) % 4))
            view = len(doc['bufferViews'])
            doc['bufferViews'].append({'buffer': 0, 'byteOffset': len(data),'byteLength': len(stream), 'target': 34963})
            data.extend(stream)
            levels.append(len(doc['accessors']))
            doc['accessors'].append({'bufferView': view, 'componentType': component, 'count': count, 'type': 'SCALAR'})
            cursor, previous = end, count
        p.setdefault('extras', {})['novacoreIndexLods'] = levels
    if cursor != len(payload):
        raise ValueError('Unexpected trailing recipe bytes')
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(encode(doc, data))
    return packed


def compare_streams(near_doc, near_data, doc, data):
    _, near_primitives = rigid_primitives(near_doc)
    _, primitives = rigid_primitives(doc)
    if len(near_primitives) != len(primitives):
        raise ValueError('Primitive layout changed')
    cleaned = copy.deepcopy(doc)
    accessor_index = len(near_doc['accessors'])
    view_index = len(near_doc['bufferViews'])
    expected_offset = len(near_data)
    index_streams = []
    for number, p in enumerate(primitives):
        near = near_primitives[number]
        full = indices_from(near_doc, near_data, near['indices'])
        extras = p.get('extras', {}).get('novacoreIndexLods')
        if extras is None:
            index_streams.append((full, full, full))
            continue
        if extras != [accessor_index, accessor_index + 1]:
            raise ValueError('Two sequential LOD accessors are required for each selected primitive')
        levels = [full]
        for appended in extras:
            a = doc['accessors'][appended]
            dtype = INDEX_TYPES[a['componentType']]
            offset = (expected_offset + 3) & ~3
            length = a['count'] * dtype.itemsize
            if a != {'bufferView': view_index, 'componentType': a['componentType'], 'count': a['count'], 'type': 'SCALAR'}:
                raise ValueError('Irregular LOD accessor')
            if doc['bufferViews'][view_index] != {'buffer': 0, 'byteOffset': offset, 'byteLength': length, 'target': 34963}:
                raise ValueError('Irregular LOD index view')
            indices = indices_from(doc, data, appended)
            check_stream(indices, len(levels[-1]), len(positions_from(near_doc, near_data, near)))
            levels.append(indices)
            if any(data[expected_offset:offset]):
                raise ValueError('Invalid binary padding between index buffers')
            expected_offset = offset + length
            accessor_index += 1
            view_index += 1
        cp = cleaned['meshes'][0]['primitives'][number]
        del cp['extras']['novacoreIndexLods']
        if 'extras' not in near and not cp['extras']:
            del cp['extras']
        index_streams.append(tuple(levels))
    if view_index == len(near_doc['bufferViews']) or len(data) != ((expected_offset + 3) & ~3):
        raise ValueError('Invalid binary size or missing LOD streams')
    if (accessor_index != len(doc['accessors']) or view_index != len(doc['bufferViews'])
            or doc['buffers'][0]['byteLength'] != expected_offset or any(data[expected_offset:])):
        raise ValueError('Unexpected bytes or schema after the last LOD stream')
    del cleaned['accessors'][len(near_doc['accessors']):]
    del cleaned['bufferViews'][len(near_doc['bufferViews']):]
    cleaned['buffers'][0]['byteLength'] = near_doc['buffers'][0]['byteLength']
    if cleaned != near_doc or data[:len(near_data)] != near_data:
        raise ValueError('Near binary prefix, PBR bindings, scene, or topology changed')
    return index_streams


def world_positions(positions, node):
    v = np.asarray(positions, dtype=np.float64)
    if 'matrix' in node:
        transform = np.asarray(node['matrix']).reshape((4,4), order='F')
        return v @ transform[:3,:3].T + transform[:3,3]
    v = v * node.get('scale', [1,1,1])
    quaternion = np.asarray(node.get('rotation', [0,0,0,1]), dtype=np.float64)
    if not np.isclose(np.linalg.norm(quaternion), 1):
        raise ValueError('Non-unit root quaternion')
    twice_cross = 2*np.cross(quaternion[:3], v)
    return v + quaternion[3] * twice_cross + np.cross(quaternion[:3], twice_cross) + node.get('translation', [0,0,0])


def render_mask(triangles, shape):
    mask = np.zeros(shape, dtype=np.uint8)
    for triangle in triangles:
        cv2.fillConvexPoly(mask, triangle, 1)
    return mask


def iou(before, after):
    union = np.count_nonzero(before | after)
    return float(np.count_nonzero(before & after) / union) if union else 1.0


def compare_projections(positions, index_streams, threshold):
    combined = np.concatenate(positions)
    results = []
    reduced = [i for i, stream in enumerate(index_streams) if len(stream[0]) != len(stream[1])]
    for level, sizes in enumerate(VIEWS, start=1):
        for pixels in sizes:
            samples = []
            for pitch in ELEVATIONS:
                p = radians(pitch)
                for yaw in YAWS:
                    a = radians(yaw)
                    span = np.array([[cos(a), 0, sin(a)], [sin(a)*sin(p), cos(p), -cos(a)*sin(p)]])
                    xy = combined @ span.T
                    low, high = xy.min(axis=0), xy.max(axis=0)
                    if high[1] <= low[1]:
                        raise ValueError('Zero projected asset height')
                    scale = SUPERSAMPLING * pixels / (high[1] - low[1])
                    shape = (SUPERSAMPLING*pixels + 12, int(ceil((high[0]-low[0])*scale)) + 12)
                    combined_near, combined_lod = (np.zeros(shape,dtype=np.uint8) for _ in range(2))
                    sample = {'yaw':yaw,'elevation':pitch,'primitive_iou':{}}
                    for i,(vertices,streams) in enumerate(zip(positions,index_streams,strict=True)):
                        projected = vertices @ span.T
                        projected = np.column_stack((projected[:,0]-low[0],high[1]-projected[:,1]))
                        points = np.rint(projected * scale + 5).astype('i4')
                        near = render_mask(points[streams[0].reshape(-1,3)],shape)
                        combined_near |= near
                        if i in reduced:
                            lod = render_mask(points[streams[level].reshape(-1,3)],shape)
                            sample['primitive_iou'][str(i)] = round(iou(near,lod),7)
                            combined_lod |= lod
                        else:
                            combined_lod |= near
                    sample['combined_iou'] = round(iou(combined_near,combined_lod),7)
                    samples.append(sample)
            combined_min = min(sample['combined_iou'] for sample in samples)
            primitive_min = {str(i):min(s['primitive_iou'][str(i)] for s in samples) for i in reduced}
            results.append({'tier':level,'projected_height_px':pixels,'combined_minimum_iou':combined_min,
                            'primitive_minimum_iou':primitive_min,'samples':samples,
                            'passes': min([combined_min, *primitive_min.values()]) >= threshold})
    return results


def validate(source, destination, evidence, threshold=MIN_IOU):
    require_separate_paths([source, destination], [evidence])
    near_doc, near_data = open_glb(source)
    doc, data = open_glb(destination)
    streams = compare_streams(near_doc,near_data,doc,data)
    node, near_primitives = rigid_primitives(near_doc)
    positions = [world_positions(positions_from(near_doc,near_data,p),node) for p in near_primitives]
    if not all(np.isfinite(v).all() for v in positions):
        raise ValueError('Invalid transformed position')
    views = compare_projections(positions, streams, threshold)
    report = {'near_sha256':source_digest(source).hex(),'candidate_sha256':source_digest(destination).hex(),
              'near_asset_bytes':source.stat().st_size,'candidate_asset_bytes':destination.stat().st_size,
              'preserved_near_bin_prefix_bytes':len(near_data),'added_index_bin_bytes':len(data)-len(near_data),
              'triangles_total': [sum(len(i)//3 for i in tier) for tier in zip(*streams)],
              'triangles_by_primitive':[[len(i)//3 for i in levels] for levels in streams],
              'index_components_by_primitive':[[doc['accessors'][x]['componentType'] for x in p.get('extras',{}).get('novacoreIndexLods',[])]
                                               for p in doc['meshes'][0]['primitives']],
              'required_minimum_iou':threshold,'elevation_degrees':ELEVATIONS,'supersampling':SUPERSAMPLING,
              'projections':views,'passed':all(v['passes'] for v in views)}
    evidence.parent.mkdir(parents=True, exist_ok=True)
    evidence.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
    if not report['passed']:
        rejected = [(v['tier'],v['projected_height_px'],v['combined_minimum_iou'],v['primitive_minimum_iou']) for v in views if not v['passes']]
        raise ValueError(f'Projected silhouettes below {threshold}: {rejected}')
    return report
