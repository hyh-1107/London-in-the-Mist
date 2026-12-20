import unittest

from gc_phases import collections, interval


class CollectionTests(unittest.TestCase):
    def events(self, *events):
        return [dict(event=event, t=i*.001, dropped=0) for i, event in enumerate(events)]

    def test_purge_across_frames(self):
        a, b = collections(self.events("purge", "complete", "pre", "start", "reach", "post",
                                       "destroy_begin", "destroy_end", "purge", "complete", "pre", "start"))
        self.assertEqual(interval(a, "pre", "post"), 3)
        self.assertEqual(interval(a, "pre", "complete"), 7)
        self.assertEqual(a["slices"], [1])
        self.assertEqual(interval(b, "pre", "post"), "")

    def test_full_purge_before_post(self):
        a, = collections(self.events("pre", "start", "reach", "destroy_begin", "destroy_end",
                                     "purge", "post", "complete"))
        self.assertLess(interval(a, "pre", "purge"), interval(a, "pre", "post"))

    def test_multiple_purge_slices(self):
        a, = collections(self.events("pre", "post", "destroy_begin", "destroy_end",
                                     "destroy_begin", "destroy_end", "purge", "complete"))
        self.assertEqual(a["slices"], [1, 1])
        for seq in (("destroy_begin", "destroy_begin"), ("destroy_end",), ("destroy_begin", "complete")):
            with self.assertRaises(ValueError):
                list(collections(self.events("pre", *seq)))

    def test_reject_invalid_events(self):
        events = self.events("pre", "start", "post")
        for rows in [self.events("pre", "pre"), self.events("pre", "post", "post"),
                     list(reversed(events)), [dict(events[0], dropped=5)]]:
            with self.assertRaises(ValueError):
                list(collections(rows))


if __name__ == "__main__":
    unittest.main()
