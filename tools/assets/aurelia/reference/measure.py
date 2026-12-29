"""CPU view-frustum and first-frame LOD costs for the standalone instance inputs.

NumPy is only required by this analysis. No rendering, GPU memory estimates or occlusion.
"""
import argparse
import csv
import json
import math
from pathlib import Path

import numpy as np

from instances import COUNTS, RECORD, digest


def read_cases(folder):
    spec = json.loads((folder/"manifest.json").read_bytes())
    if spec["version"] != 1 or spec["format"] != RECORD.format or spec["stride"] != RECORD.size:
        raise ValueError("Unexpected instance layout")
    if tuple(case["count"] for case in spec["cases"]) != COUNTS:
        raise ValueError("Unexpected case sizes")
    data = b""
    for case in spec["cases"]:
        chunk = (folder/case["file"]).read_bytes()
        if not (len(chunk) == case["bytes"] == case["count"]*RECORD.size and
                chunk.startswith(data) and digest(chunk) == case["sha256"]):
            raise ValueError("Invalid binary case " + case["file"])
        data = chunk
    records = np.frombuffer(data, np.dtype([("asset", "<u4"), ("transform", "<f4", (7,))]))
    tr = records["transform"]
    if (records["asset"].max() >= len(spec["assets"]) or
            not np.isfinite(tr).all() or tr[:,4:].min() <= 0):
        raise ValueError("Invalid instance transform or asset")
    return spec, records


def camera(pose, width, height, vertical):
    yaw, pitch = (math.radians(pose[k]) for k in ("yaw", "pitch"))
    eye = np.array([pose[k] for k in "xyz"])
    forward = np.array([math.cos(pitch)*math.sin(yaw), math.sin(pitch),
                        math.cos(pitch)*math.cos(yaw)])
    right = np.array([-math.cos(yaw), 0, math.sin(yaw)])
    up = np.cross(right, forward)
    focal = height*.5/math.tan(math.radians(vertical)*.5)
    return eye, right, up, forward, focal


class Scene:
    def __init__(self, spec, records):
        self.spec, self.records = spec, records
        meshes = spec["assets"]
        counts = np.array([len(m["primitives"]) for m in meshes])
        starts = np.cumsum(counts)-counts
        parts = [p for m in meshes for p in m["primitives"]]
        ids = records["asset"]
        self.owner = np.repeat(np.arange(len(ids)), counts[ids])
        self.asset = ids[self.owner]
        first = np.cumsum(counts[ids])-counts[ids]
        self.part = np.arange(len(self.owner))-first[self.owner]
        pi = starts[self.asset]+self.part
        mats = np.array([p["material"] for p in parts])
        self.material = np.unique(np.column_stack((self.asset, mats[pi])), axis=0,
                                  return_inverse=True)[1].reshape(-1)
        self.bytes = np.array([m["bytes"] for m in meshes])
        self.tri = np.array([(p["triangles"] + [p["triangles"][-1]]*2)[:3] for p in parts])[pi]
        lo = np.array([p["lo"] for p in parts])[pi]
        hi = np.array([p["hi"] for p in parts])[pi]
        tr = records["transform"][self.owner].astype(np.float64)
        self.s = np.sin(np.radians(tr[:,3]))
        self.c = np.cos(np.radians(tr[:,3]))
        self.half = (hi-lo)*.5*tr[:,4:]
        x, y, z = ((hi+lo)*.5*tr[:,4:]).T
        self.center = tr[:,:3]+np.column_stack((x*self.c+z*self.s, y, z*self.c-x*self.s))

    def local(self, axis):
        x,y,z = axis
        return np.column_stack((self.c*x-self.s*z, np.full(len(self.s), y), self.s*x+self.c*z))

    def support(self, axes):
        return np.einsum("ij,ij->i", np.abs(axes), self.half)

    def project(self, view, width=1920, height=1080, vertical=74, far=120.):
        # Evaluate the oriented primitive box against all six clip planes.
        eye, right, up, forward, focal = camera(view, width, height, vertical)
        delta = self.center-eye
        z = np.einsum("ij,j->i", delta, forward)
        depth = self.local(forward)
        radius = self.support(depth)
        near = z-radius
        keep = (z+radius >= .03) & (near <= far)
        extent = np.zeros_like(z)
        for axis, pixels in [(right, width), (up, height)]:
            row = self.local(axis)*(2*focal/pixels)
            middle = np.einsum("ij,j->i", delta, axis)*(2*focal/pixels)
            keep &= (z-middle+self.support(depth-row) >= 0)
            keep &= (z+middle+self.support(depth+row) >= 0)
            span = pixels*self.support(row*z[:,None]-depth*middle[:,None])
            extent = np.maximum(span, extent)
        # NovaCore GeometryLod.hpp, target before hysteresis. Missing levels
        # retain the last available index stream.
        denom = z*near
        tier = np.where((near <= 5) | (extent >= 105*denom) | (extent <= 0), 0,
                        np.where(extent >= 52*denom, 1, 2))
        return keep, tier, self.tri[np.arange(len(tier)), tier]

    def metrics(self, mask, triangles):
        ids = np.unique(self.asset[mask])
        return dict(instances=len(np.unique(self.owner[mask])), primitives=int(mask.sum()),
                    materials=len(np.unique(self.material[mask])),
                    triangles=int(triangles[mask].sum()), assets=len(ids),
                    cookedBytes=int(self.bytes[ids].sum()))


def evaluate(folder, poses, vertical):
    spec, records = read_cases(folder)
    scene = Scene(spec, records)
    rows = []
    for pose in poses:
        mask, _, tris = scene.project(pose, vertical=vertical)
        for count in (spec["meshPrefix"], *COUNTS):
            rows.append(dict(station=pose["name"], count=count, verticalFov=vertical,
                             **scene.metrics(mask & (scene.owner < count), tris)))
    with (folder/"frustum.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(out, list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    for count in (spec["meshPrefix"], *COUNTS):
        print(count, "all full LOD", scene.metrics(scene.owner < count, scene.tri[:,0]))
    print(len(rows), "first-frame costs without occlusion")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--vertical", type=float, default=74.)
    args = parser.parse_args()
    if not 1 < args.vertical < 179:
        parser.error("Expected vertical field of view in degrees")
    evaluate(args.folder, json.loads(Path(__file__).with_name("route.json").read_bytes()), args.vertical)
