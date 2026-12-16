"""Preserve broadleaf crown coverage through opaque geometric leaf LODs."""

import copy

import numpy as np

import static_multi_prop_lods as lod

SHAPE = 'tree_small_02_leaf_coverage'
LEAF_MATERIAL = 'tree_small_02_leaves'
ATTRIBUTES = {'POSITION': 3, 'NORMAL': 3, 'TEXCOORD_0': 2}
FLOAT_TYPES = {5126: np.dtype('<f4')}


def _leaf_groups(points, triangles):
    # Use a position weld only for connectivity. Original normal and UV
    # seams stay in the output as separate vertices.
    rounded = np.rint(points.astype('f8') * 1.0e5).astype('i4')
    _, vertex_ids = np.unique(rounded, axis=0, return_inverse=True)
    links = np.arange(int(vertex_ids.max()) + 1, dtype='i4')

    def find(index):
        while index != links[index]:
            parent = links[index]
            links[index] = links[parent]
            index = links[index]
        return index

    for first, second, third in vertex_ids[triangles]:
        root = find(first)
        links[find(second)] = root
        links[find(third)] = root
    group_roots = np.array([find(i) for i in range(len(links))], dtype='i4')
    return np.unique(group_roots[vertex_ids], return_inverse=True)[1]


def _expand(points, tiers):
    groups = _leaf_groups(points, tiers[0])
    count = int(groups.max()) + 1
    low = np.full((count, 3), np.inf)
    high = np.full((count, 3), -np.inf)
    np.minimum.at(low, groups, points)
    np.maximum.at(high, groups, points)
    centers = (low + high) * 0.5
    diagonal = np.linalg.norm(high - low, axis=1)
    corners = points[tiers[0]]
    areas = np.linalg.norm(np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), axis=1) * 0.5
    patch_area = np.bincount(groups[tiers[0][:, 0]], weights=areas, minlength=count)
    visible = (diagonal >= 0.018) & (patch_area >= 0.000025)

    # Replace disconnected speckling with more coverage from the surfaces
    # already in the crown. Each retained patch grows around its own center.
    growth = np.interp(diagonal, [0.018, 0.06, 0.12, 0.19], [1.84, 1.66, 1.46, 1.25])
    moved = (centers[groups] + (points - centers[groups]) * growth[groups, None]).astype('<f4')
    kept = []
    for tier in tiers:
        triangle_groups = groups[tier]
        if not np.all(triangle_groups == triangle_groups[:, :1]):
            raise ValueError('Tree LOD connects independent leaf patches')
        kept.append(tier[visible[triangle_groups[:, 0]]])

    if not 0 < len(kept[2]) < len(kept[1]) < len(kept[0]):
        raise ValueError('Crown treatment must preserve three decreasing index tiers')
    if any(len(after) >= len(before) for after, before in zip(kept, tiers, strict=True)):
        raise ValueError('Crown treatment must trim work in every tier')
    used = np.unique(np.concatenate([tier.ravel() for tier in kept]))
    lod.check_stream(kept[0].ravel(), tiers[0].size, len(points))
    shift = np.max(np.abs(np.stack((moved[used].min(axis=0) - points.min(axis=0),
                                   moved[used].max(axis=0) - points.max(axis=0)))))
    if shift >= 0.07:
        raise ValueError('Crown treatment changes the existing asset envelope by more than 7 cm')
    old_area = float(areas.sum())
    full_groups = groups[tiers[0][:, 0]]
    retained = visible[full_groups]
    new_area = float(np.sum(areas[retained] * growth[full_groups[retained]] ** 2))
    if not old_area < new_area <= 3.0 * old_area:
        raise ValueError('Crown surface coverage moved outside the authored range')

    remap = np.full(len(points), -1, dtype='i4')
    remap[used] = np.arange(len(used))
    reduced = [remap[tier].astype(tier.dtype).reshape(-1, 1) for tier in kept]
    evidence = {
        'method': SHAPE,
        'leaf_fragments_before': count,
        'leaf_fragments_after': int(visible.sum()),
        'leaf_triangles_before': [len(tier) for tier in tiers],
        'leaf_triangles_after': [len(tier) for tier in kept],
        'leaf_surface_before_m2': round(old_area, 6),
        'leaf_surface_after_m2': round(new_area, 6),
        'maximum_bound_shift_m': round(float(shift), 6),
    }
    return moved[used], used, reduced, evidence


def _repack(doc, data, accessors):
    replacements = {}
    for number, array in accessors.items():
        spec = doc['accessors'][number]
        buffer_view = spec['bufferView']
        if (spec.get('byteOffset', 0) != 0 or buffer_view in replacements
                or sum(other['bufferView'] == buffer_view for other in doc['accessors']) != 1
                or 'byteStride' in doc['bufferViews'][buffer_view]):
            raise ValueError('Leaf replacement requires its own tightly packed GLB buffer view')
        spec['count'] = len(array)
        if 'min' in spec:
            spec['min'] = array.min(axis=0).tolist()
        if 'max' in spec:
            spec['max'] = array.max(axis=0).tolist()
        replacements[buffer_view] = array.tobytes()

    packed = bytearray()
    for number, view in enumerate(doc['bufferViews']):
        old_start = view.get('byteOffset', 0)
        payload = replacements.get(number)
        if payload is None:
            payload = data[old_start:old_start + view['byteLength']]
        view['byteOffset'] = len(packed)
        view['byteLength'] = len(payload)
        packed.extend(payload)
        packed.extend(b'\0' * (-len(payload) % 4))
    return packed


def _near_only(doc, data, leaf_lods):
    near = copy.deepcopy(doc)
    _, primitives = lod.rigid_primitives(near)
    selected = [p for p in primitives if p.get('extras', {}).get('novacoreIndexLods')]
    if len(selected) != 1:
        raise ValueError('Expected only the leaf primitive to carry index LODs')
    selected[0]['extras'].pop('novacoreIndexLods')
    if not selected[0]['extras']:
        selected[0].pop('extras')
    views = [near['accessors'][level]['bufferView'] for level in leaf_lods]
    if (leaf_lods != list(range(len(near['accessors']) - 2, len(near['accessors'])))
            or views != list(range(len(near['bufferViews']) - 2, len(near['bufferViews'])))):
        raise ValueError('Crown treatment expects appended LOD views')
    span = near['bufferViews'][views[0]]['byteOffset']
    del near['accessors'][leaf_lods[0]:]
    del near['bufferViews'][views[0]:]
    return lod.encode(near, data[:span])


def apply_crown(source, destination, treated_near, shape):
    """Emit the treated GLB and a near-only reference for the normal LOD gate."""
    if shape != SHAPE:
        raise ValueError(f'Unknown tree crown treatment: {shape}')
    lod.require_separate_paths([source], [destination, treated_near])
    doc, data = lod.open_glb(source)
    _, primitives = lod.rigid_primitives(doc)
    leaves = [p for p in primitives if doc['materials'][p['material']]['name'] == LEAF_MATERIAL]
    if len(leaves) != 1 or len(primitives) != 3:
        raise ValueError('Tree Small 02 primitive layout changed')
    leaf = leaves[0]
    attrs = leaf['attributes']
    leaf_lods = leaf.get('extras', {}).get('novacoreIndexLods', [])
    if set(attrs) != ATTRIBUTES.keys() or len(leaf_lods) != 2:
        raise ValueError('Crown treatment expects tree attributes and two index levels')
    index_ids = [leaf['indices'], *leaf_lods]
    tiers = [lod.indices_from(doc, data, i).reshape(-1, 3) for i in index_ids]
    points = lod.positions_from(doc, data, leaf)
    crown, retained, indices, evidence = _expand(points, tiers)
    replacements = {attrs['POSITION']: crown}
    for key in ('NORMAL', 'TEXCOORD_0'):
        replacements[attrs[key]] = lod.accessor(doc, data, attrs[key], ATTRIBUTES[key], FLOAT_TYPES)[retained]
    replacements.update(zip(index_ids, indices, strict=True))
    packed = _repack(doc, data, replacements)
    all_points = [lod.positions_from(doc, packed, p) for p in primitives]
    low = np.min([positions.min(axis=0) for positions in all_points], axis=0)
    high = np.max([positions.max(axis=0) for positions in all_points], axis=0)
    if abs(low[1]) > 1e-5:
        raise ValueError('Crown treatment moved the bottom pivot')
    evidence['dimensions_m'] = [round(float(value), 5) for value in high - low]
    destination.write_bytes(lod.encode(doc, packed))
    treated_near.write_bytes(_near_only(doc, packed, leaf_lods))
    return evidence
