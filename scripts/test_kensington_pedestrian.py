import math
import unittest
from collections import Counter

from check_kensington_pedestrian import blocked, elevation, World
from kensington_pedestrian import Frame, area, buckets, dry, openings, shoreline, station


class PedestrianTests(unittest.TestCase):
    def test_rotated_box_and_boundary_index(self):
        rows = []
        Frame(rows,(-128,-128,4),math.pi/2).box("wall",0,0,-1,2,.1,2)
        wall, = rows
        self.assertTrue(blocked((-128,-127.1,4),wall))
        self.assertFalse(blocked((-127.7,-128,4),wall))
        self.assertFalse(blocked((-128,-128,1),wall))
        self.assertEqual(set(buckets(wall,128,.16)),{(-2,-2),(-1,-2),(-1,-1),(-2,-1)})

    def test_openings_are_direction_independent(self):
        f = Frame([])
        a,b = (9,-6),(10,13)
        spans = openings(a,b,f)
        self.assertEqual(spans,openings(b,a,f))
        self.assertEqual(len(spans),3)
        for x,y in spans:
            self.assertFalse(any(x[1]<entry<y[1] for entry in (0,8.1)))
        with self.assertRaises(ValueError):
            openings(a,(9,4),f)

    def test_dry_retains_bank_and_cancels_shared_water_edges(self):
        points = [[0,0,3],[1,0,3],[1,1,3],[0,1,3],[2,1,3]]
        mesh = dict(vertices=points,faces=[[0,1,2],[0,2,3],[1,4,2]],materials=["water","water","walk"])
        edges = Counter()
        land = dry(mesh,edges)
        self.assertEqual(area(mesh)-area(land),1)
        self.assertEqual(land["materials"],["walk"])
        walls = []
        shoreline(walls,edges,Frame([],anchor=(500,500,0)))
        self.assertEqual(len(walls),4)
        self.assertTrue(any(blocked((1,.5,3),o) for o in walls))
        self.assertFalse(any(blocked((.5,.5,3),o) for o in walls))

    def test_ramp_height_and_gap(self):
        self.assertAlmostEqual(elevation((1,.25),(0,0,5),(2,0,3),(2,2,3)),4)
        world = World()
        rows = []
        Frame(rows).deck("ramp",0,2,0,1,5,4)
        world.register(rows[0])
        self.assertFalse(world.route("descent",[(0,.5,5),(2,.5,4)])[1])
        self.assertTrue(world.route("gap",[(0,.5,5),(3,.5,4)])[1])
        Frame(rows).deck("old-ground",0,2,0,1,5.7)
        world.register(rows[1])
        self.assertTrue(world.route("uncut",[(0,.5,5),(2,.5,4)])[1])

    def test_island_and_deep_connections(self):
        paths = {"District west":{"points_m":[(0,0,7),(4.53,0,7)]},
                 "Circle east":{"points_m":[(0,8.1,7)]}}
        rows = []
        station(rows,dict(paths=paths))
        world = World()
        for row in rows:
            world.register(row)
        self.assertTrue(any(blocked((110,-24.2,-17.43),o) for o in world.query((110,-24.2))))
        self.assertTrue(any(blocked((50,5.22,-.21),o) for o in world.query((50,5.22))))
        self.assertFalse(world.route("ticket",[(18.9,.58,3.49),(22,.58,3.49)])[1])
        for y in (-17.59,-15.71):
            self.assertFalse(world.route("incline",[(31.91,y,3.49),(67.41,y,-17.43)])[1])


if __name__=="__main__":
    unittest.main()
