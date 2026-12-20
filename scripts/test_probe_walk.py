import unittest

from hitch_diagnosis import cell_filename
from model_walk_probe import cells, coverage
from probe_walk import cell_intervals, first_collection, retry_counts


def change(t, y, start, end):
    return dict(t=t, package="/Game/Maps/PlaneWalk/" + cell_filename(1, y),
                from_state=start, to_state=end, dropped=0)


class CellIntervalTests(unittest.TestCase):
    def setUp(self):
        self.events = [change(25, -3, 1, 3), change(25.25, -2, 1, 3),
                       change(25.50, -3, 3, 4), change(25.75, -2, 3, 4)]

    def test_overlap_and_visibility(self):
        self.events.append(change(33, -3, 5, 6))
        cells = cell_intervals(self.events, 5)
        self.assertEqual(cells["south"], dict(load=20, ready=20.5, visible=28))
        self.assertEqual(cells["north"], dict(load=20.25, ready=20.75))

    def test_partial_capture_or_repeat(self):
        for seq in (self.events[:-1], self.events[1:], self.events+[change(30, -3, 1, 3)],
                    self.events[::-1], self.events+[change(20, -1, 1, 3)]):
            with self.assertRaises(ValueError):
                cell_intervals(seq, 5)

    def test_ignore_other_levels_and_hiding(self):
        seq = self.events + [change(29, -3, 7, 4), change(30, -4, 1, 3)]
        self.assertEqual(cell_intervals(seq, 5), cell_intervals(self.events, 5))

    def test_missing_or_invalid_samples(self):
        for update in (dict(dropped=1), dict(t="NaN"), dict(from_state=7)):
            seq = self.events[:-1] + [dict(self.events[-1], **update)]
            with self.assertRaises(ValueError):
                cell_intervals(seq, 5)

    def test_gc_spanning_multiple_intervals(self):
        rows = [dict(t=t, ms=ms, gt_ms=gt, gc_ms=0, gc_count=0) for t, ms, gt in
                [(1, 31, 22), (1.012, 12, 8), (1.021, 9, 4), (1.031, 10, 2)]]
        self.assertEqual(first_collection(rows)["first_gc_samples"], "")
        rows[2].update(gc_ms=17, gc_count=1)
        d = first_collection(rows)
        self.assertEqual((d["first_gc_samples"], d["first_gc_end_ms"], d["first_gc_window_ms"],
                          d["first_gc_peak_gt_ms"]), (2, 9, 12, 8))
        rows[2]["gc_count"] = 2
        with self.assertRaises(ValueError):
            first_collection(rows)

    def test_grid_corner_intersection(self):
        self.assertIn((1, -3), cells((-117, -325), 181))
        self.assertNotIn((1, -2), cells((-117, -325), 181))
        self.assertIn((1, -2), cells((-116.9, -325), 181))

    def test_retries_by_grid(self):
        urban = dict(change(5, -1, 4, 3), package="/Game/8335DXQPDOQBAW3YQE50LLFM7")
        pedestrian = dict(urban, package="/Game/BWGMPQAIKEBJA3GTLD70WE1ZD")
        counts = retry_counts([urban, pedestrian, pedestrian, change(6, -2, 4, 3), change(7, -2, 3, 4)])
        self.assertEqual((counts["recorded_retries"], counts["Urban_X-2_Y-1"],
                          counts["Pedestrian_X-1_Y-1"], counts["other_retries"]), (4, 1, 2, 1))

    def test_prefetch_expiry_and_censored_contacts(self):
        seq = [{0: set(), 16: set(), 181: set()}]
        for i in range(7):
            base = {1} if i >= 2 else set()
            seq.append({0: base, 16: {1}, 181: {1, 2, 3} if i == 6 else {1, 2}})
        base, narrow, broad = coverage(seq, 1)
        self.assertEqual((base["entries"], narrow["early"], narrow["extra_cell_seconds"]), (1, 1, 2))
        self.assertEqual((broad["early"], broad["missed_5s"], broad["censored"]), (3, 1, 1))


if __name__ == "__main__":
    unittest.main()
