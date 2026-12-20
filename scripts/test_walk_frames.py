import csv
import json
import tempfile
import unittest
from pathlib import Path

from walk_frames import gc_intervals, hitch_window, summarize


class WalkFramesTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.start = dict(binary=r"D:\Test\Thames-Win64-Shipping.exe", exitCode=0, command=(
            "-dx12 -NoSound -NoVSync -THRes=2 -RenderOffscreen -THInterface -THAA=0 -THFG=0 "
            "-THQuality=0 -THSky=3 -THWarm=5 -THSeconds=0 -THRoute=15 -THMetres=109 "
            "-THVelocity=300 -THAt=270 -THFolder=private -THBufferedClips").split())
        self.finish = dict(ok=True, frames=4, route=15, walk_m=109.1, ground_checks=3,
                           missing_floor=0, blocked=0, free=0, flight=0)
        common = dict(out_x=1920, out_y=1080, internal_x=1281, internal_y=721, dx12=1, dlss_on=1,
                      quality=0, aa=0, weather=3, fg_request=0, fg_active=0, levels_added=0,
                      levels_removed=0, gc_count=0, gc_ms=0, wp_busy=0, local_mib=4000,
                      nonlocal_mib=150, ram_mib=2600, commit_mib=6300, over_mib=0, draws=700,
                      gt_ms=1, rt_ms=2, rhi_ms=1, gpu_ms=7)
        self.rows = [dict(common, frame=i, ms=ms, t=t, phase=int(i > 1)) for i, (ms, t) in
                     enumerate(((1000, 1), (50, 1.05), (100, 1.15), (110, 1.26)), 1)]
        self.rows[0].update(local_mib=6000, gc_count=1, gc_ms=21, dlss_on=0)
        self.rows[3].update(gc_ms=2.5, gc_count=1, levels_removed=4)

    def measure(self, **opts):
        for name, value in (("launch", self.start), ("finish", self.finish)):
            (self.folder / f"{name}.json").write_text(json.dumps(value))
        with (self.folder / "frames.csv").open("w", newline="") as fp:
            writer = csv.DictWriter(fp, fieldnames=self.rows[0])
            writer.writeheader()
            writer.writerows(self.rows)
        return summarize(self.folder, **opts)

    def test_walk_only(self):
        d = self.measure()
        self.assertEqual((d["frames"], d["gt50"], d["gt100"]), (3, 2, 1))
        self.assertEqual((d["fps"], d["p99_ms"], d["peak_at_s"]), (11.54, 110, .21))
        self.assertEqual((d["max_local_mib"], d["sum_gc_count"], d["max_gc_ms"]), (4000, 1, 2.5))
        self.assertEqual((d["sum_levels_removed"], d["extra"]), (4, "-THBufferedClips"))

    def test_incomplete_and_bad_profiles(self):
        for key, value in (("dx12", 0), ("dlss_on", 0), ("fg_active", 1), ("internal_x", 1280),
                           ("frame", 5), ("t", 1.3), ("ms", 0), ("gpu_ms", "nan"), ("phase", 0)):
            with self.subTest(key=key):
                old = self.rows[2][key]
                self.rows[2][key] = value
                with self.assertRaises(ValueError):
                    self.measure(allow_unverified=True)
                self.rows[2][key] = old

    def test_ground_and_profile(self):
        self.finish["missing_floor"] = 1
        with self.assertRaises(ValueError):
            self.measure()
        self.finish["missing_floor"] = 0
        self.start["command"].append("-THRoute=11")
        with self.assertRaises(ValueError):
            self.measure()

    def test_older_build_requires_explicit_opt_in(self):
        for r in self.rows:
            for key in ("dx12", "dlss_on", "gc_count", "gc_ms", "levels_added", "levels_removed"):
                del r[key]
        with self.assertRaises(ValueError):
            self.measure()
        d = self.measure(allow_unverified=True)
        self.assertEqual((d["render_check"], d["max_gc_ms"]), ("request-only", ""))

    def test_compact_storage_validation(self):
        self.start["command"].remove("-THBufferedClips")
        self.start["command"].append("-THVerifyClips")
        with self.assertRaises(ValueError):
            self.measure()
        self.finish.update(verified_keys=42, clip_bytes=412)
        self.assertEqual(self.measure()["verified_keys"], 42)

    def test_return_leg(self):
        self.start["command"].append("-THBack=350")
        for row in self.rows:
            row["leg"] = 0
        with self.assertRaises(ValueError):
            self.measure()
        self.rows[3]["leg"] = 1
        self.assertIn("-THBack=350", self.measure()["extra"])

    def test_hitch_window_separates_elapsed_time_from_position(self):
        rows = [dict(frame=i+1, t=100+i/10, x=-16250+(i-800)*30, y=-32461,
                     cells=i, visible=4, ram_mib=1500, local_mib=3400, ms=12)
                for i in range(850)]
        for i, ms in [(209, 100), (210, 20), (225, 40), (240, 90), (815, 32), (830, 70)]:
            rows[i]["ms"] = ms
        data = hitch_window("test", rows)
        self.assertEqual((data["frames"], data["gt16_67"], data["gt33_33"]), (30, 2, 1))
        self.assertEqual((data["peak_at_s"], data["peak_ms"]), (22.5, 40))
        self.assertEqual((data["cells_22"], data["cells_23"]), (220, 230))
        self.assertEqual((data["pass_at_s"], data["pass_ms"]), (81.5, 32))
        self.assertEqual((data["cells_in"], data["cells_out"]), (800, 829))
        self.assertEqual(data["pass_gc_count"], "")
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            hitch_window("short", rows[:240])
        with self.assertRaisesRegex(ValueError, "complete eastbound"):
            hitch_window("partial", rows[:820])
        with self.assertRaisesRegex(ValueError, "memory sample"):
            hitch_window("missing", rows[:220] + rows[230:])
        rows[810]["x"] -= 60
        with self.assertRaisesRegex(ValueError, "complete eastbound"):
            hitch_window("reversal", rows)
        rows[810]["x"] += 60
        rows[810]["y"] = 0
        with self.assertRaisesRegex(ValueError, "complete eastbound"):
            hitch_window("interrupted", rows)

    def test_hitch_window_rejects_other_routes(self):
        with self.assertRaisesRegex(ValueError, "Route11"):
            self.measure(window=True)

    def test_gc_stages_are_from_one_collection_interval(self):
        for row in self.rows:
            row.update(gc_pre_ms=0, gc_reach_ms=0, gc_post_ms=0)
        self.rows[1].update(gc_count=1, gc_ms=2.8, gc_pre_ms=.2, gc_reach_ms=2.5, gc_post_ms=.1)
        self.rows[3].update(gc_pre_ms=1, gc_reach_ms=1.5)
        data = self.measure()
        self.assertEqual(data["largest_gc_frame"], "2")
        self.assertEqual(float(data["largest_gc_pre_ms"]), .2)
        self.assertEqual(float(data["peak_gc_ms"]), 2.5)

    def test_gc_intervals_keep_partial_stages_and_exclude_warmup(self):
        self.finish.update(parallel_gc=1)
        for row in self.rows:
            row.update(gc_pre_ms=0, gc_reach_ms=0, gc_post_ms=0)
        self.rows[1].update(gc_count=2, gc_ms=2.8, gc_pre_ms=.2, gc_reach_ms=2.5, gc_post_ms=.1)
        self.measure()
        first, last = gc_intervals(self.folder)
        self.assertEqual((first["frame"], first["time"], first["count"], first["complete"]), (2, 0, 2, 1))
        self.assertEqual((last["frame"], last["time"], last["total"], last["complete"]), (4, .21, 2.5, 0))
        self.assertEqual(last["cap"], "")
        self.rows[3]["gc_pre_ms"] = 5
        self.measure()
        with self.assertRaisesRegex(ValueError, "Invalid GC"):
            list(gc_intervals(self.folder))

    def test_gc_intervals_require_instrumentation(self):
        self.measure()
        with self.assertRaisesRegex(ValueError, "instrumentation"):
            list(gc_intervals(self.folder))
        for r in self.rows:
            r.update(gc_pre_ms=0)
        with self.assertRaisesRegex(ValueError, "Incomplete GC"):
            self.measure(allow_unverified=True)

    def test_gc_intervals_without_events(self):
        self.finish.update(parallel_gc=0)
        for r in self.rows:
            r.update(gc_pre_ms=0, gc_reach_ms=0, gc_post_ms=0, gc_count=0, gc_ms=0)
        self.measure()
        self.assertEqual(list(gc_intervals(self.folder)), [])
        self.rows[-1]["gc_ms"] = 1
        self.measure()
        with self.assertRaisesRegex(ValueError, "without collection"):
            list(gc_intervals(self.folder))


if __name__ == "__main__":
    unittest.main()
