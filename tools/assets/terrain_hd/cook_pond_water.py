"""Bake the standalone 4 m pond material study without any external source data."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image

from cook import digest, glb, normalized, png, write_json


ROOT = Path(__file__).resolve().parents[3]
SOURCE = 'tools/assets/terrain_hd/cook_pond_water.py'
MESH_ID = 'env_thd_pond_water'
ASSET = Path('assets/generated/terrain_hd') / f'{MESH_ID}.glb'
WIDTH_M = 4.0
GRID = 32
BODY_WAVES = ((1, 2, .006, .3), (2, -1, .0035, 1.8), (-1, 3, .0025, -.5))
RIPPLES = ((8, 3, .0021, .9), (15, -7, .0013, 2.1), (12, 16, .0009, -1.8),
           (23, 3, .0005, .2), (31, -9, .00033, 2.8), (24, 21, .00022, -1.2))


def wave_field(u, v, components):
    height, slope_x, slope_z = (np.zeros_like(u) for _ in range(3))
    for cycles_x, cycles_z, amplitude_m, phase_offset in components:
        phase = np.pi * 2 * (cycles_x * u + cycles_z * v) + phase_offset
        slope = (np.pi * 2 / WIDTH_M) * amplitude_m * np.cos(phase)
        height += amplitude_m * np.sin(phase)
        slope_x += cycles_x * slope
        slope_z += cycles_z * slope
    return height, slope_x, slope_z


def pond_mesh():
    coords = np.arange(GRID) / GRID
    u_period, v_period = np.meshgrid(coords, coords)
    periodic = wave_field(u_period, v_period, BODY_WAVES)
    height, slope_x, slope_z = [np.pad(data, [(0, 1), (0, 1)], mode='wrap') for data in periodic]
    u, v = np.meshgrid(np.linspace(0, 1, GRID + 1), np.linspace(0, 1, GRID + 1))
    positions = np.stack(((u - 0.5) * WIDTH_M, height, (v - 0.5) * WIDTH_M), axis=-1)
    normals = normalized(np.stack((-slope_x, np.ones_like(u), -slope_z), axis=-1))
    tangent_xyz = normalized(np.stack((np.ones_like(u), slope_x, np.zeros_like(u)), axis=-1))
    tangents = np.concatenate((tangent_xyz, -np.ones_like(u)[..., None]), axis=-1)
    uv = np.stack((u, v), axis=-1)
    base = np.arange((GRID + 1)**2).reshape(GRID + 1, GRID + 1)[:-1, :-1]
    stride = GRID + 1
    indices = np.stack((base, base + stride, base + 1,
                        base + 1, base + stride, base + stride + 1), axis=-1).astype('<u2').ravel()
    return {key: array.reshape(-1, array.shape[-1]).astype('<f4') for key, array in
            [('POSITION', positions), ('NORMAL', normals), ('TANGENT', tangents), ('TEXCOORD_0', uv)]}, indices


def uv_grid(resolution):
    pixel_centres = (np.arange(resolution, dtype=np.float32) + .5) / resolution
    return np.meshgrid(pixel_centres, pixel_centres)


def rgb_png(values):
    return png(Image.fromarray(np.rint(values).astype('uint8'))), 'image/png'


def pond_images():
    u, v = uv_grid(2048)
    _, slope_x, slope_z = wave_field(u, v, RIPPLES)
    tangent_normal = normalized(np.stack((-slope_x, -slope_z, np.ones_like(u)), axis=-1))
    normal = rgb_png(127.5 * (tangent_normal + 1))
    u, v = uv_grid(1024)
    # Broad depth variation and angled wind bands stay periodic in both U and V.
    broad = np.sin(np.pi * 2 * (u + v) + 1.2) * np.cos(np.pi * 2 * (u - v) - .8)
    secondary = np.cos(np.pi * 2 * (2 * u - 3 * v) - .6)
    shallows = .52 + .26 * broad + .08 * secondary
    deep = np.array([14, 33, 38])
    shallow = np.array([45, 80, 68])
    basecolor = rgb_png(deep + shallows[..., None] * (shallow - deep))
    wind_bands = np.sin(np.pi * 2 * (6 * u - 2 * v) + 1.1 + .6 * broad)
    roughness = .18 + .035 * wind_bands + .045 * (shallows - .5)
    orm = rgb_png(np.stack((np.full_like(u, 255), 255 * roughness, np.zeros_like(u)), axis=-1))
    return basecolor, normal, orm


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-root', type=Path, default=ROOT)
    parser.add_argument('--records', type=Path)
    args = parser.parse_args()
    path = args.output_root / ASSET
    path.parent.mkdir(parents=True, exist_ok=True)
    arrays, indices = pond_mesh()
    images = pond_images()
    payload = glb(MESH_ID, arrays, indices, images, roughness_factor=1)
    path.write_bytes(payload)
    wave_range = arrays['POSITION'][:, 1]
    dims = [WIDTH_M, round(float(np.ptp(wave_range)), 6), WIDTH_M]
    write_json(path.with_suffix('.metadata.json'), dict(
        id=MESH_ID, source=SOURCE, export=ASSET.as_posix(), category='environment',
        scale_meters=True, runtime_up_axis='Y', gameplay_forward_axis='+Z', sockets=[],
        collision='visual_only', lods=[], origin='water_surface_center', dimensions_m=dims,
        target_dimensions_m=dims, provenance='original procedural material and mesh', external_assets=[],
        wave_height_range_m=[round(float(wave_range.min()), 6), round(float(wave_range.max()), 6)],
        surface_pixels=dict(basecolor=1024, normal=2048, orm=1024), triangles=len(indices) // 3,
        source_sha256=digest(Path(__file__).read_bytes().replace(b"\r\n", b"\n")), sha256=digest(payload)))
    if args.records:
        write_json(args.records, [dict(id=MESH_ID, kind='mesh', source=SOURCE, cooked=ASSET.as_posix(),
                                      streamable=True, priority=44, estimated_bytes=len(payload),
                                      tags=['environment', 'terrain_hd', 'water', 'pond', 'tile', 'pbr'])])
    print(f'{MESH_ID}: {dims} m, {len(indices) // 3} triangles, {len(payload):,} GLB bytes')


if __name__ == '__main__':
    main()
