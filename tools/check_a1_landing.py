"""Capture a deterministic equipped A1 Dev Range landing and ADS interruption on Vulkan."""

import argparse
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image
from sdk_log import strip_screenshot_notices


def run(client, log_path, extra_environment=None):
    with log_path.open("wb") as log:
        subprocess.run([str(client), "--a1-landing-check"], cwd=client.parent,
                       stdout=log, stderr=subprocess.STDOUT, check=True, timeout=120,
                       env={**os.environ, **(extra_environment or {})})
    output = strip_screenshot_notices(log_path.read_text(encoding="utf-8", errors="replace"))
    samples = []
    for row in csv.reader(io.StringIO(output)):
        if row and row[0] == "a1_landing":
            _, frame, tick, weapon, clip, fov, land, ads, right, left = row
            samples.append(dict(frame=int(frame), tick=int(tick), weapon=weapon, clip=clip,
                                fov=float(fov), land=float(land), ads=float(ads),
                                right_gap_m=float(right), left_gap_m=float(left)))
    if [s["frame"] for s in samples] != list(range(200)) or any(s["frame"] != s["tick"] for s in samples):
        raise ValueError(f"Expected 200 consecutive tick/present pairs. Inspect {log_path}")
    return samples


def choose(samples):
    def cue(group, role):
        return [s for s in group if s["clip"] == f"chr_a1_fp_arms_01_{role}"]

    first = cue(samples[24:106], "land")
    second = cue(samples[106:180], "land")
    if len(first) < 10 or len(second) < 3:
        raise ValueError("Both physical jumps must enter the authored landing")
    recovery = cue(samples[first[-1]["frame"] + 1:106], "idle")
    interrupted = [s for s in cue(samples[second[0]["frame"]:180], "aim") if s["land"] > 0 and s["ads"] > 0]
    if not recovery or not interrupted:
        raise ValueError("Expected a completed landing and an independent ADS interruption")
    return {"ready": samples[22], "landing": first[0], "compression": first[len(first) // 2],
            "recovered": recovery[min(8, len(recovery) - 1)], "second-landing": second[-1],
            "ads-interrupt": interrupted[0], "ads-settled": samples[179]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("client", type=Path)
    parser.add_argument("output", type=Path, help="New directory for evidence")
    args = parser.parse_args()
    client = args.client.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    baseline = run(client, output / "route.log")
    shots = choose(baseline)
    with tempfile.TemporaryDirectory() as temporary:
        samples = run(client, output / "capture.log", {
            "VK_INSTANCE_LAYERS": "VK_LAYER_LUNARG_screenshot",
            "VK_SCREENSHOT_DIR": temporary,
            "VK_SCREENSHOT_FRAMES": ",".join(str(s["frame"]) for s in shots.values())})
        if samples != baseline:
            raise ValueError("Rendering the SDK capture changed the fixed input/pose trace")
        for name, sample in shots.items():
            with Image.open(Path(temporary) / f"{sample['frame']}.ppm") as frame:
                if frame.size != (1280, 720):
                    raise ValueError(f"Unexpected swapchain extent at {name}")
                frame.save(output / f"{name}.png")
    with client.open("rb") as binary:
        digest = hashlib.file_digest(binary, "sha256").hexdigest()
    maximum_gap = {side: max(s[f"{side}_gap_m"] for s in samples) for side in ("right", "left")}
    report = dict(client_sha256=digest, viewport=[1280, 720], hz=60, frames=len(samples),
                  backend="vulkan-world", sockets="evaluated A1 hand origins to cooked weapon grip origins",
                  maximum_gap_m=maximum_gap, screenshots=shots)
    (output / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    if any(not 0 <= s[f"{side}_gap_m"] < 0.001 for s in samples for side in maximum_gap):
        raise ValueError(f"A1 contact exceeded the two-bone solver's 1 mm tolerance. Inspect {output}")


if __name__ == "__main__":
    main()
