"""Headless fixtures for survey frame alignment and Vulkan counter validation."""
import sys
import hashlib
import importlib.util
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from profile_lore import STATIONS, camera_path
from report_render_work import render_report


def timing_fixture():
    rows = []
    for submission in range(1, 8):
        rows.append(f"render_work,{submission},10,3,20,4,16,480,5,0,1,3,30")
        rows.append(f"render_scene,{submission},1,{int(submission >= 3)},1,8,0.001")
        if submission <= 5:
            rows.append(f"render_gpu,{submission},0.2,0.4,0,0")
        if submission >= 2:
            total = 12 if submission == 7 else 5
            rows.append(f"range_frame,{submission - 1},1,{total},1,2,{total - 3}")
    return rows


class ProfileTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.log = Path(temp.name) / "fixture.log"

    def write(self, rows):
        self.log.write_text("\n".join(rows), encoding="utf-8")
        return self.log

    def test_gpu_tail_stays_in_wall_budget(self):
        cameras = [f"survey_camera,{frame},{frame},station_{frame // 4},0,0,0,0,0" for frame in range(7)]
        report = render_report(self.write(timing_fixture() + cameras), 1)
        self.assertEqual(report["paired_submissions"], 3)
        self.assertEqual(report["measured_wall_frames"], 5)
        self.assertEqual(report["initial_environment_wait_frames"], 1)
        self.assertEqual(report["unretired_gpu_tail_frames"], 2)
        self.assertEqual(report["over_165hz_budget_frames"], 1)
        self.assertEqual(report["fraction_over_165hz"], 0.2)
        self.assertAlmostEqual(report["effective_fps"], 5000 / 32)
        self.assertEqual(report["renderer_wall_ms"]["max"], 9)
        self.assertEqual(report["stations"]["station_1"]["over_165hz_budget_frames"], 1)

    def test_invalid_or_missing_intervals_do_not_disappear(self):
        for tag in ("range_frame,3,", "render_gpu,4,", "render_work,4,", "render_scene,4,"):
            with self.subTest(tag=tag):
                rows = [row for row in timing_fixture() if not row.startswith(tag)]
                with self.assertRaises(ValueError):
                    render_report(self.write(rows), 1)
        for bad in ("render_scene,4,1,1,1,8,0.001", "range_frame,3,1,NaN,1,2,2",
                    "range_frame,3,1,50,1,2,2", "render_scene,4,1,0,1,8,0.001"):
            with self.subTest(bad=bad):
                rows = timing_fixture()
                prefix = bad.rsplit(",", 5)[0] + ","
                if bad != "render_scene,4,1,1,1,8,0.001":
                    rows = [row for row in rows if not row.startswith(prefix)]
                with self.assertRaises(ValueError):
                    render_report(self.write(rows + [bad]), 1)

    def test_route_matches_requested_map_extent_clock_and_station(self):
        rows = ["[info][render] Vulkan swapchain created: 1920x1080 images=3",
                "[info][game] Launch profile: renderer=vulkan start_screen=nysa time=night"]
        for frame in range(480):
            rows.append(f"survey_camera,{frame},{frame},{STATIONS['nysa'][frame // 96]},1,2,3,4,5")
        rows[72] = rows[72].replace("lab_gate", "lab_screenshot: Queued screeshot for frame: 88\ngate")
        self.assertEqual(len(camera_path(self.write(rows), "nysa", "night", "1920x1080")), 480)
        with self.assertRaises(ValueError):
            camera_path(self.log, "helion", "night", "1920x1080")
        with self.assertRaises(ValueError):
            camera_path(self.log, "nysa", "day", "1920x1080")
        with self.assertRaises(ValueError):
            camera_path(self.log, "nysa", "night", "1280x720")
        rows[22] = rows[21]
        with self.assertRaises(ValueError):
            camera_path(self.write(rows), "nysa", "night", "1920x1080")

    @unittest.skipUnless(importlib.util.find_spec("PIL"), "Pillow is optional for image reports")
    def test_offline_changed_pixel_thresholds(self):
        from PIL import Image
        from compare_lore_captures import compare

        root = self.log.parent
        old_dir, new_dir = root / "before", root / "after"
        fixtures = []
        for directory, values in ((old_dir, (0, 0)), (new_dir, (8, 9))):
            directory.mkdir()
            image = Image.new("RGB", (2, 1))
            image.putdata([(v, 0, 0) for v in values])
            image.save(directory / "helion-day-88.png")
            digest = hashlib.sha256(image.tobytes()).hexdigest()
            fixtures.append(((2, 1), {}, {("helion", "day", 88): digest}))
        with patch("compare_lore_captures.read_capture", side_effect=fixtures):
            row = compare(old_dir, new_dir)["frames"][0]
        self.assertFalse(row["identical_rgb"])
        self.assertEqual(row["changed_pixels"], 2)
        self.assertEqual(row["pixels_with_channel_delta_over_8"], 1)
        self.assertAlmostEqual(row["mean_abs_channel_delta_8bit"], 17 / 6)


if __name__ == "__main__":
    unittest.main()
