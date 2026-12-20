"""Regression checks for the benchmark gate, without requiring Unreal."""
import csv
import json
import tempfile
import unittest
from pathlib import Path

from bench1080 import summarize


class WalkTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.result = dict(ok=True, frames=3, route=11, walk_m=80.01, ground_checks=3, missing_floor=0, blocked=0)
        base = dict(x=0, y=0, gt_ms=5, wp_busy=0, loading=0, phase=1, out_x=1920, out_y=1080, quality=0, aa=0, weather=3, fg_active=0,
                    local_mib=4000, ram_mib=7000, commit_mib=11000, over_mib=0, visible=70, cells=80)
        self.rows = [dict(base, frame=1, t=1, ms=999, phase=0), dict(base, frame=2, t=2, ms=50),
                     dict(base, frame=3, t=2.11, ms=110)]
        self.log = self.folder / "engine.log"
        self.log.write_text(
            "Creating D3D12 RHI with Max Feature Level SM6\n"
            "-THWarm=5 -THVelocity=300 -RenderOffscreen -NoSound -THInterface\n"
            "THAMES_PROFILE quality=0 sky=3 output=1920,1080 AA=DLSS Quality enabled=1 requestedFG=0\n"
            "[2026.12.19-07.20.00:123] THAMES_READY t=6.2s\n"
            "THAMES_START t=11.2s route=11 onguide=1 flight=0 distance=208.000 m\n")
        (self.folder / "launch.json").write_text(
            '{"start":"2026-12-19T15:19:30.0000000+08:00","exitCode":0}', encoding="utf-8-sig")

    def measure(self):
        (self.folder / "finish.json").write_text(json.dumps(self.result))
        with (self.folder / "frames.csv").open("w", newline="") as f:
            out = csv.DictWriter(f, fieldnames=self.rows[0])
            out.writeheader()
            out.writerows(self.rows)
        return summarize(self.folder)

    def test_metrics_exclude_warmup(self):
        data = self.measure()
        self.assertEqual((data["p99_ms"], data["gt50"], data["fps"]), (110, 1, 12.5))
        self.assertEqual(data["launch_to_ready_s"], 30.12)

    def test_windows(self):
        self.rows[1].update(t=1, ms=20)
        self.rows[2].update(t=11, ms=50)
        self.rows.extend([dict(self.rows[2], frame=4, t=22, ms=101),
                          dict(self.rows[2], frame=5, t=25, ms=120, gt_ms=77)])
        self.result["frames"] = 5
        windows = self.measure()["windows"]
        self.assertEqual(windows["first10"]["gt20"], 0)
        self.assertEqual(windows["after10"]["gt50"], 2)
        self.assertIsNone(windows["after10"]["next_gt_ms"])
        self.assertEqual(windows["s21_24"]["frame"], 4)
        self.assertEqual(windows["s21_24"]["next_gt_ms"], 77)

    def test_wrong_rhi(self):
        self.log.write_text(self.log.read_text().replace("D3D12", "D3D11"))
        self.assertRaises(ValueError, self.measure)

    def test_packaged_startup_markers(self):
        launch = self.folder / "launch.json"
        info = json.loads(launch.read_text(encoding="utf-8-sig"))
        info["binary"] = r"D:\Trial\Windows\Thames\Binaries\Win64\Thames.exe"
        launch.write_text(json.dumps(info))
        self.log.write_text(
            "LogInit: Build Configuration: Development\nCreating new Pipeline Library.\n"
            "LogPSOHitching: Encountered 50 PSO creation hitches so far\n"
            "LogPSOHitching: Encountered 100 PSO creation hitches so far\n"
            "Opened FPipelineCacheFile: ../../../Thames/Saved/Thames_PCD3D_SM6.upipelinecache (GUID: X) with 109 entries.\n"
            "Waiting on static mesh A\n" + self.log.read_text() +
            "LogPSOHitching: Encountered 150 PSO creation hitches so far\n"
            "Waiting on static mesh B\nTHAMES_COMPLETE t=12s\nWaiting on static mesh C\n")
        d = self.measure()
        self.assertEqual((d["runtime"], d["configuration"]), ("standalone", "Development"))
        self.assertTrue(d["new_library"])
        self.assertEqual((d["pre_ready_pso_hitches_min"], d["user_pso_entries"], d["walk_mesh_wait_logs"]),
                         (100, 109, 1))

    def test_development_alone_does_not_imply_standalone(self):
        self.log.write_text("LogInit: Build Configuration: Development\n-game\n" + self.log.read_text())
        d = self.measure()
        self.assertEqual(d["runtime"], "editor-game")
        self.assertIsNone(d["pre_ready_pso_hitches_min"])
        self.assertIsNone(d["user_pso_entries"])

    def test_wrong_resolution(self):
        self.rows[-1]["out_x"] = 888
        self.assertRaises(ValueError, self.measure)

    def test_startup_intervals(self):
        self.assertNotIn("launch_to_loadmap_s", self.measure())
        markers = (
            "[2026.12.19-07.19.31:000] Creating D3D12 RHI\n"
            "[2026.12.19-07.19.34:250] LogInit: Display: Game Engine Initialized.\n"
            "[2026.12.19-07.19.35:000] LogLoad: LoadMap: /Game/Thames/Maps/PlaneWalk?Name=Player\n"
            "[2026.12.19-07.19.37:000] LogLoad: Took 2.00 seconds to LoadMap(/Game/Thames/Maps/PlaneWalk)\n")
        self.log.write_text(markers + self.log.read_text())
        data = self.measure()
        self.assertEqual((data["launch_to_loadmap_s"], data["rhi_to_engine_s"], data["after_loadmap_s"]),
                         (5.0, 3.25, 23.123))
        self.log.write_text(markers + self.log.read_text())
        self.assertNotIn("launch_to_loadmap_s", self.measure())

    def test_light_source_is_observed(self):
        self.assertNotIn("light_source", self.measure())  # older builds
        line = "THAMES_LIGHT_LOAD source=binary worker_ms=46.210 wait_ms=0.004 fixtures=38194 displays=5486\n"
        self.log.write_text(line + self.log.read_text())
        data = self.measure()
        self.assertEqual((data["light_source"], data["light_worker_ms"], data["light_wait_ms"]),
                         ("binary", 46.21, 0.004))
        self.assertEqual((data["light_fixtures"], data["light_displays"]), (38194, 5486))
        self.log.write_text(self.log.read_text().replace("source=binary", "source=json"))
        self.assertEqual(self.measure()["light_source"], "json")  # automatic fallback

    def test_json_control_requires_confirmation(self):
        self.log.write_text("-THJsonLights\n" + self.log.read_text())
        self.assertRaises(ValueError, self.measure)
        self.log.write_text("THAMES_LIGHT_LOAD source=binary worker_ms=12 wait_ms=0 fixtures=1 displays=0\n" +
                            self.log.read_text())
        self.assertRaises(ValueError, self.measure)
        self.log.write_text(self.log.read_text().replace("source=binary", "source=json"))
        self.assertTrue(self.measure()["json_lights_flag"])

    def test_unusable_light_measurement(self):
        original = self.log.read_text()
        line = "THAMES_LIGHT_LOAD source=binary worker_ms=12 wait_ms=0 fixtures=1 displays=0\n"
        for marker in (line * 2, line.replace("displays=0", "displays=0x"), line.replace("wait_ms=0", "wait_ms=nan")):
            with self.subTest(marker=marker):
                self.log.write_text(marker + original)
                self.assertRaises(ValueError, self.measure)

    def test_truncated_capture(self):
        self.rows.pop()
        self.assertRaises(ValueError, self.measure)

    def test_incomplete_walk(self):
        self.result["walk_m"] = 5
        self.assertRaises(ValueError, self.measure)

    def test_collision_failure(self):
        self.result["missing_floor"] = 1
        self.assertRaises(ValueError, self.measure)

    def test_missing_dlss(self):
        self.log.write_text(self.log.read_text().replace("enabled=1", "enabled=0"))
        self.assertRaises(ValueError, self.measure)


if __name__ == "__main__":
    unittest.main()
