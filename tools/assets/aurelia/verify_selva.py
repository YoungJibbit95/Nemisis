"""Offline validation of the authored soil kit and its catalog entries."""

import hashlib
import json
import struct
from pathlib import Path


def verify_selva(root):
    root = Path(root)
    manifest = json.loads((root / 'tools/assets/aurelia/selva_sources.json').read_bytes())
    catalog = {x['id']: x for x in json.loads((root / 'configs/assets/nemisis_assets.json').read_bytes())['assets']}
    for source in manifest:
        name = 'env_aur_selva_' + source['key']
        path = root / 'assets/generated/aurelia' / (name + '.glb')
        meta = json.loads(path.with_suffix('.metadata.json').read_bytes())
        data = path.read_bytes()
        assert hashlib.sha256(data).hexdigest() == meta['sha256']
        assert meta['attribution'] == source and source['license'] == 'CC0-1.0'
        assert catalog[name]['cooked'] == path.relative_to(root).as_posix()
        assert catalog[name]['estimated_bytes'] == len(data)
        magic, version, length, json_len, typ = struct.unpack_from('<4sIIII', data)
        assert (magic, version, length, typ) == (b'glTF', 2, len(data), 0x4e4f534a)
        chunk = data[20:20 + json_len]
        assert b'\\u' not in chunk
        doc = json.loads(chunk)
        assert len(doc['meshes']) == 1 and len(doc['meshes'][0]['primitives']) == 1
        primitive = doc['meshes'][0]['primitives'][0]
        assert doc['accessors'][primitive['indices']]['count'] == 2592 * 3
        x, y, z = meta['dimensions_m']
        assert 3.8 < x < 4.5 and 2.8 < z < 3.4 and 0 < y < .1
        assert len(doc['images']) == 3 and len(doc['materials']) == 1
    print('Verified three CC0 soil meshes, source metadata and catalog entries')
