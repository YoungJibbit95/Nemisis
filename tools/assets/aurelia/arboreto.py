"""Cook Aurelia's six CC0 Mint models with pinned files and meshoptimizer 1.1.

Use py -3 -B tools/assets/aurelia/arboreto.py --source-root <cache> --output-root
<candidate> --meshoptimizer <library> --evidence <dir> --catalog <rows.json>.
Supply --download only when refreshing a missing source. Use Python 3.13,
NumPy 2.3.1, OpenCV Python Headless 5.1.0.95 and Shapely 2.2.0.
"""

import argparse
import json
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import cv2
from cook import HERE, KIT, load_cooker, write_json

from arboreto_crowns import crown_lods
from arboreto_foliage import profile, resize_maps

sys.path.insert(0, str(HERE.parent))
import static_multi_prop_lods as lod

SCRIPT = "tools/assets/aurelia/arboreto.py"


def cook(args, kit, source, botany, under):
    name = source["id"]
    file = source["geometry"]
    pinned = {
        "url": source["download"],
        "bytes": source["bytes"],
        "sha256": source["sha256"],
    }
    contents = botany.pinned_files(
        {"source_key": ".", "files": {file: pinned}}, args.source_root, args.download
    )
    # Decode the original maps once so color and data can use independent sizes.
    doc, v, t, mat, images, topology = under.mint_geometry(
        dict(source, texture_side=2048), contents, botany
    )
    images, dimensions = resize_maps(images, source, under.encode_rgb)
    v, t = profile(v, t, source, under)
    lo, hi = v[:, :3].min(0), v[:, :3].max(0)
    origin = (lo + hi) * 0.5
    origin[1] = lo[1]
    exported = KIT / f"{name}.glb"
    cooked = args.output_root / exported
    with TemporaryDirectory(dir=args.evidence) as tmp:
        near = Path(tmp) / exported.name
        recipe = Path(tmp) / "indices.zlib"
        candidate = Path(tmp) / "lod.glb"
        botany.write_glb(near, doc, [(v, t)], [mat], images, {}, 0.5, origin)
        if "graft_fraction" in source:
            crown_lods(near, recipe, lod, source)
        else:
            lod.generate(near, recipe, args.meshoptimizer, {0: source["lod_levels"]})
        lod.attach(near, candidate, recipe)
        report = lod.validate(near, candidate, args.evidence / f"{name}.json")
        payload = candidate.read_bytes()
    if report["candidate_sha256"] != source["cooked_sha256"]:
        raise ValueError(f"{name} result differs from the reviewed GLB")
    triangles = report["triangles_total"]
    minimum = min(p["combined_minimum_iou"] for p in report["projections"])
    meta = {
        "id": name,
        "category": "environment",
        "source": SCRIPT,
        "export": exported.as_posix(),
        "generated_by": SCRIPT,
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "bottom center",
        "dimensions_m": (hi - lo).round(5).tolist(),
        "collision": "visual_only",
        "sockets": [],
        "lods": [f"{name}_lod{i}" for i in range(3)],
        "license": kit["license"],
        "license_url": kit["license_url"],
        "authors": kit["authors"],
        "external_assets": [source["page"]],
        "source_sha256": source["sha256"],
        "source_island_analysis": topology,
        "added_leaf_count": source["leaves_per_spray"] * source["sprays"]
        if "graft_fraction" in source
        else source["leaf_profile"][0],
        "sha256": report["candidate_sha256"],
        "near_sha256": report["near_sha256"],
        "bytes": len(payload),
        "near_triangles": triangles[0],
        "index_lod_triangles": triangles,
        "minimum_silhouette_iou": minimum,
        "material_count": 1,
        "texture_dimensions": dimensions,
        "rgba8_full_mip_upper_mib": round(
            sum(x * y for x, y in dimensions.values()) * 16 / 3 / 2**20, 5
        ),
    }
    print(name, meta["dimensions_m"], triangles, minimum, flush=True)
    cooked.parent.mkdir(parents=True, exist_ok=True)
    cooked.write_bytes(payload)
    write_json(cooked.with_suffix(".metadata.json"), meta)
    return {
        "id": name,
        "kind": "mesh",
        "source": SCRIPT,
        "cooked": exported.as_posix(),
        "streamable": True,
        "priority": 42,
        "estimated_bytes": len(payload),
        "tags": source["tags"],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ["source-root", "output-root", "meshoptimizer", "evidence", "catalog"]:
        parser.add_argument("--" + key, type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    kit = json.loads(Path(__file__).with_suffix(".json").read_bytes())
    botany, under = [load_cooker(HERE.parent, i) for i in ("botany", "undergrowth")]
    cv2.setNumThreads(1)
    rows = [cook(args, kit, s, botany, under) for s in kit["sources"]]
    write_json(args.catalog, rows)


if __name__ == "__main__":
    main()
