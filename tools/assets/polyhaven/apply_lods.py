"""Attach source-bound LOD recipes to GLBs from the Poly Haven near-mesh cook.

Example from Nemisis root:
  python tools/assets/polyhaven/apply_lods.py --near-root build/polyhaven-near --output-root build/polyhaven-lod --evidence build/polyhaven-lod-evidence

The existing static_prop_lods module validates unchanged near data and both
LOD silhouettes. Keep the near-only files separately for source-bound recipes.
"""
import argparse
import pathlib
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
import static_prop_lods


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--near-root", type=pathlib.Path, required=True)
    parser.add_argument("--output-root", type=pathlib.Path, required=True)
    parser.add_argument("--evidence", type=pathlib.Path, required=True)
    recipes = pathlib.Path(__file__).resolve().parent / "lod"
    available = sorted(f.name.removesuffix(".indices.zlib") for f in recipes.glob("*.indices.zlib"))
    if not available:
        parser.error("No source-bound recipes found")
    parser.add_argument("--ids", nargs="+", choices=available, default=available)
    args = parser.parse_args()
    if args.near_root.resolve() == args.output_root.resolve():
        parser.error("Near and output roots must be different")
    args.output_root.mkdir(parents=True, exist_ok=True)
    for name in args.ids:
        source = args.near_root / (name + ".glb")
        recipe = recipes / (name + ".indices.zlib")
        evidence = args.evidence / name
        evidence.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.output_root) as tmp:
            candidate = pathlib.Path(tmp) / (name + ".glb")
            static_prop_lods.attach(source, candidate, recipe)
            static_prop_lods.validate(source, candidate, evidence)
            candidate.replace(args.output_root / (name + ".glb"))
        print("VALIDATED", name, flush=True)


if __name__ == "__main__":
    main()
