"""Read a named source LOD from an official Blender file without rendering."""
import json
from pathlib import Path

import bpy
import numpy as np


def geometry(source_file, recipe, material_reference):
    if bpy.app.version != (5, 1, 2):
        raise ValueError(f'Blender 5.1.2 is required, found {bpy.app.version_string}')
    if Path(bpy.data.filepath) != source_file:
        bpy.ops.wm.open_mainfile(filepath=str(source_file), load_ui=False, use_scripts=False)
    obj = bpy.data.objects[recipe['node']]
    if obj.type != 'MESH' or obj.modifiers:
        raise ValueError(f'Select a baked mesh LOD: {obj.name}')
    working = None
    if 'decimate_ratio' in recipe:
        working = bpy.data.objects.new('Nemisis cook temporary',obj.data)
        bpy.context.scene.collection.objects.link(working)
        modifier = working.modifiers.new('Offline topology reduction','DECIMATE')
        modifier.ratio = recipe['decimate_ratio']
        modifier.use_collapse_triangulate = True
        evaluated = working.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = evaluated.to_mesh(preserve_all_data_layers=True,depsgraph=bpy.context.evaluated_depsgraph_get())
    else:
        mesh = obj.data
    mesh.calc_loop_triangles()
    transform = np.asarray(obj.matrix_world.to_3x3(), dtype=np.float32)
    if np.linalg.det(transform) <= 0:
        raise ValueError('Mirrored or degenerate Blender LOD transform')
    normals_transform = np.linalg.inv(transform)
    xyz = np.empty((len(mesh.vertices),3),dtype='f4')
    mesh.vertices.foreach_get('co', xyz.ravel())
    xyz = xyz @ transform.T
    loops = np.empty(len(mesh.loops),dtype='i4')
    mesh.loops.foreach_get('vertex_index',loops)
    norms = np.empty((len(loops),3),dtype='f4')
    mesh.corner_normals.foreach_get('vector',norms.ravel())
    norms = norms @ normals_transform
    norms /= np.maximum(np.linalg.norm(norms,axis=1,keepdims=True),1e-9)
    uv_layers = []
    for layer in mesh.uv_layers:
        uvs = np.empty((len(loops),2),dtype='f4')
        layer.uv.foreach_get('vector',uvs.ravel())
        uvs[:,1] = 1.0 - uvs[:,1]
        uv_layers.append(uvs)
    if not uv_layers:
        attribute = mesh.attributes.get('UVMap')
        if attribute is None or attribute.domain != 'CORNER' or attribute.data_type != 'FLOAT_VECTOR':
            raise ValueError(f'No supported UV map: {obj.name}')
        values = np.empty((len(loops),3),dtype='f4')
        attribute.data.foreach_get('vector',values.ravel())
        uvs = values[:,:2].copy()
        uvs[:,1] = 1.0 - uvs[:,1]
        uv_layers.append(uvs)
    xyz = xyz[loops][:,[0,2,1]] * [1,1,-1]
    norms = norms[:,[0,2,1]] * [1,1,-1]
    tris = np.empty((len(mesh.loop_triangles),3),dtype='i4')
    mat = np.empty(len(tris),dtype='i4')
    mesh.loop_triangles.foreach_get('loops',tris.ravel())
    mesh.loop_triangles.foreach_get('material_index',mat)
    ref = json.loads(material_reference)
    material_map = {m['name']:i for i,m in enumerate(ref['materials'])}
    primitives = []
    data = bytearray()
    ref['bufferViews'] = []
    ref['accessors'] = []
    def pack(array, dtype, type_name, component):
        array = np.asarray(array, dtype=dtype)
        raw = array.tobytes()
        index = len(ref['accessors'])
        ref['accessors'].append({'bufferView':index,'count':len(array),'type':type_name,'componentType':component})
        ref['bufferViews'].append({'buffer':0,'byteOffset':len(data),'byteLength':len(raw)})
        data.extend(raw)
        return index
    for slot in np.unique(mat):
        material = mesh.materials[slot]
        if material is None:
            raise ValueError(f'Missing source material on {obj.name}')
        canonical = recipe.get('material_map',{}).get(material.name,material.name)
        material_index = material_map[canonical]
        used, indices = np.unique(tris[mat==slot],return_inverse=True)
        attributes = {'POSITION':pack(xyz[used],'<f4','VEC3',5126),
                      'NORMAL':pack(norms[used],'<f4','VEC3',5126)}
        for i, uv in enumerate(uv_layers):
            attributes[f'TEXCOORD_{i}'] = pack(uv[used],'<f4','VEC2',5126)
        primitives.append({'attributes':attributes,'indices':pack(indices.reshape(-1),'<u4','SCALAR',5125),
                           'material':material_index})
    ref['meshes'] = [{'primitives':primitives}]
    ref['nodes'] = [{'name':obj.name,'mesh':0}]
    ref['buffers'] = [{'uri':'prepared.bin','byteLength':len(data)}]
    if working is not None:
        evaluated.to_mesh_clear()
        bpy.data.objects.remove(working,do_unlink=True)
    return ref, [data]
