"""Reapply reviewed index-only LOD recipes during Aurelia's offline cook."""

import hashlib
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import static_multi_prop_lods as lod


def bake(near, recipe, output_root):
    with TemporaryDirectory(dir=output_root) as tmp:
        work = Path(tmp)
        source = work / "near.glb"
        source.write_bytes(near)
        result = work / "lod.glb"
        packed_recipe = lod.attach(source, result, recipe)
        near_doc, near_bin = lod.open_glb(source)
        doc, binary = lod.open_glb(result)
        (streams,) = lod.compare_streams(near_doc, near_bin, doc, binary)
        triangles = [len(indices) // 3 for indices in streams]
        if not triangles[0] > triangles[1] > triangles[2] > 0:
            raise ValueError(f"{recipe.name}: expected two smaller index levels")
        payload = result.read_bytes()
    name = recipe.name.removesuffix(".indices.zlib")
    return payload, {
        "bytes": len(payload),
        "sha256": hashlib.sha256(payload).hexdigest(),
        "near_sha256": hashlib.sha256(near).hexdigest(),
        "lods": [f"{name}_lod{level}" for level in range(3)],
        "index_lod_triangles": triangles,
        "index_lod_recipe": f"tools/assets/aurelia/parco_recipes/{recipe.name}",
        "index_lod_recipe_sha256": hashlib.sha256(packed_recipe).hexdigest(),
    }
