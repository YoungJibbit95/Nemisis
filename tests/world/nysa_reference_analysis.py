"""CPU-only checks of the colony recording and comparison contract."""

import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from analyze_nysa_reference import (PASSED_ARGS, QUERY_TAIL, RANGE_WARMUP, ROUTE_HEADER,
                                    analyze, read_capture, survey_route)


class NysaReferenceAnalysis(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.binary = self.root / "nemisis_game.exe"
        self.names, self.ticks = survey_route(ROOT / ROUTE_HEADER)
        self.total = len(self.names) * self.ticks

    def recording(self, phase, *, without_host=False, alter=lambda lines: lines, flags=PASSED_ARGS):
        directory = self.root / phase
        directory.mkdir(exist_ok=True)
        (directory / "audit.json").write_text(json.dumps({
            "exit_code": 0, "command": ["test-wrapper", str(self.binary), *flags, f"--time={phase}"],
        }), encoding="utf-8")
        lines = [
            "[info][render] Vulkan swapchain created: 1920x1080 images=3 present=mailbox requested=auto",
            "[info][render] Vulkan physical device selected: Test GPU",
            "[info][render] Vulkan runtime detected: 1.4 / Test GPU",
            f"[info][game] Launch profile: renderer=vulkan require_vulkan=true start_screen=nysa time={phase} lock_dev_range=false",
            "[info][game] Directional shadow preview: ready=1 resolution=1024 caster_draws=5 skinned_caster_draws=0",
            "[info][game] Material texture preview: ready=1 budget_bytes=1073741824",
        ]
        for frame in range(self.total):
            name, submission = self.names[frame // self.ticks], frame + 1
            lines.extend([
                f"survey_camera,{frame},{frame},{name},-2,1.7,-9,45,-1",
                f"survey_lod,{frame},74,100,200",
                f"render_work,{submission},2,0,2,0,{submission},{3*submission},5,0,1,1,0",
                f"render_scene,{submission},1,1,1,4,0.008",
                f"render_shadow_indices,{submission},150",
            ])
            # The arrives-with frame is in another station at the cuts.
            if submission > QUERY_TAIL:
                complete = submission - QUERY_TAIL
                lines.append(f"render_gpu,{complete},0.25,{complete / 1000},0.125,0")
            if not without_host and frame >= RANGE_WARMUP:
                lines.append(f"range_frame,{frame},1,2.25,0.25,0.5,1.5")
        log = directory / "game.log"
        log.write_text("\n".join(alter(lines)) + "\n", encoding="utf-8")
        return read_capture(log, phase, self.binary, self.names, self.ticks)

    def test_exact_submission_join_and_measured_sample_counts(self):
        day = self.recording("day")
        night = self.recording("night")
        report = analyze(day, night, self.names, self.ticks)
        first = report["stations"]["colony_sky"]["day"]
        last = report["stations"]["sample_optical_bench"]["night"]
        self.assertEqual(len(report["stations"]), 13)
        self.assertEqual(first["world_ms"], {"median": .0485, "p95": .092, "p99": .096})
        self.assertEqual(first["indexed_draws"]["median"], 48.5)
        self.assertEqual(first["host_wall_samples"], 84)
        self.assertEqual(first["host_wall_ms"]["prepare_ms"]["median"], .5)
        self.assertEqual(last["gpu_samples"], 94)
        self.assertEqual(last["world_ms"]["p99"], 1.246)
        self.assertEqual(last["host_wall_samples"], 96)
        self.assertEqual(report["untimed_terminal_submissions"], [1247, 1248])

    def test_incomplete_or_invalid_input_is_rejected(self):
        for prefix, replacement, expected in (
            ("render_gpu,600,", None, "GPU query gap"),
            ("render_gpu,1246,", None, "missing terminal"),
            ("render_gpu,500,", "render_gpu,500,0.2,NaN,0,0", "non-finite sample"),
            ("render_gpu,501,", "render_gpu,501,-0.2,0.5,0,0", "negative measurement"),
            ("render_gpu,502,", "render_gpu,502,0,0,0,0", "non-positive GPU world"),
            ("range_frame,15,", None, "incomplete range_frame"),
            ("range_frame,16,", "range_frame,16,1,4.0,0.25,0.5,1.5", "inconsistent host"),
            ("render_work,550,", None, "incomplete render_work"),
            ("render_shadow_indices,123,", None, "incomplete render_shadow_indices"),
            ("survey_camera,1,", "survey_camera,1,0,colony_sky,-2,1.7,-9,45,-1", "tick or station"),
        ):
            with self.subTest(prefix=prefix):
                def edit(lines):
                    return [replacement if line.startswith(prefix) else line for line in lines
                            if replacement is not None or not line.startswith(prefix)]

                with self.assertRaisesRegex(ValueError, expected):
                    self.recording("day", alter=edit)
        with self.assertRaisesRegex(ValueError, "duplicate render_gpu ID"):
            self.recording("day", alter=lambda lines: lines + ["render_gpu,600,0,1,0,0"])

    def test_paired_config_and_camera_are_required(self):
        day = self.recording("day")
        with self.assertRaisesRegex(ValueError, "1920x1080 drawable"):
            self.recording("night", alter=lambda lines: [line.replace("1920x1080", "1280x720") for line in lines])
        with self.assertRaisesRegex(ValueError, "exactly the colony reference flags"):
            self.recording("night", flags=PASSED_ARGS + ("--profile-no-frustum",))

        for old, new, expected in (
            ("present=mailbox", "present=fifo", "incompatible Vulkan settings"),
            ("survey_camera,1,1,colony_sky,-2", "survey_camera,1,1,colony_sky,-3", "camera or FOV differ"),
            ("survey_lod,2,74", "survey_lod,2,55", "camera or FOV differ"),
            ("render_scene,1,1", "render_scene,1,0", "different reflection settings"),
        ):
            with self.subTest(old=old):
                night = self.recording("night", alter=lambda lines: [line.replace(old, new) for line in lines])
                with self.assertRaisesRegex(ValueError, expected):
                    analyze(day, night, self.names, self.ticks)

    def test_host_timings_are_never_inferred_from_the_gpu(self):
        day = self.recording("day", without_host=True)
        night = self.recording("night", without_host=True)
        report = analyze(day, night, self.names, self.ticks)
        self.assertFalse(report["host_wall_timings"])
        self.assertIsNone(report["stations"]["colony_sky"]["day"]["host_wall_ms"])
        night = self.recording("night")
        with self.assertRaisesRegex(ValueError, "range_frame samples differ"):
            analyze(day, night, self.names, self.ticks)


if __name__ == "__main__":
    unittest.main()
