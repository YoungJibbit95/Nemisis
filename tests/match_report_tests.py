import io
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "performance"))
import match_report


def fixture():
    # Delayed GPU retirement. Submission 42 has no GPU sample.
    return """match_profile_frame,host_tick,wall_ms,gpu_ms,submitted,drawable_width,drawable_height
match_profile_frame,120,100,2,41,1920,1080
match_profile_frame,240,40,,42,1920,1080
match_profile_frame,240,40,5,43,1920,1080
match_profile_frame,479,60,3,44,1920,1080
match_profile_gpu,44,1,1.5,0.5,0,0
match_profile_gpu,41,0,2,0,0,0
match_profile_gpu,43,0,5,0,0,0
match_profile_cpu,submitted,host_tick,present_interval_ms,work_ms,world_indices,shadow_indices
match_profile_cpu,41,120,4,2,300,30
match_profile_cpu,42,240,8,2,600,60
match_profile_cpu,43,240,9,2,900,60
match_profile_cpu,44,479,5,2,300,60
match_profile_backend,submitted,present_accepted,prepare_ms,fence_wait_ms,present_ms
match_profile_backend,42,0,100,100,100
match_profile_backend,43,1,0.1,2.4,0.5
MATCH_PROFILE map=aurelia role=network sample_first_tick=120 sample_last_tick=479 before_window_tick=119 before_window_submission=40 after_window_tick=480 after_window_submission=45 frames=4 gpu_samples=3 drawable_width=1920 drawable_height=1080 complete=1
"""


class MatchReportTests(unittest.TestCase):
    def test_intervals_and_late_gpu(self):
        r = match_report.report(io.StringIO(fixture()))
        full = r["full"]
        self.assertEqual(full["metrics"]["present_interval_ms"]["p99"], 9)
        self.assertEqual(full["worst"]["world_ms"], 5)
        self.assertEqual(full["metrics"]["world_ms"]["samples"], 3)
        self.assertEqual(full["metrics"]["prepare_ms"]["max"], 0.1)
        self.assertEqual(full["longest_over_budget"], 2)
        self.assertEqual(full["within_percent"], 50)
        self.assertEqual(full["late_world_indices"]["max"], 900)
        self.assertEqual(r["from_tick_240"]["frames"], 3)
        self.assertEqual(r["from_tick_240"]["metrics"]["world_ms"]["samples"], 2)

    def test_reject_broken_matches(self):
        for old, new in (("complete=1", "complete=0"), ("frames=4", "frames=5"),
                         ("gpu,43", "gpu,41"), ("gpu,43", "gpu,45"),
                         ("cpu,43", "cpu,37"), ("cpu,43,240", "cpu,43,241"),
                         ("cpu,43,240,9", "cpu,43,240,nan"),
                         ("44,1920", "44,1280"), ("after_window_tick=480", "after_window_tick=479")):
            with self.subTest(case=new), self.assertRaises(ValueError):
                match_report.report(io.StringIO(fixture().replace(old, new)))

    def test_no_pooling(self):
        with self.assertRaises(ValueError):
            match_report.report(io.StringIO(fixture()*2))


if __name__ == "__main__":
    unittest.main()
