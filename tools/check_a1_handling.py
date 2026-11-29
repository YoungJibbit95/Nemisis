"""Record the mounted A1 or Project M4 on the native Nysa sprint, sight and reload route."""
import argparse
import csv
import hashlib
import io
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageStat


def hash_file(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def verify_playback(film, rows):
    probe = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
        "stream=width,height,avg_frame_rate,nb_frames,duration", "-of", "json", str(film)
    ]))["streams"][0]
    if (int(probe["width"]), int(probe["height"]), probe["avg_frame_rate"], int(probe["nb_frames"])) != (1920, 1080, "60/1", len(rows)):
        raise ValueError(f"Unexpected encoded video stream: {probe}")
    # Measure the decoded movie so an encoder repeating a few frames cannot pass
    # merely by writing a plausible container frame count.
    width, height = 256, 144
    samples = subprocess.check_output([
        "ffmpeg", "-v", "error", "-i", str(film), "-an", "-vf", f"scale={width}:{height}:flags=area",
        "-fps_mode", "passthrough", "-f", "rawvideo", "-pix_fmt", "gray", "-"
    ])
    size = width * height
    if len(samples) != size * len(rows):
        raise ValueError("Decoded movie has a different number of images from the game trace")
    deltas = []
    previous = None
    for offset in range(0, len(samples), size):
        frame = Image.frombytes("L", (width, height), samples[offset:offset + size])
        if previous is not None:
            deltas.append(ImageStat.Stat(ImageChops.difference(frame, previous)).mean[0])
        previous = frame
    sprint = [difference for difference, row in zip(deltas, rows[1:]) if row["carry"] > .55]
    if sprint and 2 * sum(difference > .5 for difference in sprint) < len(sprint):
        raise ValueError("Fewer than half the sprint frames have a visible change in the encoded movie")
    return dict(stream=probe, decoded_frames=len(rows), adjacent_pairs=len(deltas),
                adjacent_mean_luma_delta_above_half=sum(value > .5 for value in deltas),
                sprint_pairs=len(sprint), changing_sprint_pairs=sum(value > .5 for value in sprint))


def run(exe, runtime, log, m4, raw_movie=None):
    env = dict(os.environ)
    for key in ("NOVACORE_CAPTURE_BGRA", "NOVACORE_CAPTURE_FRAMES", "NOVACORE_CAPTURE_HZ",
                "NOVACORE_CAPTURE_DELAY_MS", "NOVACORE_CAPTURE_MIN_FRAMES",
                "VK_SCREENSHOT_DIR", "VK_SCREENSHOT_FRAMES"):
        env.pop(key, None)
    if "VK_INSTANCE_LAYERS" in env:
        env["VK_INSTANCE_LAYERS"] = os.pathsep.join(layer for layer in env["VK_INSTANCE_LAYERS"].split(os.pathsep)
                                                    if layer != "VK_LAYER_LUNARG_screenshot")
    if raw_movie:
        env.update(NOVACORE_CAPTURE_BGRA=str(raw_movie), NOVACORE_CAPTURE_FRAMES="270")
    with log.open("wb") as stream:
        subprocess.run([str(exe), "--m4-handling-check" if m4 else "--a1-handling-check"], cwd=runtime, env=env, stdout=stream,
                       stderr=subprocess.STDOUT, check=True, timeout=160)
    rows, contacts, elapsed = [], [], []
    trace = log.read_text(errors="replace")
    if raw_movie and "capture_complete frames=270 width=1920 height=1080 format=bgra8" not in trace:
        raise ValueError(f"Incomplete native capture in {log}")
    if "start_screen=nysa" not in trace or "Entered playable map: dev_range" in trace:
        raise ValueError(f"Handling sequence left its Nysa route in {log}")
    for row in csv.reader(io.StringIO(trace)):
        if row and row[0] == "a1_handling":
            _, tick, base, layer, progress, ammo, carry, shot, ads = row
            rows.append(dict(tick=int(tick), base=base, layer=layer, reload=float(progress),
                             ammo=int(ammo), carry=float(carry), shot=float(shot), ads=float(ads)))
        if row and row[0] == "a1_landing":
            contacts.append((int(row[1]), row[3], float(row[-2]), float(row[-1])))
        if row and row[0] == "a1_present_ms":
            elapsed.append((int(row[1]), float(row[2])))
    expected = list(range(270))
    if any(sequence != expected for sequence in ([s["tick"] for s in rows], [c[0] for c in contacts], [e[0] for e in elapsed])):
        raise ValueError(f"Incomplete fixed-tick trace in {log}")
    expected_asset = "wpn_project_rifle_m4a1_ready_preview" if m4 else "wpn_a1_vesper_field_01"
    if any(c[1] != expected_asset for c in contacts):
        raise ValueError(f"{expected_asset} missing at one or more handling ticks in {log}")
    if not all(math.isfinite(gap) and gap >= 0 for _, _, right, left in contacts for gap in (right, left)):
        raise ValueError(f"Invalid hand contact in {log}")
    durations = sorted(value for _, value in elapsed)
    if not all(math.isfinite(value) and value > 0 for value in durations):
        raise ValueError(f"Invalid submission timing in {log}")
    timing = dict(p50_ms=durations[134], p95_ms=durations[256], p99_ms=durations[267], max_ms=durations[-1],
                  render_seconds=sum(durations)/1000, frames_over_165hz=sum(t > 1000/165 for t in durations))
    return rows, contacts, timing


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("client", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--runtime-root", type=Path)
    parser.add_argument("--scratch", type=Path, help="Temporary volume for the uncompressed native capture")
    equipment = parser.add_mutually_exclusive_group()
    equipment.add_argument("--previous-gloves", action="store_true", help="Validate the matching previous-art control")
    equipment.add_argument("--m4", action="store_true", help="Record the regular Project M4 viewmodel")
    args = parser.parse_args()
    exe, out = args.client.resolve(strict=True), args.output.resolve()
    runtime = args.runtime_root.resolve(strict=True) if args.runtime_root else exe.parent
    out.mkdir(parents=True, exist_ok=False)
    asset = "chr_a1_fp_arms_01"
    inputs = dict(client_sha256=exe, glove_sha256=runtime/f"assets/export/gltf/characters/{asset}.glb",
                  weapon_sha256=runtime/"assets/generated/studio/wpn_a1_vesper_field_01.glb",
                  map_sha256=runtime/"assets/maps/prototypes/nysa.map")
    if args.m4:
        inputs.update(glove_sha256=runtime/"project-fps-candidate/arms_ready.glb",
                      weapon_sha256=runtime/"project-fps-candidate/rifle_ready.glb",
                      body_sha256=runtime/"project-fps-candidate/body_ready.glb")
    identities = {key: hash_file(path) for key, path in inputs.items()}
    rows, contacts, baseline_ms = run(exe, runtime, out/"route.log", args.m4)
    maximum_gap = max(max(row[2:]) for row in contacts)
    sprint = [s for s in rows if s["base"] == asset + "_sprint"]
    reload = [s for s in rows if s["layer"] == asset + "_reload"]
    if args.m4:
        sprint = [s for s in rows if s["carry"] > .55]
        reload = [s for s in rows if s["reload"] > 0]
        if len(sprint) < 12 or len(reload) < 40 or max(s["reload"] for s in reload) < .85:
            raise ValueError(f"Missing gameplay carry or reload coverage in {out}")
    elif args.previous_gloves:
        if sprint or reload:
            raise ValueError("Previous-art control selected the new actions")
    elif len(sprint) < 12 or len(reload) < 40 or max(s["reload"] for s in reload) < 0.85:
        raise ValueError(f"Missing authored carry or reload coverage in {out}")
    if not (max(s["carry"] for s in rows) > .55 and max(s["shot"] for s in rows) > .2
            and min(s["ammo"] for s in rows) < rows[0]["ammo"] == rows[-1]["ammo"]
            and rows[-1]["ads"] > .85 and maximum_gap < .001):
        raise ValueError(f"Input, ammunition, sight or 1 mm hand contact check failed in {out}")
    frame_bytes = 1920 * 1080 * 4
    scratch = args.scratch.resolve(strict=True) if args.scratch else Path(tempfile.gettempdir())
    needed = 270 * frame_bytes + 256 * 1024**2
    if not args.scratch and shutil.disk_usage(scratch).free < needed:
        scratch = out
    if shutil.disk_usage(scratch).free < needed:
        raise RuntimeError(f"Insufficient free space for the native A1 capture in {scratch}")
    with tempfile.TemporaryDirectory(prefix="nemisis-a1-", dir=scratch) as temp:
        raw_movie = Path(temp)/"native.bgra"
        captured_rows, captured_contacts, capture_ms = run(exe, runtime, out/"capture.log", args.m4, raw_movie)
        if (captured_rows, captured_contacts) != (rows, contacts):
            raise ValueError("Capturing changed the deterministic trace")
        if raw_movie.stat().st_size != 270 * frame_bytes:
            raise ValueError("Truncated or unexpected native image extent")
        if identities != {key: hash_file(path) for key, path in inputs.items()}:
            raise ValueError("Runtime inputs changed during the native captures")
        film = out/"handling.mp4"
        ffmpeg = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-f", "rawvideo", "-pixel_format", "bgra",
                  "-video_size", "1920x1080", "-framerate", "60", "-i", str(raw_movie), "-an", "-c:v", "libx264",
                  "-preset", "veryfast", "-crf", "17", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(film)]
        peaks = [("Ready", 8), ("Sprint", 48), ("Sight", 82), ("Shot", 88)]
        for label, progress in (("Release", .25), ("Reseat", .69)):
            measured = min((s for s in rows if s["tick"] >= 102), key=lambda s: abs(s["reload"] - progress))
            peaks.append((label, measured["tick"]))
        sheet = Image.new("RGB", (1080, 454), "#172329")
        draw = ImageDraw.Draw(sheet)
        subprocess.run(ffmpeg, check=True, timeout=160)
        with raw_movie.open("rb") as stream:
            for index, (label, tick) in enumerate(peaks):
                stream.seek(tick * frame_bytes)
                rgb = Image.frombytes("RGB", (1920, 1080), stream.read(frame_bytes), "raw", "BGRX")
                x, y = (index % 3)*360, (index // 3)*227
                sheet.paste(rgb.resize((360,202), Image.Resampling.LANCZOS), (x,y))
                draw.text((x+8,y+207), f"{label}  /  {tick}", fill="white")
                rgb.save(out/f"{label.lower()}.png")
        sheet.save(out/"sequence.jpg", quality=94)
    report = dict(**identities, film_sha256=hash_file(film), playback=verify_playback(film, rows),
                  unrecorded=baseline_ms, recorded=capture_ms,
                  ticks=270, video_frames=270, fps=60, viewport=[1920,1080], maximum_grip_gap_m=maximum_gap,
                  right_grip_gap_m=max(c[2] for c in contacts), left_grip_gap_m=max(c[3] for c in contacts),
                  initial_ammo=rows[0]["ammo"], minimum_ammo=min(s["ammo"] for s in rows), final_ammo=rows[-1]["ammo"],
                  sprint_samples=len(sprint), reload_samples=len(reload), weapon=contacts[0][1], events=peaks)
    (out/"summary.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report))


if __name__ == "__main__":
    main()
