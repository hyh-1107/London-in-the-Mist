import json
import tempfile
import unittest
from pathlib import Path

from kensington_collision import AXES, build, ceiling, compact, grid, validate, verify


def mesh(*polygons):
    vertices, faces, materials = [], [], []
    for mat, pts in polygons:
        faces.append(list(range(len(vertices), len(vertices) + len(pts))))
        vertices.extend(pts)
        materials.append(mat)
    return dict(vertices=vertices, faces=faces, materials=materials)


def roof(z):
    return [[0, 0, z], [1, 0, z], [1, 1, z]]


class CollisionTests(unittest.TestCase):
    def test_walls_and_openings(self):
        def wall(a, b):
            return [[a, 0, 0], [b, 0, 0], [b, 0, 10], [a, 0, 10]]
        original = mesh(("wall", wall(0, 1)), ("wall", wall(1, 2)), ("wall", wall(2.001, 3)))
        result, removed = compact(original, 5)
        self.assertEqual((len(result["vertices"]), removed), (10, []))
        source = dict(buildings=original, ground={}, bounds=[0, 0, 4, 4])
        proxy = dict(buildings=result, ground={}, omitted_building_faces=[])
        verify(source, proxy, 5)
        result["faces"][1].reverse()
        with self.assertRaises(ValueError):
            verify(source, proxy, 5)

    def test_only_high_flat_ordinary_caps(self):
        slope = roof(10)
        slope[1][2] += .001
        original = mesh(("roof", roof(5)), ("roof", roof(5.001)), ("landmark", roof(8)),
                        ("campus", roof(9)), ("roof", slope), ("stone", roof(11)))
        self.assertEqual(compact(original)[1], [])
        result, removed = compact(original, 5)
        self.assertEqual(removed, [1])
        source = dict(buildings=original, ground={}, bounds=[0, 0, 4, 4])
        proxy = dict(buildings=result, ground={}, omitted_building_faces=removed)
        verify(source, proxy, 5)
        with self.assertRaises(ValueError):
            verify(source, proxy, None)
        with self.assertRaises(ValueError):
            verify(source, dict(proxy, ground={"faces": []}), 5)

    def test_relief_requires_all_corners_above_street(self):
        slope = roof(10)
        slope[1][2] = 8
        low = roof(9)
        low[0][2] = 5
        original = mesh(("landmark", slope), ("landmark", low), ("landmark", slope[::-1]),
                        ("stone", slope), ("roof", roof(8)[::-1]),
                        ("landmark", [[0, 0, 6], [0, 0, 9], [1, 0, 9]]))
        self.assertEqual(compact(original, 5)[1], [])
        self.assertEqual(compact(original, 5, True)[1], [0])
        with self.assertRaises(ValueError):
            build(Path("unused"), Path("unused2"), relief=True)

    def test_neighbour_elevation_and_partial_boundaries(self):
        heights = {(x, y): 8 for x in range(3) for y in range(3)}
        heights[0, 0] = 20
        self.assertEqual(ceiling(heights, (1, 1)), 25)
        self.assertIsNone(ceiling(heights, (0, 0)))
        heights[2, 2] = None
        self.assertIsNone(ceiling(heights, (1, 1)))
        self.assertEqual(grid(dict(tile="SK_-17_-1", bounds=[-2176, -128, -2150, 0]), 128), (-17, -1))

    def test_bad_inputs(self):
        for name in ("../SK_0_0", "SK_0_1"):
            with self.assertRaises(ValueError):
                grid(dict(tile=name, bounds=[0, 0, 128, 128]), 128)
        for bad in (-1, 3, 0):
            data = mesh(("wall", roof(1)))
            data["faces"][0][2] = bad
            with self.assertRaises(ValueError):
                validate(data, [0, 0, 128, 128], 1)

    def test_no_source_edits_or_overwrites(self):
        with tempfile.TemporaryDirectory() as root:
            source, out = Path(root)/"source", Path(root)/"candidate"
            source.mkdir()
            tile = dict(tile="SK_0_0", bounds=[0, 0, 128, 128], ue_center_cm=[6400, 6400, 0],
                        ground_faces=1, building_faces=1)
            manifest = dict(tiles=[tile], credit="test", size=128, axes=AXES, origin=[0, 0], crs="test",
                            source={}, custom_models=[])
            (source/"manifest.json").write_text(json.dumps(manifest))
            block = dict(tile, credit="test", ground=mesh(("road", roof(0))), buildings=mesh(("roof", roof(10))))
            (source/"SK_0_0.json").write_text(json.dumps(block))
            before = {p: p.read_bytes() for p in source.iterdir()}
            for path in (source, source/"subdir"):
                with self.assertRaises(ValueError):
                    build(source, path)
            result = build(source, out, True)
            self.assertEqual(result["totals"]["changed_roof_tiles"], 0)
            with self.assertRaises(FileExistsError):
                build(source, out)
            self.assertEqual(before, {p: p.read_bytes() for p in source.iterdir()})


if __name__ == "__main__":
    unittest.main()
