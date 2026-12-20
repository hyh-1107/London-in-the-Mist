import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from walk_index import cell
from report_pacing import check_events


class BudgetTests(unittest.TestCase):
    def test_grid_centres_and_swizzle(self):
        self.assertEqual([cell(x, 1) for x in range(-7, -3)], [(1, -3)]*2+[(1, -2)]*2)
        self.assertEqual(cell(-1, -1), (0, 0))
        self.assertEqual(cell(2, -2), (-1, 1))

    def test_event_lifetimes(self):
        def event(t, name, action):
            return dict(t=t, mesh=name, action=action, dropped=0, physics_size=123)
        seq = [event(1, "A", "request"), event(1.05, "A", "ready"), event(1.25, "B", "request"),
               event(1.27, "B", "cancel"), event(2.7, "A", "release")]
        summary = check_events(seq)
        self.assertEqual((summary["peak_held"], summary["cancels"], summary["held_at_finish"]), (2, 1, 0))
        for bad in (seq[:1]+seq[2:], seq[1:], seq+[seq[-1]], seq[:2]+[event(1.1, "B", "request")],
                    [dict(seq[0], dropped=1)], [dict(seq[0], physics_size=29*1024**2)]):
            with self.assertRaises(ValueError):
                check_events(bad)

    @unittest.skipUnless(shutil.which("c++"), "C++ compiler unavailable")
    def test_runtime_admission(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/"budget"
            include = Path(__file__).resolve().parents[1]/"Thames/Source/Thames"
            source = r"""
#include "ThamesWalkBudget.h"
#include <cassert>
int main(){
    using namespace ThamesWalkBudget;
    assert(Gap(245,0)==0);
    assert(Candidate(255,0,1,0,3)==10);
    assert(Candidate(255,0,-1,0,3)<0);
    assert(Candidate(255,0,1,0,0)<0);
    assert(Candidate(245,0,1,0,3)<0);
    assert(Candidate(265,0,1,0,3)<0);
    assert(Candidate(265,0,1,0,4)>0);
    assert(Candidate(270,0,1,0,12)<0);
    assert(Candidate(256,60,1,0,3)>0);
    assert(Candidate(256,68,1,0,3)>0);
    assert(OffCourse(260,0,-1,0,3));
    assert(OffCourse(274,0,0,1,3));
    assert(!OffCourse(260,0,0,1,3));
    assert(!OffCourse(260,0,-1,0,0));
    assert(!OffCourse(246,0,-1,0,3));
    assert(!OffCourse(260,0,1,0,3));
    assert(Interval(24)==0 && Interval(17)>Interval(14) && Interval(14)>Interval(9));
    assert(Admit(0,0,100,false));
    assert(!Admit(1,0,100,true));
    assert(!Admit(MaxHandles,0,1,false));
    assert(!Admit(1,MaxPhysicsBytes,1,false));
    assert(Admit(1,MaxPhysicsBytes-1,1,false));
}
"""
            subprocess.run(["c++", "-std=c++17", "-I", str(include), "-x", "c++", "-", "-o", str(path)],
                           input=source, text=True, check=True)
            subprocess.run([str(path)], check=True)


if __name__ == "__main__":
    unittest.main()
