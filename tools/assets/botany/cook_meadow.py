"""Build periodic 1 m grass mats with scanned blade materials and geometric folds."""
import argparse
import json
from math import cos, sin, tau
from pathlib import Path

import cv2
import numpy as np

from cook import alpha_pixels, pinned_files, write_glb


# Paths in the 1K photograph atlas. Each one follows a single upright blade.
BLADE_STRIPS = [
    [(778,208),(778,302),(777,398),(767,553)],
    [(802,207),(803,307),(800,423),(807,574)],
    [(827,218),(828,325),(830,440),(830,572)],
    [(850,223),(858,305),(857,422),(857,584)],
    [(870,238),(873,332),(875,446),(878,595)],
    [(894,220),(909,325),(920,433),(927,565)],
    [(743,248),(750,318),(749,442),(748,561)],
    [(661,349),(669,386),(678,425),(679,472)],
]
LEVELS = [
    ('',       0, (0.0, .24, .52, .78), 16000),
    ('_mid',   1, (0.0, .40, .72),      5200),
    ('_far',   2, (0.0, .57),           2000),
]


def encoded_jpeg(image):
    result, raw = cv2.imencode('.jpg', image, [cv2.IMWRITE_JPEG_QUALITY, 96,
                                             cv2.IMWRITE_JPEG_SAMPLING_FACTOR, cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
    if not result:
        raise ValueError('Texture encoding failed')
    return raw.tobytes()


def meadow_base_color(swatch, height, atlas_index):
    # Grade in linear RGB. Keep the scan's small-scale variation, lift the
    # dark green undergrowth and reserve warmer hues for the dry blade strips.
    bgr = swatch.astype(np.float32) / 255.0
    linear = np.where(bgr <= .04045, bgr / 12.92, ((bgr + .055) / 1.055) ** 2.4)
    green = np.array([.92, 1.33, .95])
    warm = np.array([.95, 1.17, 1.03])
    gain = green if atlas_index < 6 else warm
    lift = np.array([.014, .069, .019]) if atlas_index < 6 else np.array([.014, .051, .027])
    emergence = (.86 + .21 * np.power(height, .72))[:, None, None]
    graded = np.clip((linear * gain + lift) * emergence, 0, 1)
    srgb = np.where(graded <= .0031308, 12.92 * graded, 1.055 * graded ** (1 / 2.4) - .055)
    return np.rint(srgb * 255).astype('u1')


def blade_atlas(assets):
    images = [cv2.imdecode(np.frombuffer(assets[f'grass_medium_01_{name}_1k.jpg'],dtype='u1'),cv2.IMREAD_COLOR)
              for name in ('diff','nor_gl','arm')]
    alpha = alpha_pixels(assets['grass_medium_01_alpha_1k.png'])
    output = [np.zeros((512,512,3),dtype='u1') for _ in images]
    anchors = np.linspace(0, 1, 4)
    t = np.clip((np.arange(256)-12)/(255-24),0,1)
    across = np.clip((np.arange(128)-12)/(127-24),0,1)
    fit = []
    for i, guide in enumerate(BLADE_STRIPS):
        x,y = np.array(guide).T
        y = np.interp(t,anchors,y)
        center = np.interp(t,anchors,x)
        sample_x, sample_y = [], []
        valid_rows = 0
        for row_x, row_y in zip(center,y):
            yy = int(round(row_y))
            candidates = np.arange(int(row_x)-8,int(row_x)+9)
            coverage = alpha[yy,candidates]
            foreground = candidates[coverage >= .6]
            if len(foreground):
                near = foreground[np.argmin(abs(foreground-row_x))]
                section = list(foreground)
                idx = section.index(near)
                low, high = idx,idx
                while low and section[low-1] == section[low]-1:
                    low -= 1
                while high+1 < len(section) and section[high+1] == section[high]+1:
                    high += 1
                left, right = section[low],section[high]
                valid_rows += 1
            else:
                left = right = candidates[int(coverage.argmax())]
            sample_x.append(left+across*(right-left))
            sample_y.append(np.repeat(yy,128))
        xmap, ymap = np.asarray(sample_x,dtype='f4'), np.asarray(sample_y,dtype='f4')
        fit.append(round(valid_rows/256,4))
        valid = np.array([i for i in range(len(xmap)) if alpha[int(ymap[i,0]),int(xmap[i,64])] >= .5])
        if len(valid) < 120:
            raise ValueError(f'Blade guide misses original scan: {i} ({len(valid)} rows)')
        nearest = np.argmin(abs(np.arange(len(xmap))[:,None] - valid[None,:]),axis=1)
        xmap,ymap = xmap[valid[nearest]],ymap[valid[nearest]]
        x0,y0 = (i%4)*128,(i//4)*256
        for channel,(src,dst) in enumerate(zip(images,output)):
            swatch = cv2.remap(src,xmap,ymap,cv2.INTER_LINEAR)
            if channel == 0:
                swatch = meadow_base_color(swatch, t, i)
            if channel == 2:
                swatch[:,:,0] = 0  # blue is metallic in OpenCV's BGR layout
                # The source contains occluded leaf surfaces. Preserve that
                # detail while reducing the double-darkening inside dense tufts.
                swatch[:,:,2] = np.rint(255 - .66 * (255 - swatch[:,:,2])).astype('u1')
            dst[y0:y0+256,x0:x0+128] = swatch
    result = {f'blade_{name}.jpg':encoded_jpeg(atlas) for name,atlas in zip(('diff','normal','orm'),output)}
    return result, fit


def distribution(seed):
    rng = np.random.default_rng(seed)
    plots = []
    for z in range(12):
        for x in range(12):
            center = (np.array((x,z)) + rng.uniform(.14,.86,2)) / 12
            x_wave,z_wave = np.sin(tau*(center + [.17,.37]))
            local_density = int(round(7.5+1.65*x_wave*z_wave+rng.uniform(-1.35,1.35)))
            for i in range(local_density):
                azimuth = rng.uniform(0,tau)
                side = np.array([cos(azimuth),sin(azimuth)])
                radius = rng.uniform(.006,.039)
                base = ((center + side*radius) % 1) - .5
                height = np.clip(rng.lognormal(np.log(.102),.36),.039,.201)
                broad = rng.random() < .28
                width = rng.uniform(.010,.020) if broad else rng.uniform(.0045,.013)
                lean = rng.uniform(.44,1.16)*height if broad else rng.uniform(.24,.90)*height
                sway = rng.uniform(-.26,.26)*height
                droop = rng.uniform(.13,.33) if broad else rng.uniform(.02,.23)
                atlas = int(rng.choice(8,p=[.15,.10,.16,.12,.17,.13,.11,.06]))
                plots.append((i,base,side,height,width,lean,sway,droop,atlas))
    return plots


def blade(root, lean_direction, h, width, lean, sway, droop, atlas, rows):
    axis_x,axis_z = lean_direction
    side = np.array((-axis_z,0,axis_x))
    forward = np.array((axis_x,0,axis_z))
    origin = np.array([root[0],0,root[1]])
    tangent = np.array([0,1,0])
    vertices, uv = [], []
    u0,v0 = (atlas%4)*128,(atlas//4)*256
    def center_at(t):
        tip_bend = max(0.0, (t - .50) / .50)
        return origin + forward * (lean * t**1.70) + side * (sway * t*t) + tangent * (h * (t - droop * tip_bend**2))

    for t in rows:
        half = width * .5 * (.66 + .47 * sin(np.pi * t) - .54 * t*t)
        mid = center_at(t)
        cross_axis = side + forward * (.55 * sway / h * t)
        vertices.extend((mid-cross_axis*half,mid+forward*half*.31,mid+cross_axis*half))
        uv.extend(((u0+13,v0+12+t*231),(u0+63.5,v0+12+t*231),(u0+114,v0+12+t*231)))
    tip = len(vertices)
    vertices.append(center_at(1.0))
    uv.append((u0+63.5,v0+243))
    faces = []
    for idx in range(len(rows)-1):
        start = idx*3
        for cross in (0,1):
            left = start+cross
            faces.extend(((left,left+1,left+3),(left+1,left+4,left+3)))
    faces.extend(((tip-3,tip-2,tip),(tip-2,tip-1,tip)))
    vertices, faces = np.array(vertices),np.array(faces)
    a,b,c = np.swapaxes(vertices[faces],0,1)
    face_normals = np.cross(b-a,c-a)
    normals = np.zeros_like(vertices)
    for j in range(3):
        np.add.at(normals,faces[:,j],face_normals)
    normals /= np.linalg.norm(normals,axis=1)[:,None]
    # A thin leaf receives light from both sides. Lean the shading normals
    # upward where the leaf is exposed, retaining the two faces of its fold.
    blend = np.repeat(.34 + .14 * np.asarray(rows), 3)
    blend = np.append(blend, .48)
    normals *= (1.0 - blend[:,None])
    normals[:,1] += blend
    normals /= np.linalg.norm(normals,axis=1)[:,None]
    return np.column_stack((vertices,normals,np.asarray(uv)/512)),faces


def generate(plots, level, rows):
    parts, faces, roots, widths, heights = [], [], [], [], []
    offset = 0
    for rank,root,side,height,width,lean,sway,droop,atlas in plots:
        rank_limit = (99,3,2)[level]
        if rank >= rank_limit:
            continue
        vertices, triangles = blade(root,side,height,width,lean,sway,droop,atlas,rows)
        if np.any(~np.isfinite(vertices)):
            raise ValueError('Invalid generated blade')
        parts.append(vertices)
        faces.append(triangles+offset)
        roots.append(root)
        widths.append(width)
        heights.append(vertices[:,1].max())
        offset += len(vertices)
    return np.concatenate(parts),np.concatenate(faces),np.array(roots),widths,heights


def export_mats(root, source, textures, fit):
    names = list(textures)
    doc = {'materials':[{'name':'Meadow blades','doubleSided':True,'normalTexture':{'index':1,'scale':.48},
                         'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicRoughnessTexture':{'index':2},'metallicFactor':0}}],
           'textures':[{'source':i} for i in range(3)],'images':[{'uri':name} for name in names]}
    seed = 12132026
    plots = distribution(seed)
    albedo = cv2.imdecode(np.frombuffer(textures['blade_diff.jpg'], dtype='u1'), cv2.IMREAD_COLOR)[:,:,::-1]
    albedo_percentiles = np.rint(np.percentile(albedo.reshape(-1,3), (10,50,90), axis=0)).astype(int).tolist()
    results = []
    for suffix, lod, rows, limit in LEVELS:
        id = f'env_botany_meadow_mat_1m{suffix}'
        vertices, indices, roots, widths, heights = generate(plots,lod,rows)
        if len(indices) > limit:
            raise ValueError(f'Triangle budget exceeded: {id} {len(indices)}; max {limit}')
        low, high = vertices[:,:3].min(axis=0),vertices[:,:3].max(axis=0)
        grid = np.histogramdd(roots,bins=(5,5),range=((-0.5,0.5),(-0.5,0.5)))[0]
        if not grid.min() or not np.all(abs(roots) < .5):
            raise ValueError(f'Non-periodic blade root distribution: {id}')
        output = Path(f'assets/generated/botany/{id}.glb')
        sha, size = write_glb(root/output,doc,[(vertices,indices)],[0],textures,{},.5,np.zeros(3))
        report = {'id':id,'category':'environment','source':source['page'],'export':output.as_posix(),
                  'generated_by':'tools/assets/botany/cook_meadow.py','scale_meters':True,'runtime_up_axis':'Y',
                  'gameplay_forward_axis':'+Z','origin':'center of 1 m placement cell at blade roots',
                  'dimensions_m':[round(float(value),5) for value in high-low], 'placement_spacing_m':[1,1],
                  'collision':'visual_only','sockets':[],'lods':[],'authors':source['authors'],
                  'license':source['license'],'license_url':source['license_url'],'external_assets':[source['page']],
                  'seed':seed,'blades_per_square_meter':len(roots),'near_triangles':len(indices),'sha256':sha,'bytes':size,
                  'blade_height_m':[round(float(value),4) for value in (min(heights),max(heights))],
                  'nominal_blade_width_m_p10_p50_p90':np.round(np.percentile(widths,(10,50,90)),4).tolist(),
                  'world_normal_y_p10_p50_p90':np.round(np.percentile(vertices[:,4],(10,50,90)),4).tolist(),
                  'albedo_srgb_rgb_p10_p50_p90':albedo_percentiles,
                  'material_count':1,'texture_size':[512,512],'textures_shared_between_density_levels':True,
                  'rgba8_full_mip_upper_mib':4.0,'scan_guide_coverage':fit,
                  'roots_per_20cm_cell_min_max':[int(grid.min()),int(grid.max())],
                  'seam':'Space cell centers in X/Z by 1 m. Curved blades overhang and meet neighboring roots. Placement has no floor mesh.'}
        (root/output.with_suffix('.metadata.json')).write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
        print(id,len(roots),'blades',len(indices),'triangles',flush=True)
        results.append(report)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    parser.add_argument('--report',required=True,type=Path)
    parser.add_argument('--download',action='store_true')
    args = parser.parse_args()
    source = json.loads(Path(__file__).with_name('meadow-source.json').read_text(encoding='utf-8'))
    textures,fit = blade_atlas(pinned_files(source,args.source_root,args.download))
    results = export_mats(args.output_root,source,textures,fit)
    args.report.write_text(json.dumps({'assets':results},indent=2)+'\n',encoding='utf-8',newline='\n')


if __name__ == '__main__':
    main()
