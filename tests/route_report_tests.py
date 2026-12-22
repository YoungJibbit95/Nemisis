"""Reproduce independent timestamp and visibility retirement without a GPU."""
import csv
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "performance"))
import route_report as route


def fixture():
    rows = []
    for i in range(9):
        # Five intervals plus four readbacks. The last visibility result
        # arrives on the very last line, two lines after the GPU timestamp.
        rows.append(dict.fromkeys(route.FIELDS, 0) | dict(
            route_frame=i, submitted=100 + i, gpu_frame=98 + i, reject_frame=96 + i,
            width=1920, height=1080, hdr=1, taa=1, ssr=1, gi=1,
            wall_ms=[6.0605, 6.061, 9, 5, 10, 99, 99, 99, 99][i],
            cpu_record_ms=i, gpu_world_ms=i + 1, mesh_indices=100 + i,
            rejected_indices=10 * i, compacted=i, occluded=i, mdi_calls=i + 3))
    return rows


class RouteTest(unittest.TestCase):
    def test_independent_completions_and_delayed_tail(self):
        data = fixture()
        data[4]["gpu_frame"], data[5]["gpu_frame"] = 103, 102
        rows = route.align(data, 5)
        self.assertEqual(len(rows), 5)
        self.assertEqual(rows[2]["gpu_world_ms"], 6)
        self.assertEqual(rows[2]["occluded"], 6)
        self.assertEqual(rows[2]["cpu_record_ms"], 2)
        self.assertEqual(rows[-1]["rejected_indices"], 80)
        self.assertEqual(rows[-1]["mesh_indices"], 104)
        self.assertEqual(rows[-1]["mdi_calls"], 11)
        self.assertEqual(rows[-1]["compacted"], 8)
        self.assertEqual(data[4]["rejected_indices"], 40)

    def test_exact_budget_and_inclusive_last_window(self):
        rows = route.align(fixture(), 5)
        stats = route.summarize(rows)
        self.assertEqual(stats["misses_165"], 3)
        self.assertEqual(stats["longest_miss_streak"], 2)
        self.assertEqual(stats["p99_ms"], 10)
        self.assertAlmostEqual(stats["application_fps"], 5000 / 36.1215)
        self.assertEqual(route.worst_window(rows, 3), rows[2:])
        for r in rows:
            r["wall_ms"] = 3.333333
        self.assertEqual(route.worst_window(rows, 2), rows[:2])
        for invalid in [0, 6]:
            with self.assertRaises(ValueError):
                route.worst_window(rows, invalid)

    def test_reject_broken_captures(self):
        for index, key, value in [(0, "wall_ms", 0), (1, "submitted", 104),
                                  (8, "route_frame", 9), (3, "gi", 0),
                                  (6, "gpu_frame", 103), (6, "gpu_frame", 99),
                                  (8, "reject_frame", 103), (8, "reject_frame", 99)]:
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                rows = fixture()
                rows[index][key] = value
                route.align(rows, 5)
        with self.assertRaises(ValueError):
            route.align(fixture()[:-1], 5)
        rows = fixture()
        rows[0]["gpu_frame"], rows[4]["gpu_frame"] = 102, 98
        with self.assertRaisesRegex(ValueError, "future"):
            route.align(rows, 5)

    def test_report_and_bad_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            manifest = dict(expected_samples=5, width=1920, height=1080, capture_layer=False,
                            image_budget_mib=1536, exe_sha256="a"*64, map_sha256="b"*64,
                            catalog_sha256="c"*64, render_config_sha256="d"*64, route_sha256="e"*64)
            path = folder / "manifest.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            frames = folder / "frames.csv"

            def write(rows):
                with frames.open("w", newline="", encoding="utf-8") as file:
                    writer = csv.DictWriter(file, fieldnames=route.FIELDS)
                    writer.writeheader()
                    writer.writerows(rows)

            rows = fixture()
            rows[1]["material_fallback_draws"] = 3
            write(rows)
            report = route.report(folder, 1, 4, 2)
            self.assertEqual(report["segment"]["fallback_frames"], 1)
            self.assertEqual(report["slowest"]["submitted"], 102)
            self.assertEqual(report["slowest"]["rejected_indices"], 60)
            self.assertEqual(report["worst_window"]["first"], 1)
            for first, stop in [(-1, 2), (0, 6), (1, 1)]:
                with self.assertRaises(ValueError):
                    route.report(folder, first, stop, 1)
            for bad in ["nan", "inf", "-1", ""]:
                with self.subTest(bad=bad), self.assertRaises(ValueError):
                    rows[6]["gpu_world_ms"] = bad
                    write(rows)
                    route.report(folder, window=2)
            write(fixture())
            for key, value in [("capture_layer", True), ("height", 720), ("expected_samples", 6),
                               ("image_budget_mib", False), ("catalog_sha256", "missing")]:
                with self.subTest(key=key), self.assertRaises(ValueError):
                    path.write_text(json.dumps(manifest | {key: value}), encoding="utf-8")
                    route.report(folder, window=2)


if __name__ == "__main__":
    unittest.main()
