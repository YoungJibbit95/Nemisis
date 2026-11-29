"""Vault recipe and compatible CLI for the shared static prop LOD cook."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/assets"))
from static_prop_lods import attach as attach_static_lods, encode, generate, main, open_glb, validate

RECIPE = ROOT / "assets/source/blender/environments/env_nysa_sample_vault_01.indices.zlib"


def attach(source, destination, recipe=RECIPE):
    return attach_static_lods(source, destination, recipe)


if __name__ == "__main__":
    main(default_recipe=RECIPE)
