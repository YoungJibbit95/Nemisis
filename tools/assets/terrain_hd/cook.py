"""Cook the pinned 2K terrain library. The source cache is offline by default."""

import argparse
from contextlib import ExitStack
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess
import tempfile
from urllib.parse import urlparse
import zipfile

import numpy as np
from PIL import Image


ROOT = Path(__file__).resolve().parents[3]
KIT = Path('assets/generated/terrain_hd')
SOURCE = 'tools/assets/terrain_hd/cook.py'
LIMIT = 25 * 1024**2
TOP_M = 0.1


def digest(data):
    return hashlib.sha256(data).hexdigest()


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8', newline='\n')


def verified_source(entry, cache, download):
    name = entry['file']
    path = cache / name
    if not path.exists() and download:
        url = urlparse(entry['url'])
        expected = (
            url.scheme == 'https' and
            (url.netloc == 'ambientcg.com' and url.path == '/get' and url.query == f'file={name}' or
             url.netloc == 'dl.polyhaven.org' and url.path.startswith('/file/ph-assets/Textures/')
             and url.path.endswith('/' + name) and not url.query)
        )
        if not expected:
            raise ValueError(f'{name}: unexpected source URL')
        cache.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=cache) as temporary:
            target = Path(temporary) / name
            subprocess.run([
                'curl', '--disable', '--fail', '--silent', '--show-error', '--location',
                '--proto', '=https', '--proto-redir', '=https', '--max-redirs', '4',
                '--max-time', '120', '--retry', '2', '--max-filesize', str(entry['bytes']),
                '--user-agent', 'Nemisis-NovaCore/1.0 (offline environment cook)',
                '--output', str(target), entry['url'],
            ], check=True)
            payload = target.read_bytes()
            if len(payload) != entry['bytes'] or digest(payload) != entry['sha256']:
                raise ValueError(f'{name}: upstream data changed')
            target.replace(path)
            return payload
    payload = path.read_bytes()
    if len(payload) != entry['bytes'] or digest(payload) != entry['sha256']:
        raise ValueError(f'{name}: cache differs from pinned source')
    return payload


def read_maps(item, cache, download):
    with ExitStack() as stack:
        if 'archive' in item:
            raw = verified_source(item['archive'], cache, download)
            archive = stack.enter_context(zipfile.ZipFile(io.BytesIO(raw)))
            maps = {channel: archive.read(name) for channel, name in item['maps'].items()}
        else:
            maps = {channel: verified_source(entry, cache, download)
                    for channel, entry in item['maps'].items()}
        images = {channel: stack.enter_context(Image.open(io.BytesIO(raw), formats=['JPEG', 'PNG']))
                  for channel, raw in maps.items()}
        size = tuple(item['pixels'])
        for channel, image in images.items():
            if image.size != size:
                raise ValueError(f"{item['asset']}/{channel}: source resolution {image.size} differs from {size}")
        ao = to_grayscale8(images['occlusion'])
        rough = to_grayscale8(images['roughness'])
        orm = png(Image.merge('RGB', (ao, rough, Image.new('L', size, 0))))
        if images['basecolor'].format != 'JPEG' or images['basecolor'].mode != 'RGB':
            raise ValueError(f"{item['asset']}: expected original RGB JPEG base color")
        if images['normal'].format == 'JPEG':
            normal = (jpeg(images['normal'], quality=96), 'image/jpeg')
        else:
            # Eight-bit OpenGL normals are sufficient for glTF and avoid a second JPEG encode.
            normal_data = Image.fromarray(np.asarray(images['normal'].convert('RGB')))
            normal = (png(normal_data), 'image/png')
        height = np.asarray(images['height'])
        if height.ndim != 2:
            if not np.all(height[:, :, :1] == height[:, :, :3]):
                raise ValueError(f"{item['asset']}: height map must be grayscale")
            height = height[:, :, 0]
        basecolor = jpeg(images['basecolor'], quality=94) if 'archive' in item else maps['basecolor']
        return (basecolor, 'image/jpeg'), normal, (orm, 'image/png'), height


def to_grayscale8(image):
    if image.mode in ('I', 'I;16', 'I;16B'):
        return Image.fromarray(((np.asarray(image, dtype=np.uint32) + 128) // 257).astype('uint8'))
    return image.convert('L')


def jpeg(image, quality):
    binary = io.BytesIO()
    image.save(binary, 'JPEG', quality=quality, subsampling=0, optimize=True)
    return binary.getvalue()


def png(image):
    binary = io.BytesIO()
    image.save(binary, 'PNG', compress_level=6)
    return binary.getvalue()


def normalized(arr):
    return arr / np.linalg.norm(arr, axis=-1, keepdims=True)


def geometry(item, height):
    width, depth = item['dimensions_m']
    cols, rows = item['grid']
    block_x, block_z = height.shape[1] // cols, height.shape[0] // rows
    # Average around each grid point and wrap both axes to keep shared edges identical.
    shifted = np.roll(height, (block_z // 2, block_x // 2), axis=(0, 1))
    samples = shifted.reshape(rows, block_z, cols, block_x).mean(axis=(1, 3))
    low, high = np.percentile(samples, (2, 98))
    if high <= low:
        raise ValueError(f"{item['asset']}: no usable height variation")
    samples = TOP_M + item['relief_m'] * (np.clip((samples - low) / (high - low), 0, 1) - 1)
    gx = (np.roll(samples, -1, axis=1) - np.roll(samples, 1, axis=1)) * cols / (2 * width)
    gz = (np.roll(samples, -1, axis=0) - np.roll(samples, 1, axis=0)) * rows / (2 * depth)
    samples, gx, gz = (np.pad(data, [(0, 1), (0, 1)], mode='wrap') for data in (samples, gx, gz))
    u, v = np.meshgrid(np.linspace(0, 1, cols + 1), np.linspace(0, 1, rows + 1))
    points = np.stack(((u - 0.5) * width, samples, (v - 0.5) * depth), axis=-1)
    normals = normalized(np.stack((-gx, np.ones_like(gx), -gz), axis=-1))
    tangent = normalized(np.stack((np.ones_like(gx), gx, np.zeros_like(gx)), axis=-1))
    tangent = np.concatenate((tangent, -np.ones_like(gx)[..., None]), axis=-1)
    uv = np.stack((u, v), axis=-1)
    attributes = {key: [array.reshape(-1, array.shape[-1])] for key, array in
                  [('POSITION', points), ('NORMAL', normals), ('TANGENT', tangent), ('TEXCOORD_0', uv)]}
    first = np.arange((rows + 1) * (cols + 1)).reshape(rows + 1, cols + 1)[:-1, :-1]
    stride = cols + 1
    indices = [np.stack((first, first + stride, first + 1,
                         first + 1, first + stride, first + stride + 1), axis=-1).ravel()]
    offset = points.shape[0] * points.shape[1]
    # Hard edges and four skirts give the reusable 2 m modules a solid silhouette.
    for edge, edge_uv, normal, direction, inset in (
        (points[0], uv[0], (0, 0, -1), (1, 0, 0, 1), (0, .04)),
        (points[:, -1], uv[:, -1], (1, 0, 0), (0, 1, 0, 1), (-.04, 0)),
        (points[-1, ::-1], uv[-1, ::-1], (0, 0, 1), (1, 0, 0, 1), (0, -.04)),
        (points[::-1, 0], uv[::-1, 0], (-1, 0, 0), (0, -1, 0, 1), (.04, 0)),
    ):
        count = len(edge)
        lower = edge.copy()
        lower[:, 1] = 0
        attributes['POSITION'].extend((edge, lower))
        attributes['TEXCOORD_0'].extend((edge_uv, edge_uv + inset))
        attributes['NORMAL'].append(np.tile(normal, (2 * count, 1)))
        attributes['TANGENT'].append(np.tile(direction, (2 * count, 1)))
        a = np.arange(offset, offset + count - 1)
        indices.append(np.stack((a, a + 1, a + count, a + 1, a + count + 1, a + count), axis=-1).ravel())
        offset += 2 * count
    corners = ([0, 0, -1, -1], [0, -1, 0, -1])
    bottom = points[corners].copy()
    bottom[:, 1] = 0
    attributes['POSITION'].append(bottom)
    attributes['TEXCOORD_0'].append(uv[corners])
    attributes['NORMAL'].append(np.tile((0, -1, 0), (4, 1)))
    attributes['TANGENT'].append(np.tile((1, 0, 0, 1), (4, 1)))
    indices.append(np.array([0, 1, 2, 1, 3, 2]) + offset)
    return {key: np.concatenate(parts).astype('<f4') for key, parts in attributes.items()}, np.concatenate(indices).astype('<u2')


def glb(name, arrays, indices, images, roughness_factor):
    data = bytearray()
    views, accessors = [], []

    def view(payload, target=None):
        data.extend(bytes(-len(data) % 4))
        desc = dict(buffer=0, byteOffset=len(data), byteLength=len(payload))
        if target is not None:
            desc['target'] = target
        views.append(desc)
        data.extend(payload)
        return len(views) - 1

    attribs = {}
    for name_key, rows in arrays.items():
        accessor = dict(bufferView=view(rows.tobytes(), 34962), componentType=5126,
                        count=len(rows), type=f'VEC{rows.shape[-1]}')
        if name_key == 'POSITION':
            accessor.update(min=rows.min(axis=0).tolist(), max=rows.max(axis=0).tolist())
        attribs[name_key] = len(accessors)
        accessors.append(accessor)
    index_accessor = len(accessors)
    accessors.append(dict(bufferView=view(indices.tobytes(), 34963), componentType=5123,
                          count=len(indices), type='SCALAR'))
    embedded = [dict(bufferView=view(payload), mimeType=mime) for payload, mime in images]
    pbr = dict(baseColorTexture=dict(index=0), metallicRoughnessTexture=dict(index=2),
               metallicFactor=0, roughnessFactor=roughness_factor)
    material = dict(name=name, pbrMetallicRoughness=pbr, normalTexture=dict(index=1),
                    occlusionTexture=dict(index=2))
    doc = dict(asset=dict(version='2.0', generator='Nemisis terrain HD cook'), scene=0,
               scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0)],
               meshes=[dict(name=name, primitives=[dict(attributes=attribs, indices=index_accessor, material=0)])],
               materials=[material], samplers=[dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497)],
               images=embedded, textures=[dict(source=i, sampler=0) for i in range(len(embedded))],
               buffers=[dict(byteLength=len(data))], bufferViews=views, accessors=accessors)
    header = json.dumps(doc, separators=(',', ':')).encode()
    header += b' ' * (-len(header) % 4)
    data.extend(bytes(-len(data) % 4))
    return (struct.pack('<III', 0x46546C67, 2, 28 + len(header) + len(data))
            + struct.pack('<II', len(header), 0x4E4F534A) + header
            + struct.pack('<II', len(data), 0x004E4942) + data)


def cook(item, output, cache, download):
    mesh_id = 'env_thd_' + item['slug']
    texture_id = 'tex_thd_' + item['slug'] + '_basecolor'
    mesh_path = KIT / (mesh_id + '.glb')
    texture_path = KIT / 'textures' / (texture_id + '.jpg')
    color, normal, orm, height = read_maps(item, cache, download)
    arrays, indices = geometry(item, height)
    roughness_factor = item.get('roughness_factor', 1)
    payload = glb(mesh_id, arrays, indices, (color, normal, orm), roughness_factor)
    if len(payload) >= LIMIT:
        raise ValueError(f'{mesh_id}: exceeds individual runtime file budget')
    (output / mesh_path).write_bytes(payload)
    (output / texture_path).write_bytes(color[0])
    width, depth = item['dimensions_m']
    dims = [width, TOP_M, depth]
    write_json((output / mesh_path).with_suffix('.metadata.json'), dict(
        id=mesh_id, source=SOURCE, export=mesh_path.as_posix(), category='environment',
        scale_meters=True, runtime_up_axis='Y', gameplay_forward_axis='+Z',
        sockets=[], collision='visual_only', lods=[], license='CC0-1.0', origin='base_center',
        dimensions_m=dims, target_dimensions_m=dims, external_assets=[item['page']],
        surface_pixels=item['pixels'], triangles=len(indices) // 3, relief_m=item['relief_m'],
        sha256=digest(payload), basecolor_sha256=digest(color[0])))
    tags = ['environment', 'terrain_hd', item['provider'].lower(), *item['tags']]
    records = [
        dict(id=mesh_id, kind='mesh', source=SOURCE, cooked=mesh_path.as_posix(),
             streamable=True, priority=44, estimated_bytes=len(payload), tags=tags + ['tile', 'pbr']),
        dict(id=texture_id, kind='texture', source=SOURCE, cooked=texture_path.as_posix(),
             estimated_bytes=len(color[0]), tags=tags + ['surface', 'basecolor']),
    ]
    print(f"{mesh_id}: {dims} m, {len(indices) // 3} triangles, {len(payload):,} GLB bytes", flush=True)
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT / 'build/terrain-hd-cache')
    parser.add_argument('--download', action='store_true')
    parser.add_argument('--output-root', type=Path, default=ROOT)
    parser.add_argument('--records', type=Path)
    args = parser.parse_args()
    sources = json.loads(Path(__file__).with_name('sources.json').read_text(encoding='utf-8'))
    (args.output_root / KIT / 'textures').mkdir(parents=True, exist_ok=True)
    records = []
    for item in sources['sources']:
        records.extend(cook(item, args.output_root, args.cache, args.download))
    if args.records:
        write_json(args.records, records)


if __name__ == '__main__':
    main()
