"""Cook three reusable individual-blade mats and a conservative Aurelia placement.

Inputs are the pinned Prato scan and the current world. Grid cells intersecting
paths, the pond or ground-level boxes are left empty. Output requires
visual acceptance and runtime cost measurement.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path

from verify_erba import WORLD, planting_masks, safe_cell, verify_placements

SCRIPT = "tools/assets/aurelia/erba.py"


def square_mesh(size, clumps):
    import numpy as np
    from prato_blades import geometry

    vertices, streams = geometry("raduno", clumps)
    # Keep blade shape and distribute tuft roots over a square, with a margin
    # for tips. Bounds are clamped to the patch so exclusions remain reliable.
    selected = list(range(0, len(vertices) // 7, 16 // (size * size)))
    out = []
    remap = {}
    for blade in selected:
        v = vertices[blade * 7 : blade * 7 + 7].copy()
        x, z = ((v[0, 0] + v[1, 0]) * 0.5 / 0.695, (v[0, 2] + v[1, 2]) * 0.5 / 0.61)
        radius = math.hypot(x, z)
        factor = radius / max(abs(x), abs(z), 1e-8)
        tx, tz = x * factor * (size * 0.5 - 0.19), z * factor * (size * 0.5 - 0.19)
        v[:, 0] += tx - (v[0, 0] + v[1, 0]) * 0.5
        v[:, 2] += tz - (v[0, 2] + v[1, 2]) * 0.5
        v[:, 0] = np.clip(v[:, 0], -size * 0.5 + 0.002, size * 0.5 - 0.002)
        v[:, 2] = np.clip(v[:, 2], -size * 0.5 + 0.002, size * 0.5 - 0.002)
        remap[blade] = len(out) // 7
        out.extend(v)
    levels = []
    for level, faces in enumerate(streams):
        keep = []
        for tri in faces:
            blade = int(tri[0]) // 7
            if blade in remap and remap[blade] % (1 << level) == 0:
                keep.append([remap[blade] * 7 + int(i) % 7 for i in tri])
        levels.append(np.array(keep, dtype="<u2"))
    return np.array(out, dtype="<f4"), levels


def main():
    import prato
    from erba_meadow import meadow_finish
    from cook import KIT, load_cooker, write_json
    from prato_blades import curves

    p = argparse.ArgumentParser()
    p.add_argument("--source-root", type=Path, required=True)
    p.add_argument("--output-root", type=Path, required=True)
    p.add_argument("--repack", action="store_true", help="Generate new rectangles and IDs from the planting plan")
    args = p.parse_args()
    placements = placements_for(json.loads(WORLD.read_bytes())["objects"], repack=args.repack)
    out = args.output_root
    (out / KIT).mkdir(parents=True, exist_ok=True)
    source = json.loads((Path(__file__).with_name("prato.json")).read_bytes())
    art = load_cooker(Path(__file__).resolve().parent.parent, "architecture")
    raw = art.files({**source, "key": source["source_key"]}, args.source_root, False)
    clumps = curves(raw)
    rows = []
    for size in (4, 2, 1):
        name = f"env_aur_erba_{size}m"
        rel = KIT / (name + ".glb")
        data, levels, dims, sizes = prato.bake(
            art,
            "raduno",
            name,
            raw,
            clumps,
            out,
            None,
            geometry_data=square_mesh(size, clumps),
        )
        if size == 4:
            data = meadow_finish(data, art, prato.lod.encode)
        (out / rel).write_bytes(data)
        meta = {
            "id": name,
            "source": SCRIPT,
            "export": rel.as_posix(),
            "category": "environment",
            "scale_meters": True,
            "runtime_up_axis": "Y",
            "gameplay_forward_axis": "+Z",
            "origin": "base_center",
            "collision": "visual_only",
            "sockets": [],
            "dimensions_m": dims,
            "texture_sizes": sizes,
            "triangles": levels[0],
            "lods": [name + "_lod" + str(i) for i in range(3)],
            "index_lod_triangles": levels,
            "license": source["license"],
            "license_url": source["license_url"],
            "authors": source["authors"],
            "external_assets": [source["page"]],
            "source_manifest": "tools/assets/aurelia/prato.json",
            "sha256": hashlib.sha256(data).hexdigest(),
        }
        write_json((out / rel).with_suffix(".metadata.json"), meta)
        rows.append(
            {
                "id": name,
                "kind": "mesh",
                "source": SCRIPT,
                "cooked": rel.as_posix(),
                "streamable": True,
                "priority": 42,
                "estimated_bytes": len(data),
                "tags": [
                    "environment",
                    "aurelia",
                    "polyhaven",
                    "cc0",
                    "pbr",
                    "botany",
                    "foliage",
                    "vegetation",
                    "grass",
                    "gras",
                    "prato",
                    "category:Nature/Grass",
                ],
            }
        )
        print(name, levels, dims)
    write_json(out / "rows.json", rows)
    write_json(out / "objects.json", placements)
    print("placements", len(placements))


def placements_for(objects, *, repack=False):
    # Keep authored IDs, order and quarter-metre offsets only after checking
    # the complete Studio layout against the independent planting plan.
    if not repack:
        authored = [o for o in objects if o["id"].startswith("aur-erba-")]
        if authored:
            verify_placements(authored, objects)
            return authored
    boxes = planting_masks(objects)
    cells = {(i, j) for i in range(96) for j in range(146) if safe_cell(i, j, boxes)}
    placements = []
    while cells:
        i, j = min(cells)
        best = (1, 1)
        # Greedily choose the largest available rectangle rooted at this cell.
        for w in range(1, 9):
            for d in range(1, 9):
                if w * d > 30 or max(w, d) > 3 * min(w, d):
                    continue
                if w * d <= best[0] * best[1]:
                    continue
                if all((i + di, j + dj) in cells for di in range(w) for dj in range(d)):
                    best = (w, d)
        w, d = best
        cells.difference_update((i + di, j + dj) for di in range(w) for dj in range(d))
        size = 4 if w * d >= 9 else 2 if w * d >= 3 else 1
        n = len(placements) + 1
        placements.append(
            {
                "id": f"aur-erba-{n:05}",
                "name": "Parco | Erba",
                "kind": "mesh",
                "assetId": f"env_aur_erba_{size}m",
                "position": [-147 + i + w / 2, 0.022, -73 + j + d / 2],
                "rotationDegrees": [0, 0, 0],
                "scale": [w / size, 1, d / size],
            }
        )
    return placements


if __name__ == "__main__":
    main()
