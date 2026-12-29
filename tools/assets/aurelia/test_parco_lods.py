"""Verify repeatable plant LOD recipes against the near-only Aurelia cook."""

import argparse
import hashlib
import json
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--near-root", type=Path, required=True)
    parser.add_argument("--project-root", type=Path, required=True)
    args = parser.parse_args()
    from parco_lods import bake

    directory = Path("assets/generated/aurelia")
    catalog = json.loads(
        (args.project_root / "configs/assets/nemisis_assets.json").read_bytes()
    )
    by_id = {row["id"]: row for row in catalog["assets"]}
    profiles = list(Path(__file__).with_name("parco_recipes").glob("*.indices.zlib"))
    assert len(profiles) == 8, "Eight Aurelia plant profiles"
    with tempfile.TemporaryDirectory() as work:
        for recipe in sorted(profiles):
            asset_id = recipe.name.removesuffix(".indices.zlib")
            path = directory / (asset_id + ".glb")
            near = (args.near_root / path).read_bytes()
            metadata = json.loads(
                (args.near_root / path.with_suffix(".metadata.json")).read_bytes()
            )
            assert metadata["sha256"] == hashlib.sha256(near).hexdigest()
            candidate, lod_metadata = bake(near, recipe, Path(work))
            assert candidate == (args.project_root / path).read_bytes()
            actual = json.loads(
                (args.project_root / path.with_suffix(".metadata.json")).read_bytes()
            )
            assert lod_metadata["sha256"] == actual["sha256"]
            assert lod_metadata["index_lod_triangles"] == actual["index_lod_triangles"]
            assert (
                actual["near_triangles"]
                == metadata["near_triangles"]
                == lod_metadata["index_lod_triangles"][0]
            )
            assert by_id[asset_id]["estimated_bytes"] == len(candidate)
            try:
                bake(near[:-1] + bytes([near[-1] ^ 1]), recipe, Path(work))
            except ValueError as exc:
                assert "SHA-256" in str(exc), exc
            else:
                raise AssertionError(f"Accepted wrong near SHA-256 for {asset_id}")
    print(
        "Eight plants recooked byte-for-byte, with valid LOD order and rejected mismatched sources."
    )


if __name__ == "__main__":
    main()
