"""Derive the playable A1 observer from its original skinned Blender export."""

import argparse
import json
import struct
from pathlib import Path

from cook_operator_lods import append_observer_lods, open_glb, regenerate
from static_prop_lods import encode

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "assets/export/gltf/characters/chr_a1_stylized_operator_01.glb"
ASSET = "chr_a1_field_observer_01"
RESULT = ROOT / "assets/generated/studio" / (ASSET + ".glb")
RECIPE = ROOT / "assets/metadata/a1_field_observer_index_lods.json"
PAYLOAD = RECIPE.with_suffix(".bin.zlib")
LANDING = ROOT / "assets/metadata/a1_field_observer_landing.json"


def append_landing(doc, binary):
    """Mount only the authored local pose tracks on the existing observer skin."""
    nodes = {node['name']: index for index, node in enumerate(doc['nodes'])}
    samplers, channels = [], []
    time_accessors = {}

    def append_floats(kind, values, bounds=None):
        binary.extend(b'\0' * (-len(binary) % 4))
        offset = len(binary)
        for sample in values:
            binary.extend(struct.pack('<' + 'f' * len(sample), *sample))
        index = len(doc['bufferViews'])
        doc['bufferViews'].append(dict(buffer=0, byteOffset=offset, byteLength=len(binary) - offset))
        accessor = dict(bufferView=index, componentType=5126, count=len(values), type=kind)
        if bounds:
            accessor.update(min=[bounds[0]], max=[bounds[-1]])
        doc['accessors'].append(accessor)
        return len(doc['accessors']) - 1

    for track in json.loads(LANDING.read_text(encoding="utf-8")):
        times = tuple(track['times'])
        if times not in time_accessors:
            time_accessors[times] = append_floats('SCALAR', [(t,) for t in times], times)
        path = track['path']
        output = append_floats({'rotation': 'VEC4', 'translation': 'VEC3'}[path], track['values'])
        channels.append(dict(sampler=len(samplers), target=dict(node=nodes[track['joint']], path=path)))
        samplers.append(dict(input=time_accessors[times], output=output, interpolation="LINEAR"))
    doc['animations'].append(dict(name=ASSET + '_land', samplers=samplers, channels=channels))


def cook(destination):
    doc, raw = open_glb(SOURCE)
    binary = bytearray(raw[:doc['buffers'][0]['byteLength']])
    append_observer_lods(doc, binary, SOURCE, RECIPE, PAYLOAD)
    # The gallery file retains the editor's head, pelvis, torso and capsule guides.
    # Native runtime extracts the mesh list, so prune both meshes and their references.
    node_meshes = {n['mesh'] for n in doc['nodes'] if 'skin' in n and 'mesh' in n}
    mapping = {index: ordinal for ordinal, index in enumerate(sorted(node_meshes))}
    doc['meshes'] = [doc['meshes'][index] for index in sorted(node_meshes)]
    assert len(doc['meshes']) == 7
    for node in doc['nodes']:
        if 'mesh' in node:
            original = node.pop('mesh')
            if original in mapping:
                node['mesh'] = mapping[original]
    # The original weapon root is hand-owned. Attach the equipment to the spine
    # before either arm is solved. The local translation is measured in metres.
    spine = next(n for n in doc['nodes'] if n['name'] == 'spine')
    spine.setdefault('children', []).append(len(doc['nodes']))
    doc['nodes'].append({'name': 'socket_field_ready', 'translation': [-0.03, 0.36, 0.16]})
    append_landing(doc, binary)
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(encode(doc, bytes(binary)))
    meta = json.loads(SOURCE.with_suffix('.metadata.json').read_text(encoding='utf-8'))
    meta.update(id=ASSET, export=RESULT.relative_to(ROOT).as_posix(), bytes=destination.stat().st_size,
                collision='server character controller', generated_by='tools/assets/cook_a1_match_operator.py')
    meta['sockets'].append('socket_field_ready')
    meta['animation_clips'].append(ASSET + '_land')
    meta['animation_clip_roles'][ASSET + '_land'] = 'land'
    meta.pop('preview_hidden_nodes', None)  # Guide meshes were pruned above.
    meta.pop('generated_at_utc', None)
    meta['index_lods'] = {r['material']: [r['original_indices'], *(v['indices'] for v in r['levels'])]
                          for r in json.loads(RECIPE.read_text())['primitives']}
    primitives = [p for mesh in doc['meshes'] for p in mesh['primitives']]
    meta['stats'] = {'mesh_objects': len(doc['meshes']),
                     'vertices': sum(doc['accessors'][p['attributes']['POSITION']]['count'] for p in primitives),
                     'triangles_estimate': sum(doc['accessors'][p['indices']]['count'] // 3 for p in primitives)}
    destination.with_suffix('.metadata.json').write_text(json.dumps(meta, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--regenerate', type=Path, metavar='MESHOPTIMIZER_DLL')
    parser.add_argument('--output', type=Path, default=RESULT)
    options = parser.parse_args()
    if options.regenerate:
        regenerate(options.regenerate, source=SOURCE, metadata=RECIPE, payload_file=PAYLOAD,
                   skinned_only=True, simplifier='meshoptimizer 1.1', options=1 << 5,
                   targets=((0.72, 0.005), (0.56, 0.008)))
    cook(options.output)
