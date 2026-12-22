"""Check market assets and the linked, traversable gallery and park geometry."""

import hashlib
import json
import struct
from collections import Counter
from pathlib import Path

from world_precision import same_scalar


def verify_botteghe(root, objects, by_id):
    root = Path(root)
    placed = {item['id']: item for item in objects}
    counts = Counter(item.get('assetId') for item in objects)
    for kind, minimum in [('market', 30), ('planter', 12), ('sign', 8)]:
        name = 'env_aur_bottega_' + kind
        row = by_id[name]
        path = root / row['cooked']
        data = path.read_bytes()
        meta = json.loads(path.with_suffix('.metadata.json').read_bytes())
        assert row['id'] == meta['id'] == name and row['estimated_bytes'] == len(data)
        assert hashlib.sha256(data).hexdigest() == meta['sha256']
        assert meta['export'] == row['cooked'] and meta['source'] == row['source']
        magic, version, size, json_size, chunk_type = struct.unpack_from('<4sIIII', data)
        assert (magic, version, size, chunk_type) == (b'glTF', 2, len(data), 0x4e4f534a)
        gltf = json.loads(data[20:20 + json_size])
        assert len(gltf['meshes']) == 1 and len(gltf['meshes'][0]['primitives']) == 1
        assert counts[name] >= minimum, (name, counts[name])
    shelves = [x for x in objects if x['id'].startswith('aur-lib-obj-')]
    assert len(shelves) == 32
    for shelf in shelves:
        core = placed[shelf['id'].removeprefix('aur-lib-')]
        assert core['blocksMovement'] and core['position'][::2] == shelf['position'][::2]
        half = core['halfExtents']
        yaw = shelf['rotationDegrees'][1] % 180
        assert (half[0] > half[2]) if yaw == 0 else (half[0] < half[2])
    vaults = [x for x in objects if x['id'].startswith('aur-vault-')]
    assert len(vaults) == 20 and all(same_scalar(x['position'][1], 7.6) for x in vaults)
    for mesh, support in [('aur-giardino-bridge-deck', 'obj-0028'), ('aur-giardino-bridge-rail-west', 'obj-0029'), ('aur-giardino-bridge-rail-east', 'obj-0030')]:
        a, b = placed[mesh], placed[support]
        assert b['blocksMovement'] and a['position'][::2] == b['position'][::2]
        assert a['scale'] == [1, 1, 1] and a['rotationDegrees'] == [0, 0, 0]
    deck = placed['obj-0028']
    assert same_scalar(deck['position'][1] + deck['halfExtents'][1], 0.24)
    print('Verified market meshes, stocked gallery, vaulted roof and bridge supports')
