"""Reproduce the in-place profile from the 100STYLE Neutral_FW recording."""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
import struct
import urllib.request
import zlib

import numpy as np


HEADER = Path(__file__).resolve().parents[3] / "game/src/player/locomotion/RecordedGait.hpp"
SHA256 = "2f28800baa299547c42c257d1c926172542a1e69b46a3d3e6aa0aded0e9b40f6"
URL = "https://zenodo.org/api/records/8127870/files/100STYLE.zip/content"
FIRST, RIGHT, LAST = 578, 618, 657  # Zero-based strike frames, last is next left.
FPS = 60


def source(path, fetch):
    if fetch:
        # Fetch only this local ZIP record. Reject a server ignoring Range.
        request = urllib.request.Request(URL, headers={"Range": "bytes=737218124-739606347"})
        with urllib.request.urlopen(request, timeout=30) as response:
            if response.status != 206:
                raise ValueError("100STYLE archive does not support partial reads")
            record = response.read(2388224)
        name, extra = struct.unpack_from("<HH", record, 26)
        if record[30:30 + name] != b"100STYLE/Neutral/Neutral_FW.bvh":
            raise ValueError("unexpected ZIP entry")
        clip = zlib.decompressobj(-15).decompress(record[30 + name + extra:], 5504826)
    else:
        clip = path.read_bytes()
    if hashlib.sha256(clip).hexdigest() != SHA256:
        raise ValueError("expected the original Neutral_FW.bvh from Zenodo record 8127870")
    if fetch:
        with path.open("xb") as file:
            file.write(clip)
    return clip.decode("ascii")


def rotation(axis, degrees):
    radians = np.radians(degrees)
    i, j = (axis + 1) % 3, (axis + 2) % 3
    matrix = np.zeros((len(degrees), 3, 3))
    matrix[:, axis, axis] = 1
    matrix[:, i, i] = matrix[:, j, j] = np.cos(radians)
    matrix[:, i, j] = -np.sin(radians)
    matrix[:, j, i] = np.sin(radians)
    return matrix


def model_points(clip, first=FIRST, last=LAST):
    """Evaluate the pinned BVH hierarchy with a two-frame derivative margin."""
    header, motion = clip.split("MOTION")
    rows = motion.strip().splitlines()[2:]  # Skip frame count and interval.
    data = np.loadtxt(rows[first - 2:last + 3])
    positions, rotations, parents = {}, {}, []
    channel = 3
    for line in header.splitlines():
        words = line.split()
        if not words:
            continue
        if words[0] in ("ROOT", "JOINT", "End"):
            joint = words[1] if words[0] != "End" else parents[-1] + "End"
            parents.append(joint)
        elif words[0] == "}":
            parents.pop()
        elif words[0] == "OFFSET":
            offset = np.array(words[1:], dtype=float) / 100  # cm to metres
            if len(parents) == 1:
                positions[joint] = offset + data[:, :3] / 100
            else:
                parent = parents[-2]
                positions[joint] = positions[parent] + rotations[parent] @ offset
        elif words[0] == "CHANNELS":
            if words[-3:] != ["Yrotation", "Xrotation", "Zrotation"]:
                raise ValueError("unexpected BVH rotation order")
            y, x, z = data[:, channel:channel + 3].T
            local = rotation(1, y) @ rotation(0, x) @ rotation(2, z)
            rotations[joint] = local if len(parents) == 1 else rotations[parents[-2]] @ local
            channel += 3
    return positions


def profile(points):
    hips = points["Hips"]
    travel = (hips[-3] - hips[2]) * [1, 0, 1]
    distance = np.linalg.norm(travel)
    forward = travel / distance
    right = np.cross(forward, [0, 1, 0])

    def yaw(part):
        span = points["Right" + part] - points["Left" + part]
        return np.degrees(np.arctan2(span @ forward, span @ right))

    def knee(side):
        def pitch(segment):
            return np.arctan2(segment @ forward, -segment[:, 1])

        thigh = points[side + "Knee"] - points[side + "Hip"]
        shin = points[side + "Ankle"] - points[side + "Knee"]
        for segment, rest in [(thigh, 0.437439), (shin, 0.432143)]:
            if not np.allclose(np.linalg.norm(segment, axis=1), rest, atol=1e-6, rtol=0):
                raise ValueError(f"{side} leg scale or segment length changed")
        return np.degrees(pitch(thigh) - pitch(shin))

    def support(side, expected):
        def slow_and_low(joint, height):
            p = points[side + joint]
            speed = FPS * np.linalg.norm(np.gradient(p, axis=0), axis=1)
            return (p[:, 1] < height) & (speed < 0.55)

        # The ankle settles first. During push-off the toe remains planted.
        down = slow_and_low("Ankle", 0.13) | slow_and_low("Toe", 0.06)
        edges = np.flatnonzero(down[2:-2] != down[1:-3]) + FIRST
        if list(edges) != expected:
            raise ValueError(f"{side} contact events moved: {edges}")
        return np.convolve(down, [0.25, 0.5, 0.25], "same")

    channels = [knee("Left"), knee("Right"), support("Left", [578, 625, 657]),
                support("Right", [584, 618]), hips[:, 1], yaw("Hip"), yaw("Shoulder")]
    raw = np.column_stack(channels)[2:-2]
    if not (1.20 < distance < 1.21 and np.all(np.isfinite(raw))
            and raw[0, 5] < 0 < raw[0, 6] and raw[RIGHT - FIRST, 5] > 0):
        raise ValueError("unexpected stride length, side convention or source data")
    print(f"Stride {distance:.6f} m, removed horizontal direction {forward}")
    # Match the two unequal steps to the runtime's half-cycle phase offset.
    phase = np.interp(np.arange(FIRST, LAST + 1), [FIRST, RIGHT, LAST], [0, 0.5, 1])
    keys = np.arange(40) / 40
    closed = raw.copy()
    closed[0] = (raw[0] + raw[-1]) / 2
    samples = np.column_stack([np.interp(keys, phase, track) for track in closed.T])
    mean = samples[:, 4:].mean(axis=0)
    samples[:, 4:] -= mean
    raw[:, 4:] -= mean
    return samples, phase, raw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bvh", type=Path)
    parser.add_argument("--fetch", action="store_true", help="download to a new external BVH file")
    parser.add_argument("--write", action="store_true", help="replace only the header sample rows")
    parser.add_argument("--verify", type=Path, help="compare compiled sampler against source frames")
    args = parser.parse_args()
    samples, phases, raw = profile(model_points(source(args.bvh, args.fetch)))
    rows = []
    for row in samples:
        fields = [f"{value:.6f}F" if i == 4 else f"{value:.4f}F" for i, value in enumerate(row)]
        rows.append("        {" + ", ".join(fields) + "},")
    text = HEADER.read_text(encoding="utf-8")
    start = text.index("        // BEGIN Neutral_FW\n") + len("        // BEGIN Neutral_FW\n")
    end = text.index("        // END Neutral_FW", start)
    expected = text[:start] + "\n".join(rows) + "\n" + text[end:]
    if args.write:
        HEADER.write_text(expected, encoding="utf-8", newline="\n")
    elif text != expected:
        raise ValueError("recorded gait table differs from source")
    print("Verified 40 in-place samples from Neutral_FW.bvh")
    if args.verify:
        output = subprocess.check_output([args.verify.resolve(), "--sample"],
                                         input="\n".join(map(str, phases)), text=True)
        actual = np.loadtxt(io.StringIO(output))
        if actual.shape != raw.shape or not np.all(np.isfinite(actual)):
            raise ValueError("missing or nonfinite sampler output")
        errors = np.max(np.abs(actual - raw), axis=0)
        misses = np.count_nonzero((actual[:, 2:4] >= 0.5) != (raw[:, 2:4] >= 0.5))
        print(f"Max errors {errors}, contact mismatches {misses} / {len(raw) * 2}")
        if misses or np.any(errors > [3, 3, 0.3, 0.3, 0.002, 1, 1]):
            raise ValueError("compiled profile exceeds the stride error budget")


if __name__ == "__main__":
    main()
