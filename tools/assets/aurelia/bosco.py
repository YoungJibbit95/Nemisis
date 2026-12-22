"""Build the Bosco planting kit from checked ambientCG scans.

Python 3.13, NumPy 2.3.1, OpenCV Python Headless 5.1.0.95 and Shapely 2.2.0.
Run from Nemisis with --source-root <cache> --output-root <candidate>
--evidence <lod-directory> --catalog <rows.json>. Add --download only
to fetch missing source archives. Runtime and CI use the supplied GLBs.
"""

import argparse
import json
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import cv2
import numpy as np
from arboreto_crowns import crown_lods
from bosco_geometry import geometry
from bosco_material import material, scans
from cook import HERE, KIT, load_cooker, write_json

sys.path.insert(0, str(HERE.parent))
import static_multi_prop_lods as lod

SCRIPT = "tools/assets/aurelia/bosco.py"


def build_near(plant, files, path, botany, encoder):
    doc, images, dimensions = material(plant, files, encoder)
    vertices, triangles, leaves = geometry(plant)
    p = vertices[:, :3]
    lo, hi = p.min(0), p.max(0)
    origin = (lo + hi) * 0.5
    origin[1] = lo[1]
    normal = vertices[:, 3:6]
    if not np.all(np.isfinite(vertices)) or not np.allclose(
        np.linalg.norm(normal, axis=1), 1
    ):
        raise ValueError(f"{path.stem} vertex data")
    if (
        len(vertices) > 65535
        or not np.allclose(hi - lo, plant["dimensions_m"])
        or abs(lo[1]) > 1e-6
    ):
        raise ValueError(f"{path.stem} placement or vertex budget")
    botany.write_glb(path, doc, [(vertices, triangles)], [0], images, {}, 0.5, origin)
    return dimensions, leaves


def cook(args, kit, plant, files, botany, encoder):
    name = plant["id"]
    exported = KIT / f"{name}.glb"
    cooked = args.output_root / exported
    with TemporaryDirectory(dir=args.evidence) as temp:
        near = Path(temp) / exported.name
        recipe = Path(temp) / "tiers.zlib"
        candidate = Path(temp) / "candidate.glb"
        dimensions, leaves = build_near(plant, files, near, botany, encoder)
        # Reuse the arboretum outline selector. Treat each leaf as its own spray,
        # since the number of leaves per twig varies along the branch.
        crown_lods(
            near,
            recipe,
            lod,
            {
                "sprays": leaves,
                "leaves_per_spray": 1,
                "lod_leaf_fractions": plant["lod_leaf_fractions"],
            },
        )
        lod.attach(near, candidate, recipe)
        report = lod.validate(near, candidate, args.evidence / f"{name}.json")
        payload = candidate.read_bytes()
    if report["candidate_sha256"] != plant["cooked_sha256"]:
        raise ValueError(f"{name} differs from the reviewed GLB")
    triangles = report["triangles_total"]
    minimum = min(p["combined_minimum_iou"] for p in report["projections"])
    sources = [kit["scans"][k] for k in plant["materials"]]
    metadata = {
        "id": name,
        "category": "environment",
        "source": SCRIPT,
        "export": exported.as_posix(),
        "generated_by": SCRIPT,
        "scale_meters": True,
        "runtime_up_axis": "Y",
        "gameplay_forward_axis": "+Z",
        "origin": "bottom center",
        "dimensions_m": plant["dimensions_m"],
        "collision": "visual_only",
        "sockets": [],
        "lods": [f"{name}_lod{i}" for i in range(3)],
        "license": kit["license"],
        "license_url": kit["license_url"],
        "authors": kit["authors"],
        "external_assets": [s["page"] for s in sources],
        "source_sha256": [s["sha256"] for s in sources],
        "seed": plant["seed"],
        "leaves_and_petals": leaves,
        "sha256": report["candidate_sha256"],
        "near_sha256": report["near_sha256"],
        "bytes": len(payload),
        "near_triangles": triangles[0],
        "index_lod_triangles": triangles,
        "minimum_silhouette_iou": minimum,
        "material_count": 1,
        "texture_dimensions": dimensions,
        "rgba8_full_mip_upper_mib": round(
            sum(w * h for w, h in dimensions.values()) * 16 / 3 / 2**20, 5
        ),
    }
    print(name, metadata["dimensions_m"], triangles, minimum, flush=True)
    cooked.parent.mkdir(parents=True, exist_ok=True)
    cooked.write_bytes(payload)
    write_json(cooked.with_suffix(".metadata.json"), metadata)
    return {
        "id": name,
        "kind": "mesh",
        "source": SCRIPT,
        "cooked": exported.as_posix(),
        "streamable": True,
        "priority": 42,
        "estimated_bytes": len(payload),
        "tags": plant["tags"],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ["source-root", "output-root", "evidence", "catalog"]:
        parser.add_argument("--" + key, type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    kit = json.loads((HERE / "bosco.json").read_bytes())
    botany, under = [load_cooker(HERE.parent, i) for i in ("botany", "undergrowth")]
    cv2.setNumThreads(1)
    files = scans(botany, kit, args.source_root, args.download)
    rows = [cook(args, kit, s, files, botany, under.encode_rgb) for s in kit["plants"]]
    write_json(args.catalog, rows)


if __name__ == "__main__":
    main()
