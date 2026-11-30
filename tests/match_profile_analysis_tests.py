"""CPU-only fixtures for 165 Hz match attribution and palette counter checks."""
import sys
import copy
import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from analyze_match_frames import compare_scopes, compare_skinning
from profile_match import (CombatWorkloadRejected, distribution, inspect_frames, inspect_gpu_passes, inspect_snapshot_work, presentation,
                           resume_report, run_series, runtime_hashes, Frame)
from profile_match_cpu import summarize
from report_match_series import summarize as pool_frames
from analyze_match_display import analyze as analyze_display


class MatchProfileAnalysis(unittest.TestCase):
    def test_display_timing_does_not_bridge_domains_or_turn_missing_reports_into_drops(self):
        with tempfile.TemporaryDirectory() as directory:
            run = Path(directory)
            (run / "summary.json").write_text(json.dumps({"run": 1, "status": "complete", "present_mode_actual": "mailbox"}))
            (run / "cpu.csv").write_text("submitted\n10\n11\n12\n13\n14\n15\n")
            (run / "client.log").write_text(
                "present_timing,submitted,swapchain_epoch,status,stage,time_domain,time_domain_id,time_ns,domain_epoch\n"
                "present_timing,10,1,first_pixel_out,4,2,0,1000000,1\n"
                "present_timing,11,1,dropped,4,2,0,0,1\n"
                "present_timing,12,1,first_pixel_out,4,2,0,7000000,1\n"
                "present_timing,14,1,first_pixel_out,4,2,0,13000000,1\n"
                "present_timing,15,2,first_pixel_out,4,2,0,26000000,1\n"
            )
            data = analyze_display(run)
            self.assertEqual(data["status"], {"first_pixel_out": 4, "dropped": 1, "unreported": 1})
            self.assertEqual(data["observed_first_pixel_out_interval_ms"]["samples"], 2)
            self.assertEqual(data["interval_ms_with_no_unknown_intervening_submission"]["samples"], 1)
            self.assertEqual(data["domain_or_time_discontinuities"], 1)

    def test_automatic_presentation_and_driver_fallback(self):
        for mode, fallback in (("mailbox", False), ("fifo", True)):
            lines = [f"Vulkan swapchain created: 1920x1080 present={mode} requested=auto"]
            result = presentation(lines, "auto")
            self.assertEqual(result["present_mode_actual"], mode)
            self.assertEqual(result["present_mode_fallback"], fallback)
            with self.assertRaises(ValueError):
                presentation(lines, "immediate")

    def setUp(self):
        self.cpu = []
        self.backend = []
        self.gpu = []
        self.frames = []
        for key, time, fixed, poses in ((20, 5, 0, 0), (21, 9, 1, 3), (22, 8, 0, 0)):
            self.cpu.append(dict(submitted=key, host_tick=130, present_interval_ms=time,
                fixed_ticks=fixed, fixed_ms=fixed / 2, remote_pose_updates=poses, remote_moving=poses,
                remote_visible=poses, remote_visible_moving_pose=poses, local_palette_accepts=0,
                remote_palette_accepts=0, local_vertices=3, remote_vertices=poses))
            self.backend.append(dict(submitted=key, attempted=key + 10, present_accepted="1", fence_wait_ms=1))
            self.frames.append(("130", time, "0.5", key))
        self.gpu.append(dict(submitted=21, world_ms=0.7, skinning_ms=0.2))

    def test_cohorts_cover_every_frame_and_join_delayed_gpu(self):
        result = compare_scopes(self.cpu, self.backend, self.gpu)
        cohorts = result["cohorts"]
        self.assertEqual(cohorts["over_budget"]["frames"], 2)
        self.assertEqual(cohorts["within_budget/fixed=0,remote_update=0"]["frames"], 1)
        self.assertEqual(cohorts["over_budget/fixed=1,remote_update=1"]["ms"]["gpu.total_ms"]["samples"], 1)
        self.assertAlmostEqual(cohorts["over_budget"]["ms"]["gpu.total_ms"]["mean"], .9)
        self.assertNotIn("gpu.total_ms", cohorts["over_budget/fixed=0,remote_update=0"]["ms"])
        with self.assertRaises(ValueError):
            compare_scopes(self.cpu, self.backend[:-1], self.gpu)

    def test_forced_cpu_has_no_gpu_palette_and_servers_are_joined_by_id(self):
        report = summarize(self.cpu, self.backend, self.frames, 6, True, distribution)
        self.assertEqual(report["remote_peak"]["remote_visible_moving_pose"], 3)
        self.cpu[1]["remote_palette_accepts"] = 1
        with self.assertRaises(ValueError):
            summarize(self.cpu, self.backend, self.frames, 6, True, distribution)
        self.backend[1]["attempted"] += 1
        with self.assertRaises(ValueError):
            summarize(self.cpu, self.backend, self.frames, 6, False, distribution)

    def test_old_and_compute_gpu_pass_totals(self):
        frame = Frame(130, 4, 1, 20, 1920, 1080, 1, 1, 1)
        old = inspect_gpu_passes([["20", ".3", ".7", "0", "0"]], [frame])
        new = inspect_gpu_passes([["20", ".2", ".5", ".1", "0", ".2"]], [frame])
        self.assertNotIn("skinning_ms", old)
        self.assertEqual(new["skinning_ms"]["mean"], .2)

    def test_series_uses_raw_frame_weights_and_keeps_signed_outside_work(self):
        frames = []
        for key, interval, saved, submitted in ((1, 3, 40, 60), (2, 7, 0, 400), (3, 8, 10, 90)):
            frames.append({"run": key, "submitted": key, "present_accepted": 1, "host_tick": 131,
                "times": {"app.present_interval_ms": interval, "app.outside_accounted_work_ms": -1 if key == 2 else 2,
                          "gpu.timed_passes_ms": 1, "gpu.world_ms": 1},
                "counts": {"world_indices": submitted, "world_lod_saved_indices": saved, "shadow_indices": 0,
                           "shadow_lod_saved_indices": 0, "remote_visible_moving_pose": 1,
                           "remote_pose_updates": 1, "fixed_ticks": 1}})
        record = dict(ready_roster={"team0": 1, "team1": 1, "ready": 2},
                      measured_combat=[{"slot": 0, "shots": 3, "hits": 2}, {"slot": 1, "shots": 2, "hits": 1}],
                      server_stats={"ticks": 600, "datagrams": 604, "max_datagram": 550},
                      input_acks=[598, 599], bot_routes=[{"moving_visible": 102}], backend_unsubmitted_attempts=0)
        result = pool_frames(frames, [record] * 3)
        self.assertEqual(result["present_interval_ms"]["median"], 7)
        self.assertEqual(result["present_interval_ms"]["over_budget"], 2)
        self.assertEqual(result["slow_frame_phases_ms"]["app.outside_accounted_work_ms"]["mean"], .5)
        self.assertAlmostEqual(result["color_indices"]["weighted_saved_percent"], 100 * 50 / 600)
        self.assertIsNone(result["shadow_indices"]["weighted_saved_percent"])
        self.assertEqual(result["authoritative"]["teams"][0]["hits"], 6)

    def test_slow_edges_need_the_actual_adjacent_submissions(self):
        ticks = list(range(127, 478, 6))
        data = [[str(tick), "100", "1", str(11 + i), "1920", "1080", "1", "1", "1"]
                for i, tick in enumerate(ticks)]
        gpu = [[str(11 + i), "0", "1", "0", "0"] for i in range(len(ticks))]
        summary = dict(frames=len(ticks), gpu_samples=len(ticks), visible_moving_pose_frames=len(ticks),
                       submitted=11 + len(ticks), skipped=0)
        with self.assertRaises(ValueError):
            inspect_frames(data, gpu, summary)
        summary.update(before_window_tick=119, before_window_submission=10, after_window_tick=483,
                       after_window_submission=11 + len(ticks))
        self.assertEqual(inspect_frames(data, gpu, summary)["first_tick_offset"], 7)
        summary["after_window_submission"] += 1
        with self.assertRaises(ValueError):
            inspect_frames(data, gpu, summary)

    def test_all_peers_receive_a_full_sequence_of_bounded_host_snapshots(self):
        line = "MATCH_STATS ticks=600 datagrams=3624 max_datagram=985 snapshot_bytes=3544799"
        self.assertEqual(inspect_snapshot_work([line], 12)["ticks"], "600")
        for invalid in ("datagrams=604", "datagrams=3623", "max_datagram=1201", "snapshot_bytes=2", "ticks=599"):
            key = invalid.split("=")[0]
            broken = " ".join(invalid if field.startswith(key + "=") else field for field in line.split())
            with self.assertRaises(ValueError):
                inspect_snapshot_work([broken], 12)

    def test_ab_requires_same_executable_and_verified_gpu_path(self):
        stats = {"p95": 4, "p99": 5, "max": 6, "over_165_hz_budget": 2}
        run = dict(run=1, status="complete", vulkan_device="device", present_mode_actual="immediate", frames=100,
                   mean_wall_fps=211, wall_frame_ms=stats, gpu_frame_ms=stats,
                   cpu_ms={"present_interval_ms": stats}, gpu_pass_ms={"skinning_ms": stats},
                   gpu_palette_accepts={"local": 0, "remote": 0})
        baseline = dict(scenario={"map": "helion", "skinning_requested": "cpu"},
                        binaries={k: {"sha256": k} for k in ("client", "server")}, size=[1920, 1080],
                        measurement_host_ticks=[120, 479], runtime_file_sha256={"map": "a"},
                        frame_budget_165_hz_ms=1000 / 165, runtime_files_changed=[], runs=[run])
        candidate = copy.deepcopy(baseline)
        candidate["scenario"]["skinning_requested"] = "auto_gpu"
        candidate["runs"][0]["gpu_palette_accepts"] = {"local": 2, "remote": 2}
        def compare():
            with patch.object(Path, "read_text", side_effect=map(json.dumps, (baseline, candidate))):
                return compare_skinning(Path("cpu"), Path("gpu"))
        self.assertEqual(len(compare()["runs"]), 1)
        candidate["binaries"]["client"]["sha256"] = "different"
        with self.assertRaises(ValueError):
            compare()

    def test_fingerprints_cover_external_lod_buffers_and_textures(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            directory = root / "project-fps-candidate"
            directory.mkdir()
            manifest = {"assets": [{"cooked": "project-fps-candidate/observer.gltf"}]}
            (directory / "ready_assets.json").write_text(json.dumps(manifest))
            (directory / "observer.gltf").write_text(json.dumps({
                "buffers": [{"uri": "observer%20lod.bin"}], "images": [{"uri": "skin.png"}]}))
            lod = directory / "observer lod.bin"
            lod.write_bytes(b"mid low")
            (directory / "skin.png").write_bytes(b"texture")
            previous = runtime_hashes(root)
            lod.write_bytes(b"changed")
            current = runtime_hashes(root)
            self.assertEqual([k for k in previous if previous[k] != current[k]], ["project-fps-candidate/observer lod.bin"])
            self.assertIn("project-fps-candidate/skin.png", previous)
            shader_dir = root / "build/Novacore-Engine/generated/novacore/shaders"
            shader_dir.mkdir(parents=True)
            (shader_dir / "skin_mesh.comp.spv").write_bytes(b"compute")
            self.assertIn("novacore-shaders/skin_mesh.comp.spv", runtime_hashes(root, root / "build/Release/game.exe"))

    def test_resume_preserves_failed_attempt_and_archives_original_hashes(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp)
            report = {"scenario": {}, "size": [1920, 1080], "measurement_host_ticks": [120, 479],
                      "frame_budget_165_hz_ms": 1000/165, "runtime_root": temp, "runtime_file_sha256": {"a": "v"},
                      "runtime_file_sha256_after": {"a": "v"}, "runtime_files_changed": [], "present_mode_requested": "immediate",
                      "platform": "p", "cpu": "c", "binaries": {role: {"sha256": "hash"} for role in ("server", "client")},
                      "runs": [{"run": 1, "status": "complete", "vulkan_device": "d", "present_mode_actual": "immediate"},
                               {"run": 2, "status": "incomplete", "error": "missing combat"}]}
            for record in report["runs"]:
                d = directory / f"run-{record['run']:02d}"
                d.mkdir()
                (d / "summary.json").write_text(json.dumps(record))
            original = json.dumps(report).encode()
            (directory / "summary.json").write_bytes(original)
            mismatch = {**report, "runtime_file_sha256": {"a": "changed"}}
            with self.assertRaises(ValueError):
                resume_report(directory, mismatch)
            resumed = resume_report(directory, report)
            self.assertEqual((directory / "series-through-attempt-02.json").read_bytes(), original)
            args = SimpleNamespace(server="s", client="c", runs=3, retry_combat=1, output=directory)
            def run(args, directory, record):
                if record["run"] == 3:
                    raise CombatWorkloadRejected("no combat")
                record.update(vulkan_device="d", present_mode_actual="immediate", frames=100, mean_wall_fps=200,
                              wall_frame_ms={"p99": 6}, gpu_frame_ms={"p99": 1})
            with patch("profile_match.file_sha256", return_value="hash"), patch("profile_match.run_match", run), patch("builtins.print"):
                run_series(args, resumed)
            self.assertEqual([r["status"] for r in resumed["runs"]], ["complete", "incomplete", "incomplete", "complete", "complete"])
            self.assertEqual(json.loads((directory / "run-02/summary.json").read_bytes()), report["runs"][1])


if __name__ == "__main__":
    unittest.main()
