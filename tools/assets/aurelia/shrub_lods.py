"""Derive nested index tiers for the two opaque, mask-clipped Aurelia shrubs."""

import argparse
from heapq import heappop, heappush
from pathlib import Path
import json
import sys
import zlib

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import static_multi_prop_lods as lod


def clipped_tiers(vertices, triangles):
    # Trim the smallest exposed slivers first. Interior triangles can only
    # enter the queue when an adjacent removal exposes one of their edges.
    points = vertices[triangles].astype(np.float64)
    area = np.linalg.norm(np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0]), axis=1)

    def edges(row):
        a, b, c = row
        return [tuple(sorted(pair)) for pair in ((a, b), (b, c), (c, a))]

    owners = {}
    for index, row in enumerate(triangles):
        for edge in edges(row):
            owners.setdefault(edge, set()).add(index)
    queue = []
    for index, row in enumerate(triangles):
        if any(len(owners[edge]) == 1 for edge in edges(row)):
            heappush(queue, (area[index], index))

    retained = np.ones(len(triangles), dtype=bool)
    removed = 0
    for fraction in (0.17, 0.20):
        while removed < int(len(triangles) * fraction):
            if not queue:
                raise ValueError("No exposed edges left on clipped foliage")
            _, index = heappop(queue)
            if not retained[index]:
                continue
            retained[index] = False
            removed += 1
            for edge in edges(triangles[index]):
                neighbors = owners[edge]
                neighbors.remove(index)
                if len(neighbors) == 1:
                    neighbor = next(iter(neighbors))
                    heappush(queue, (area[neighbor], neighbor))
        yield triangles[retained].astype("<u2").ravel()


def generate(near, work, expected_hash):
    if lod.source_digest(near).hex() != expected_hash:
        raise ValueError(f"{near.name}: unexpected near shrub geometry or materials")
    doc, data = lod.open_glb(near)
    _, primitives = lod.rigid_primitives(doc)
    if len(primitives) != 1:
        raise ValueError("Expected one shrub primitive")
    primitive = primitives[0]
    vertices = lod.positions_from(doc, data, primitive)
    triangles = lod.indices_from(doc, data, primitive["indices"]).reshape(-1, 3)
    if triangles.max() > 65535:
        raise ValueError("Shrub recipe requires 16-bit vertex indices")
    medium, far = clipped_tiers(vertices, triangles)
    recipe = work / (near.stem + ".indices.zlib")
    payload = (lod.RECIPE_HEADER.pack(lod.MAGIC, bytes.fromhex(expected_hash), 1)
               + lod.PRIMITIVE_HEADER.pack(0, 5123, medium.size, far.size)
               + medium.tobytes() + far.tobytes())
    recipe.write_bytes(zlib.compress(payload, 9))
    result = work / near.name
    lod.attach(near, result, recipe)
    report = lod.validate(near, result, work / (near.stem + ".silhouette.json"))
    print(near.name, report["triangles_total"], flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--near-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    kit = Path("assets/generated/aurelia")
    for variant in ("a", "c"):
        name = f"env_aur_shrub_{variant}"
        stored = Path(__file__).resolve().parents[3] / kit / (name + ".metadata.json")
        expected = json.loads(stored.read_bytes())["near_sha256"]
        generate(args.near_root / kit / (name + ".glb"), args.output, expected)


if __name__ == "__main__":
    main()
