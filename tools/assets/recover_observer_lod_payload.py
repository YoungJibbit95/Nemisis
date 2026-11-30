"""Recover the missing, already-authored observer index payload without changing its identity.

Run with the pinned meshoptimizer library built as described by cook_operator_lods.
Only the exact recorded compressed payload is accepted. Existing source assets and
metadata are never rewritten. Generated candidates stay in a temporary directory.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import tempfile

from cook_operator_lods import (
    SOURCE, METADATA, PAYLOAD, SIMPLIFIER, append_observer_lods,
    open_glb, regenerate, sha256_file,
)


def recover(library: Path, output: Path) -> None:
    original = json.loads(METADATA.read_text(encoding="utf-8"))
    if original["simplifier"] != SIMPLIFIER:
        raise ValueError("Simplifier identity differs from authored metadata")
    if sha256_file(SOURCE) != original["source_sha256"]:
        raise ValueError("Source GLB digest differs from authored metadata")
    if output.exists():
        if sha256_file(output) != original["payload_sha256"]:
            raise ValueError("Refusing to overwrite a different existing payload")
        print(f"Existing verified payload: {output}")
        return
    with tempfile.TemporaryDirectory(prefix="observer-lod-recovery-") as directory:
        candidate = Path(directory)
        metadata = candidate / "lods.json"
        payload = candidate / "lods.bin.zlib"
        regenerate(library, source=SOURCE, metadata=metadata, payload_file=payload)
        regenerated = json.loads(metadata.read_text(encoding="utf-8"))
        digest = sha256_file(payload)
        if regenerated != original or digest != original["payload_sha256"]:
            raise ValueError(
                f"Cook does not reproduce authored identity: expected {original['payload_sha256']}, "
                f"got {digest}. Restore the original payload or obtain asset-owner acceptance "
                "of a separately validated recook; do not replace the recorded digest."
            )
        doc, binary = open_glb(SOURCE)
        append_observer_lods(doc, bytearray(binary), source=SOURCE,
                             metadata_file=METADATA, payload_file=payload)
        # Original consumer validates each material, vertex/index count, range,
        # triangle alignment, decreasing LOD levels and source/payload digests.
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("xb") as stream:
            stream.write(payload.read_bytes())
        print(f"Recovered exact authored payload: {digest} ({output.stat().st_size} bytes)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--meshoptimizer-library", required=True, type=Path)
    parser.add_argument("--output", default=PAYLOAD, type=Path)
    args = parser.parse_args()
    recover(args.meshoptimizer_library, args.output)
