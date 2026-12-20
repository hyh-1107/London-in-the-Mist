import unittest
from pathlib import Path
from unittest.mock import patch

from hitch_diagnosis import cell_filename, collections, log_events, predict_crossings, streaming_peak


class HitchTests(unittest.TestCase):
    def test_legacy_level_filename(self):
        self.assertEqual(cell_filename(1, -3), "F10AEF7RLU11A99BQ6CM2I2BE")
        self.assertNotEqual(cell_filename(1, -2), cell_filename(1, -3))

    def test_peak_interval_across_minute(self):
        wait = "Waiting on static mesh StaticMesh /Game/Thames/Mesh/ab/W_abc.W_abc"
        lines = ["[2026.12.19-01.00.30:990][100]" + wait,
                 "[2026.12.19-01.00.50:000][100]THAMES_START t=5",
                 "[2026.12.19-01.01.12:010][201]" + wait,
                 "[2026.12.19-01.01.12:020][201]Waiting for static meshes to be ready 1/2",
                 "[2026.12.19-01.01.12:027][201]AddToWorld: updating components for "
                 "/Game/Thames/Maps/PlaneWalk/XYZ took (less than) 16.00 ms",
                 "[2026.12.19-01.01.12:050][202]" + wait.replace("W_abc", "W_next")]
        self.assertEqual(log_events(lines, 22, 22.03), ({"W_abc": 22.01}, [22.02], [("XYZ", "16.00")]))
        with self.assertRaises(ValueError):
            log_events(lines[2:], 22, 22.03)

    def test_straight_guide(self):
        steps = [[0, -43300, -32500], [41000, -2300, -32500]]
        earlier = dict(predict_crossings(steps, legacy=True))
        load = dict(predict_crossings(steps))
        activate = dict(predict_crossings(steps, fraction=.4))
        self.assertAlmostEqual(load[-3], 433-117-43.45+3/2.44)
        self.assertAlmostEqual(load[-3]-earlier[-3], .55)
        self.assertTrue(0 < load[-2]-load[-3] < .1)
        self.assertTrue(8 < (activate[-3]-load[-3])/3 < 9)

    @patch("hitch_diagnosis.read_walk")
    @patch("hitch_diagnosis.hitch_window")
    def test_peak_and_later_events_are_separate(self, peak, read):
        peak.return_value = dict(pass_at_s=22.5, pass_ms=34, pass_rt_ms=20, pass_x=-15800,
                                 pass_gpu_ms=8, pass_wp_busy=1)
        rows = [dict(t=t, x=-15800, y=-32461, wp_busy=str(int(t == 122.5)), ms="8",
                     gc_count=int(t == 114), levels_added=0, levels_removed=0)
                for t in (100, 114, 122.5, 127)]
        read.return_value = (dict(command=[]), {}, rows, True, dict(route=11, start_m=208, cm_s=300))
        short = streaming_peak(Path("short"))
        self.assertEqual((short["gc_count"], short["levels_added"], short["later_additions"]), (0, 0, ""))
        rows.extend([dict(rows[0], t=131, levels_added=2), dict(rows[0], t=140)])
        long = streaming_peak(Path("long"))
        self.assertEqual((long["later_additions"], long["later_s"]), (2, "31.000"))

    @patch("hitch_diagnosis.read_walk")
    def test_gc_spacing_excludes_non_gc_frames(self, read):
        stub = dict(ms=7, gt_ms=2, rt_ms=1, gpu_ms=6, free_ram_mib=8000, local_mib=3600,
                    budget_mib=7200, over_mib=0)
        rows = [dict(stub, t=t, frame=i, gc_count=i%2, gc_ms=4*(i%2))
                for i, t in enumerate((10, 25, 28, 45))]
        read.return_value = ({}, {}, rows, True, dict(route=11))
        a, b = collections(Path("test"))
        self.assertEqual((a["interval_s"], b["interval_s"], b["time_s"]), ("", 20, 35))


if __name__ == "__main__":
    unittest.main()
