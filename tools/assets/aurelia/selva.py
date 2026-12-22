"""Cook displaced park soil from verified Poly Haven CC0 scans."""

import argparse
import hashlib
import io
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image
from canopy import pack
from cook import KIT, load_cooker, write_json

HERE = Path(__file__).resolve().parent
SCRIPT = 'tools/assets/aurelia/selva.py'


def encoded(image, size, fmt):
    out = io.BytesIO()
    image.convert('RGB').resize((size, size), Image.Resampling.LANCZOS).save(
        out, format=fmt, **({'quality': 92, 'subsampling': 0} if fmt == 'JPEG' else {})
    )
    return out.getvalue()


def geometry(height, seed):
    count = 37
    samples = np.asarray(height.convert('L').resize((count, count), Image.Resampling.LANCZOS)) / 255.0
    vertices = []
    for j in range(count):
        v = j / (count - 1) * 2 - 1
        for i in range(count):
            u = i / (count - 1) * 2 - 1
            x = u * math.sqrt(1 - v * v / 2)
            z = v * math.sqrt(1 - u * u / 2)
            theta = math.atan2(z, x)
            irregular = 1 + .055 * math.sin(5 * theta + seed) + .035 * math.sin(9 * theta + seed)
            edge = max(0.0, 1 - max(abs(u), abs(v)))
            y = .004 + min(1.0, edge * 5) * (.025 + .055 * samples[j, i])
            vertices.append([2 * x * irregular, y, 1.5 * z * irregular, 0, 1, 0, i / (count - 1), j / (count - 1)])
    triangles = []
    for j in range(count - 1):
        for i in range(count - 1):
            a = j * count + i
            triangles.extend([[a, a + count, a + 1], [a + 1, a + count, a + count + 1]])
    return np.array(vertices, dtype='<f4'), np.array(triangles, dtype='<u2')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root', type=Path, required=True)
    parser.add_argument('--output-root', type=Path, required=True)
    args = parser.parse_args()
    records = []
    art = load_cooker(HERE.parent, 'architecture')
    for seed, source in enumerate(json.loads((HERE / 'selva_sources.json').read_text(encoding='utf-8'))):
        images = {}
        for key, channel in source['channels'].items():
            data = (args.source_root / channel['file']).read_bytes()
            if hashlib.sha256(data).hexdigest() != channel['sha256']:
                raise ValueError('Source hash mismatch: ' + channel['file'])
            images[key] = Image.open(io.BytesIO(data)).copy()
        textures = {'diff.jpg': encoded(images['diff'], 1024, 'JPEG'), 'arm.png': encoded(images['arm'], 256, 'PNG'), 'normal.png': encoded(images['nor_gl'], 512, 'PNG')}
        name = 'env_aur_selva_' + source['key']
        relative = KIT / (name + '.glb')
        data, faces, dimensions, sizes = pack(art, name, textures, *geometry(images['disp'], seed), material_name='Aurelia soil', metallic_factor=1)
        path = args.output_root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        meta = {'id': name, 'source': SCRIPT, 'export': relative.as_posix(), 'category': 'environment', 'scale_meters': True, 'runtime_up_axis': 'Y', 'gameplay_forward_axis': '+Z', 'origin': 'base_center', 'dimensions_m': dimensions, 'collision': 'visual_only', 'sockets': [], 'lods': [], 'triangles': faces, 'texture_sizes': sizes, 'license': source['license'], 'attribution': source, 'sha256': hashlib.sha256(data).hexdigest()}
        write_json(path.with_suffix('.metadata.json'), meta)
        records.append({'id': name, 'kind': 'mesh', 'source': SCRIPT, 'cooked': relative.as_posix(), 'streamable': True, 'priority': 40, 'estimated_bytes': len(data), 'tags': ['environment', 'aurelia', 'nature', 'ground', 'pbr', 'cc0', 'category:Nature/Ground']})
        print(name, faces, dimensions, len(data))
    write_json(args.output_root / 'selva.json', records)


if __name__ == '__main__':
    main()
