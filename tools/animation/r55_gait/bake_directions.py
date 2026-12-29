"""Reproduce the neutral running, reverse and lateral 100STYLE cycles."""

import argparse
import hashlib
from pathlib import Path
import struct
import urllib.request
import zlib

import numpy as np

from bake import FPS, HEADER, URL, model_points


# ZIP local record ranges in Zenodo 8127870 and SHA-256 of each original BVH.
SOURCES = {
    "FR": (733890804, 735338256, "f46ca526027a3654c8939a0123413f6008906fb32125d5e885eafcaa830831cb"),
    "BW": (727345608, 729978487, "cfa225ff3a29a38d11ecd1b72fa0d917ca6c3dc3b24b3d09a4cb5c28ee9dc5b9"),
    "BR": (725481442, 727345352, "5661951058a5ec50e02a6708a5f9d3ccd09ff768051584cac9611aee8402ea13"),
    "SW": (735338512, 737217868, "07225ded6df11c4eb97a7b42e6121a9e985ae7e8d0f56f9ca971429f9c507ad9"),
    "SR": (732783375, 733890548, "804046d4d29109515fa3f6268f85873bab1dc3d08b87dabbe644eddbf00aec71"),
}

# Zero-based left, right, next left strikes within the supplied Neutral Frame_Cuts.
CYCLES = (
    ("forwardRun", "FR", 499, 521, 546),
    ("backWalk", "BW", 1119, 1153, 1191),
    ("backRun", "BR", 1341, 1360, 1380),
    ("leftWalk", "SW", 602, 637, 672),
    ("rightWalk", "SW", 1581, 1622, 1654),
    ("leftRun", "SR", 548, 577, 592),
    ("rightRun", "SR", 1165, 1177, 1203),
)


def read_bvh(directory, key, fetch):
    start, end, digest = SOURCES[key]
    path = directory / f"Neutral_{key}.bvh"
    if path.exists():
        data = path.read_bytes()
    elif fetch:
        request = urllib.request.Request(URL, headers={"Range": f"bytes={start}-{end}"})
        with urllib.request.urlopen(request, timeout=40) as response:
            if response.status != 206:
                raise ValueError(f"{path.name} partial download unavailable")
            record = response.read(end - start + 1)
        name, extra = struct.unpack_from("<HH", record, 26)
        if record[30:30 + name] != f"100STYLE/Neutral/{path.name}".encode("ascii"):
            raise ValueError("unexpected archive member")
        data = zlib.decompressobj(-15).decompress(record[30 + name + extra:], 6_100_000)
    else:
        raise FileNotFoundError(path)
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"{path} differs from the original recording")
    if not path.exists():
        with path.open("xb") as file:
            file.write(data)
    return data.decode("ascii")


def profile(points, name, first, right_step, last):
    # Facing comes from the hips, not the path. Backpedalling would flip
    # the yaw sign and lateral travel would put the bend axis across the leg.
    hips = points["Hips"]
    right = (points["RightHip"] - points["LeftHip"])[2:-2].mean(axis=0)
    right[1] = 0
    right /= np.linalg.norm(right)
    forward = np.cross([0, 1, 0], right)
    travel = hips[-3] - hips[2]
    travel[1] = 0
    direction = {"forward": forward, "back": -forward, "left": -right, "right": right}
    expected = next(axis for key, axis in direction.items() if name.startswith(key))
    if travel @ expected < .95 * np.linalg.norm(travel):
        raise ValueError(f"{name} has the wrong direction")

    def yaw(part):
        span = points["Right" + part] - points["Left" + part]
        return np.degrees(np.unwrap(np.arctan2(span @ forward, span @ right)))

    def knee(side):
        # A sidestep is not a sagittal pendulum. Measure actual 3D flexion.
        upper = points[side + "Knee"] - points[side + "Hip"]
        lower = points[side + "Ankle"] - points[side + "Knee"]
        for segment, rest in ((upper, .437439), (lower, .432143)):
            if not np.allclose(np.linalg.norm(segment, axis=1), rest, atol=1e-6, rtol=0):
                raise ValueError("unexpected source scale")
        cosine = np.sum(upper * lower, axis=1) / (.437439 * .432143)
        return np.degrees(np.arccos(np.clip(cosine, -1, 1)))

    def contact(side, strikes):
        def loaded(part, threshold):
            p = points[side + part]
            speed = FPS * np.linalg.norm(np.gradient(p, axis=0), axis=1)
            return (p[:, 1] < threshold) & (speed < .65)
        down = loaded("Toe", .068) | loaded("Ankle", .13)
        starts = np.flatnonzero(down[2:-2] & ~down[1:-3]) + first
        if list(starts) != strikes:
            raise ValueError(f"{name} {side} strikes {starts} changed")
        return np.convolve(down, [.25, .5, .25], "same")

    raw = np.column_stack((knee("Left"), knee("Right"), contact("Left", [first, last]),
                           contact("Right", [right_step]), hips[:, 1], yaw("Hip"), yaw("Shoulder")))[2:-2]
    phase = np.interp(np.arange(first, last + 1), [first, right_step, last], [0, .5, 1])
    raw[0] = (raw[0] + raw[-1]) * .5
    samples = np.column_stack([np.interp(np.arange(40) / 40, phase, channel) for channel in raw.T])
    samples[:, 4:] -= samples[:, 4:].mean(axis=0)
    if not np.isfinite(samples).all():
        raise ValueError(f"nonfinite {name} sample")
    return samples


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--fetch", action="store_true", help="retrieve missing original BVHs only")
    parser.add_argument("--write", action="store_true", help="replace the generated directional header")
    args = parser.parse_args()
    sources = {key: read_bvh(args.directory, key, args.fetch) for key in SOURCES}
    lines = ["#pragma once", "", '#include "RecordedGait.hpp"', "",
             "// Generated by tools/animation/r55_gait/bake_directions.py.",
             "// The 100STYLE Dataset - Ian Mason, https://www.ianxmason.com/100style/",
             "// In-place adaptation under CC BY 4.0, https://creativecommons.org/licenses/by/4.0/",
             "", "namespace nemisis::player::pose_detail::cycles {", ""]
    for name, key, first, right_step, last in CYCLES:
        samples = profile(model_points(sources[key], first, last), name, first, right_step, last)
        lines += [f"// Neutral_{key} strikes {first}, {right_step}, {last}.",
                  f"inline constexpr RecordedGait {name}[] = {{"]
        for row in samples:
            values = [f"{v:.6f}F" if i == 4 else f"{v:.4f}F" for i, v in enumerate(row)]
            lines.append("    {" + ", ".join(values) + "},")
        lines += ["};", ""]
    lines += ["} // namespace nemisis::player::pose_detail::cycles", ""]
    output = HEADER.with_name("DirectionalGaits.hpp")
    data = "\n".join(lines)
    if args.write:
        output.write_text(data, encoding="utf-8", newline="\n")
    if output.read_text(encoding="utf-8") != data:
        raise ValueError("directional profiles differ from source")
    print(f"Verified {len(CYCLES)} directional cycles, 40 samples each")


if __name__ == "__main__":
    main()
