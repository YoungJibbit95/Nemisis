"""Bake the official Fir Tree 01 branch silhouette into opaque geometry."""
import argparse
import json
from pathlib import Path
import sys

import cv2
import numpy as np
import shapely


def scaled_jpeg(raw, side):
    rgb = cv2.imdecode(np.frombuffer(raw, dtype='u1'), cv2.IMREAD_COLOR)
    rgb = cv2.resize(rgb, (side,side), interpolation=cv2.INTER_AREA)
    okay, jpg = cv2.imencode('.jpg',rgb,[cv2.IMWRITE_JPEG_QUALITY,96,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
    if not okay:
        raise ValueError('Wood map JPEG encoding failed')
    return jpg.tobytes()


def branch_outline(source_alpha, side, common):
    # Close subpixel needles into branchlet silhouettes, retaining the open
    # spaces between branchlets and the transparent exterior of every twig.
    reduced = cv2.resize(source_alpha,(side,side),interpolation=cv2.INTER_AREA)
    binary = (reduced >= .29).astype('u1')
    kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(3,3))
    closed = cv2.morphologyEx(binary,cv2.MORPH_CLOSE,kernel)
    outline,_ = common.mask_polygon(closed.astype('f4'),side,.5,.75)
    # Measure atlas overlap independently of the triangle clipping pass.
    x,y = np.meshgrid((np.arange(512)+.5)/512,(np.arange(512)+.5)/512)
    points = shapely.points(np.column_stack((x.ravel(),y.ravel())))
    shapely.prepare(outline)
    cooked = shapely.covers(outline,points).reshape(512,512)
    original = cv2.resize(source_alpha,(512,512),interpolation=cv2.INTER_AREA) >= .5
    overlap = float((cooked & original).sum() / (cooked | original).sum())
    preserve = float((cooked & original).sum() / original.sum())
    if preserve < .90 or overlap < .65:
        raise ValueError(f'Twig outline too far from the source: preserve={preserve:.4f} IoU={overlap:.4f}')
    return outline,overlap,preserve


def cook_fir(args, common, source, contents):
    from blender_geometry import geometry
    recipe = source['recipe']
    source_blend = (args.source_root/source['source_key']/recipe['blend']).resolve()
    doc,buffers=geometry(source_blend,recipe,contents[source['geometry']])
    mesh = doc['meshes'][0]
    all_geometry, materials, alpha_images, details = [],[],{},[]
    raw_alpha = common.alpha_pixels(contents[source['twig_alpha']]); outline,overlap,preserve=branch_outline(raw_alpha,recipe['mask_side'],common)
    assets = dict(contents)
    used_images = {}
    for primitive in mesh['primitives']:
        material_idx = primitive['material']
        material = doc['materials'][material_idx]
        attrs = primitive['attributes']
        slots = common.texture_slots(material)
        transforms = [t.get('extensions',{}).get('KHR_texture_transform',{}) for t in slots]
        if any(t != transforms[0] for t in transforms[1:]) or any(t.get('texCoord',0)!=0 for t in slots):
            raise ValueError(f'Unsupported UV transform: {material["name"]}')
        if transforms[0].get('rotation',0):
            raise ValueError('Rotating UV transforms require a matching normal tangent transform')
        data = [common.accessor(doc,buffers,attrs[name]) for name in ('POSITION','NORMAL','TEXCOORD_0')]
        data[2] = data[2] * transforms[0].get('scale',[1,1]) + transforms[0].get('offset',[0,0])
        vertices = np.column_stack(data)
        indices = common.accessor(doc,buffers,primitive['indices']).reshape(-1,3)
        stats = {'name':material['name'],'source_triangles':len(indices)}
        foliaged = material.get('alphaMode','OPAQUE') != 'OPAQUE'
        if foliaged:
            alpha_images[material_idx] = raw_alpha
            vertices,indices = common.cut_uv_triangles(vertices,indices,outline)
            material['normalTexture']['scale'] = .68
        for slot in slots:
            image = doc['images'][doc['textures'][slot['index']]['source']]['uri']
            if image not in used_images:
                used_images[image] = 2048 if foliaged else 1024
                if not foliaged:
                    assets[image] = scaled_jpeg(contents[image],1024)
        stats['triangles'] = len(indices)
        details.append(stats)
        all_geometry.append((vertices,indices))
        materials.append(material_idx)
    tris = sum(v['triangles'] for v in details)
    if tris > recipe['triangle_budget']:
        raise ValueError(f"Near mesh exceeds triangle budget {recipe['triangle_budget']}: {tris}")
    points = np.concatenate([vertices[:,:3] for vertices,_ in all_geometry])
    lo,hi = points.min(axis=0),points.max(axis=0)
    origin = np.array([(lo[0]+hi[0])*.5,lo[1],(lo[2]+hi[2])*.5])
    id=recipe['id']; output=Path(f'assets/generated/botany/{id}.glb')
    sha,nbytes=common.write_glb(args.output_root/output,doc,all_geometry,materials,assets,alpha_images,.48,origin)
    metadata={'id':id,'category':'environment','source':source['page'],'export':output.as_posix(),
              'generated_by':'tools/assets/botany_fir/cook_fir.py','scale_meters':True,'runtime_up_axis':'Y',
              'gameplay_forward_axis':'+Z','origin':'bottom center','dimensions_m':[round(float(v),5) for v in hi-lo],
              'collision':'visual_only','sockets':[],'lods':[],'license':source['license'],'license_url':source['license_url'],
              'authors':source['authors'],'external_assets':[source['page']], 'source_node':recipe['node'],
              'sha256':sha,'bytes':nbytes,'near_triangles':tris,'material_count':len(details),'primitives':details,
              'texture_dimensions':{name:[side,side] for name,side in used_images.items()},
              'rgba8_full_mip_upper_mib':round(sum(v*v for v in used_images.values())*16/3/2**20,3),
              'twig_mask_resolution':recipe['mask_side'],'twig_atlas_silhouette_iou':round(overlap,5),
              'original_mask_area_retained':round(preserve,5)}
    p=(args.output_root/output).with_suffix('.metadata.json')
    p.write_text(json.dumps(metadata,indent=2)+'\n',encoding='utf-8',newline='\n')
    from validate import check_asset
    _,hashes,sizes=check_asset(args.output_root,p)
    catalog=[{'id':id,'kind':'mesh','source':metadata['generated_by'],'cooked':output.as_posix(),'streamable':True,
              'priority':42,'estimated_bytes':nbytes,'tags':['environment','botany','polyhaven','foliage','cc0','tree','conifer','forest']}]
    args.catalog.write_text(json.dumps(catalog,indent=2)+'\n',encoding='utf-8',newline='\n')
    args.report.write_text(json.dumps({'asset':metadata,'texture_sizes':sizes,'texture_hashes':hashes},indent=2)+'\n',encoding='utf-8',newline='\n')
    print(id,metadata['dimensions_m'],tris,nbytes,round(overlap,5),round(preserve,5),flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    parser.add_argument('--botany-tools',type=Path,default=Path(__file__).resolve().parents[1]/'botany')
    parser.add_argument('--catalog',required=True,type=Path)
    parser.add_argument('--report',required=True,type=Path)
    parser.add_argument('--download',action='store_true')
    args=parser.parse_args()
    sys.path.insert(0,str(args.botany_tools))
    import cook as common
    source=json.loads(Path(__file__).with_name('sources.json').read_bytes())
    cv2.setNumThreads(1)
    cook_fir(args,common,source,common.pinned_files(source,args.source_root,args.download))


if __name__=='__main__':
    main()
