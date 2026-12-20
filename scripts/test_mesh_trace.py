import struct
import tempfile
import unittest
from pathlib import Path

from mesh_trace import boundaries, paced_windows, requests
from walk_assets import CLASS, tags, target_names


class WalkAssetTests(unittest.TestCase):
    def test_parse_static_mesh_tags(self):
        def string(text):
            return struct.pack("<i", len(text)+1) + text + b"\0"

        name = "W_" + "a"*22
        header = string(name.encode()) + string(CLASS[:-1])
        field = string(b"PhysicsSize") + string(b"162")
        buf = header + struct.pack("<i", 1) + field
        self.assertEqual(tags(buf, name), {"PhysicsSize": "162"})
        for data in (buf[:-1], buf+buf, buf[:-1]+b"x", header + struct.pack("<i", 2) + field*2):
            with self.assertRaises(ValueError):
                tags(data, name)

    def test_reject_divergent_capture_lists(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/"groups.csv"
            row = " ".join(f"W_{i:022x}" for i in range(14))
            path.write_text("meshes\n"+row+"\n"+row+"\n")
            self.assertEqual(len(target_names(path)), 14)
            path.write_text("meshes\n"+row+"\n"+row[:-1]+"e\n")
            with self.assertRaises(ValueError):
                target_names(path)


class TraceTests(unittest.TestCase):
    def test_request_spanning_tick_boundaries(self):
        item = dict(mesh="A", triangles=10, vertices=8, requested_s=1.003, completed_s=1.009)
        frames = [dict(t=t, ms=ms, rt_ms=1, gt_ms=2, gc_count=0) for t, ms in
                  [(1, 40), (1.007, 7), (1.018, 11), (1.038, 20)]]
        row, = paced_windows("run", [item], frames, 1)
        self.assertEqual((row["peak_ms"], row["observed_ms"], row["samples"]), (11, 6, 2))
        with self.assertRaises(ValueError):
            list(paced_windows("run", [dict(item, completed_s=2)], frames, 1))

    def test_separate_frame_stages(self):
        a = dict(submitted_s=1.001, render_s=1.005)
        b = dict(previous_end_s=1.003, begin_s=1.007, submitted_s=1.013, render_s=1.020)
        d = boundaries(dict(t=1), dict(t=1.012), b, a)
        self.assertEqual(d, dict(tail_ms=3, between_ms=4, head_ms=5, rt_lag_ms=4, rt_interval_ms=15))
        for row in (dict(b, begin_s=1.002), dict(b, render_s=-1), dict(b, previous_end_s=1.02)):
            with self.assertRaises(ValueError):
                boundaries(dict(t=1), dict(t=1.012), row, a)

    def test_residency_and_order(self):
        a = dict(mesh="A", mode="Paced", requested_s=15, completed_s=15.2,
                 vertices=200, triangles=100, present_mask=6)
        b = dict(a, mesh="B", requested_s=15.35, completed_s=15.43)
        d = requests([a, b], "Paced", 7, ["A", "B"])
        self.assertEqual((d["request_s"], d["completed_s"], d["slowest_request_ms"]), (8, 8.43, 200))
        for row in (dict(b, present_mask=7), dict(b, requested_s=15.1), dict(b, completed_s=26),
                    dict(b, triangles=0), dict(b, mesh="A"), dict(b, completed_s="nan")):
            with self.assertRaises(ValueError):
                requests([a, row], "Paced", 7, ["A", "B"])
        burst = [dict(r, mode="Burst", requested_s=15) for r in (a, b)]
        self.assertEqual(requests(burst, "Burst", 7, ["A", "B"])["vertices"], 400)

    def test_control_has_no_requests(self):
        a = dict(mesh="A", mode="Watch", requested_s=-1, completed_s=-1,
                 vertices=100, triangles=20, present_mask=4)
        self.assertEqual(requests([a], "Watch", 7, ["A"])["request_s"], "")
        with self.assertRaises(ValueError):
            requests([dict(a, requested_s=15)], "Watch", 7, ["A"])


if __name__ == "__main__":
    unittest.main()
