"""Cook bounded CC0 undergrowth sources into opaque, metric GLBs."""
import argparse
import json
from pathlib import Path
import struct
import sys

import cv2
import numpy as np


def ids_by_component(positions, triangles):
    # Weld only in the analysis mesh so UV splits do not fragment the report.
    _, weld = np.unique(np.round(positions,5),return_inverse=True,axis=0)
    weld = weld.reshape(-1)
    roots = np.arange(weld.max()+1)
    def leader(i):
        while roots[i] != i:
            roots[i] = roots[roots[i]]
            i = roots[i]
        return i
    for a,b,c in weld[triangles]:
        ar,br,cr = leader(a),leader(b),leader(c)
        roots[br] = ar
        roots[cr] = ar
    groups = np.array([leader(i) for i in weld])
    return groups


def encode_rgb(image):
    ok, output = cv2.imencode('.jpg',image,[cv2.IMWRITE_JPEG_QUALITY,96,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
    if not ok:
        raise ValueError('JPEG encoding failed')
    return output.tobytes()


def mint_geometry(source, contents, common):
    raw = contents[source['geometry']]
    json_size = struct.unpack_from('<I',raw,12)[0]
    doc = json.loads(raw[20:20+json_size]); binary = raw[28+json_size:]
    if doc['nodes'] != [{'mesh':0,'name':'Mesh'}] or len(doc['meshes'][0]['primitives']) != 1:
        raise ValueError(f'Unexpected source transforms: {source["source_key"]}')
    primitive = doc['meshes'][0]['primitives'][0]
    material = doc['materials'][primitive['material']]
    if material['alphaMode'] != 'OPAQUE':
        raise ValueError(f'Mint source is not opaque: {source["source_key"]}')
    material['pbrMetallicRoughness']['metallicFactor'] = 0
    positions,normals,uv = [common.accessor(doc,[binary],primitive['attributes'][key]).copy()
                            for key in ('POSITION','NORMAL','TEXCOORD_0')]
    triangles = common.accessor(doc,[binary],primitive['indices']).reshape(-1,3)
    if len(triangles)!=source['source_triangles'] or triangles.max()>=len(positions):
        raise ValueError(f'Unexpected source topology: {source["source_key"]}')
    spans = positions.max(axis=0)-positions.min(axis=0)
    axis = source.get('scale_axis', -1)
    scale = source['span_m']/(spans[axis] if axis>=0 else max(spans))
    positions *= scale
    a,b,c = np.swapaxes(positions[triangles],0,1)
    keep = np.linalg.norm(np.cross(b-a,c-a),axis=1) > 1e-10
    used, remapped = np.unique(triangles[keep],return_inverse=True)
    vertices = np.column_stack((positions[used],normals[used],uv[used]))
    triangles = remapped.reshape(-1,3)
    groups = ids_by_component(vertices[:,:3],triangles)
    removed_triangles = 0
    for fragment in source.get('isolated_ornament_fragments', []):
        target = groups[fragment['first_vertex']]
        keep = groups[triangles[:,0]] != target
        removed = int(np.count_nonzero(~keep))
        if removed != fragment['triangle_count']:
            raise ValueError(f'Unrecognized isolated component: {source["source_key"]}')
        removed_triangles += removed
        triangles = triangles[keep]
    if removed_triangles:
        used, remapped = np.unique(triangles,return_inverse=True)
        vertices = vertices[used]
        groups = groups[used]
        triangles = remapped.reshape(-1,3)
        spans = np.ptp(vertices[:,:3],axis=0)
        vertices[:,:3] *= source['span_m']/(spans[axis] if axis>=0 else max(spans))
    _, count = np.unique(groups[triangles[:,0]],return_counts=True)
    topology = {'components_after_coordinate_weld':len(count),
                'largest_component_fraction':round(float(count.max()/len(triangles)),5),
                'components_with_at_least_30_triangles':int((count>=30).sum()),
                'removed_isolated_triangles':removed_triangles}
    image_contents = {}
    side = source['texture_side']
    for i,img in enumerate(doc['images']):
        v = doc['bufferViews'][img['bufferView']]
        start = v.get('byteOffset',0)
        image = binary[start:start+v['byteLength']]
        if side < 2048:
            decoded = cv2.imdecode(np.frombuffer(image,dtype='u1'),cv2.IMREAD_COLOR)
            if decoded.shape[:2] != (2048,2048):
                raise ValueError(f'Unexpected source image size: {source["source_key"]}')
            decoded = cv2.resize(decoded,(side,side),interpolation=cv2.INTER_AREA)
            if img['name']=='normal':
                unit = decoded.astype('f4')/127.5-1
                unit /= np.maximum(1e-6,np.linalg.norm(unit,axis=2,keepdims=True))
                decoded = np.rint((unit+1)*127.5).clip(0,255).astype('u1')
            image = encode_rgb(decoded)
        uri = f"{img['name']}.jpg"
        doc['images'][i] = {'uri':uri}
        image_contents[uri] = image
    return doc,vertices,triangles,primitive['material'],image_contents,topology


def write_mint(source, contents, root, common):
    doc,vertices,indices,material,images,topology = mint_geometry(source,contents,common)
    low,high = vertices[:,:3].min(axis=0),vertices[:,:3].max(axis=0)
    origin = np.array([(low[0]+high[0])*.5,low[1],(low[2]+high[2])*.5])
    id = source['id']
    output = Path(f'assets/generated/undergrowth/{id}.glb')
    sha,size = common.write_glb(root/output,doc,[(vertices,indices)],[material],images,{},.5,origin)
    report = {'id':id,'category':'environment','source':source['page'],'export':output.as_posix(),
              'generated_by':'tools/assets/undergrowth/cook.py','scale_meters':True,'runtime_up_axis':'Y',
              'gameplay_forward_axis':'+Z','origin':'bottom center','dimensions_m':[round(float(v),5) for v in high-low],
              'collision':'visual_only','sockets':[],'lods':[],'authors':source['authors'],
              'license':source['license'],'license_url':source['license_url'],'external_assets':[source['page']],
              'source_class':'AI-generated Mint original','material_count':1,'sha256':sha,'bytes':size,
              'near_triangles':len(indices),'texture_dimensions':{name:[source['texture_side']]*2 for name in images},
              'rgba8_full_mip_upper_mib':round(3*source['texture_side']**2*16/3/2**20,3),
              'source_island_analysis':topology,'tags':source['tags']}
    return report


def write_polyhaven(source, contents, args, common):
    # Reuse the opaque UV cutout cook, with a staged scratch root for its layout.
    scratch = args.scratch
    for recipe in source['recipes']:
        report = common.cook(source,recipe,contents,args.source_root,scratch)
        old = scratch/report['export']
        output = Path(f"assets/generated/undergrowth/{recipe['id']}.glb")
        final = args.output_root/output
        final.parent.mkdir(parents=True,exist_ok=True)
        old.replace(final)
        report.update(export=output.as_posix(),generated_by='tools/assets/undergrowth/cook.py',
                      source_class=source['source_class'],tags=source['tags'])
        yield report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',required=True,type=Path)
    parser.add_argument('--output-root',required=True,type=Path)
    parser.add_argument('--scratch',required=True,type=Path)
    parser.add_argument('--botany-tools',type=Path,default=Path(__file__).resolve().parents[1]/'botany')
    parser.add_argument('--report',required=True,type=Path)
    parser.add_argument('--catalog',required=True,type=Path)
    parser.add_argument('--download',action='store_true')
    args = parser.parse_args()
    sys.path.insert(0,str(args.botany_tools))
    import cook as common
    from validate import check_asset
    cv2.setNumThreads(1)
    manifest = json.loads(Path(__file__).with_name('sources.json').read_bytes())
    records, checks, catalog = [], [], []
    for source in manifest['sources']:
        contents = common.pinned_files(source,args.source_root,args.download)
        if source['provider']=='Mint':
            reports = [write_mint(source,contents,args.output_root,common)]
        else:
            reports = write_polyhaven(source,contents,args,common)
        for report in reports:
            output = (args.output_root/report['export']).with_suffix('.metadata.json')
            output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
            records.append(report)
            info,hashes,sizes = check_asset(args.output_root,output)
            checks.append({'id':report['id'],'texture_hashes':hashes,'texture_sizes':sizes})
            catalog.append({'id':report['id'],'kind':'mesh','source':report['generated_by'],'cooked':report['export'],
                            'streamable':True,'priority':42,'estimated_bytes':report['bytes'],
                            'tags':['environment','undergrowth','cc0',source['provider'].lower(),*report['tags']]})
            print(report['id'],report['near_triangles'],report['dimensions_m'],flush=True)
    args.report.write_text(json.dumps({'assets':records,'structural_checks':checks},indent=2)+'\n',encoding='utf-8',newline='\n')
    args.catalog.write_text(json.dumps(catalog,indent=2)+'\n',encoding='utf-8',newline='\n')


if __name__ == '__main__':
    main()
