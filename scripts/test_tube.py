"""Run the actual Tube hit tests on the host, without UE or the optional district."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("c++"), "C++ compiler unavailable")
class TubeTests(unittest.TestCase):
    def test_stops(self):
        source = r"""
#include "ThamesTube.h"
#include <cassert>
using namespace ThamesTube;
int main()
{
    const FStop& gate=Westminster;
    const FStop& island=SouthKensington;
    assert(Destination(gate.X,gate.Y,gate.Z)==&island);
    assert(Destination(island.X,island.Y,island.Z)==&gate);
    assert(Destination(-117426.928,-358821.859,-21.)==&gate); // eastbound
    assert(Destination(-117639.312,-361205.544,-21.)==&gate); // approach from stairs
    assert(!Destination(island.X,island.Y,700.)); // pavement
    assert(!Destination(island.X,island.Y,349.)); // ticket hall
    assert(!Destination(-120073.445,-356111.018,-1743.)); // Piccadilly
    assert(!Destination(island.X-400.,island.Y,-21.)); // track
    assert(!Destination(island.X,island.Y+5500.,-21.)); // beyond platform
    assert(Destination(gate.X+195.,gate.Y+560.,gate.Z+14.)==&island);
    assert(!Destination(gate.X+300.,gate.Y,gate.Z)); // behind gates
    assert(!Destination(gate.X-200.,gate.Y,gate.Z)); // arcade
    assert(!Destination(-31392.53,-26867.19,672.84)); // shop
    assert(!Destination(gate.X,gate.Y,gate.Z+100.));
}
"""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp)/"tube"
            subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                            "-I", ROOT/"Thames/Source/Thames", "-x", "c++", "-",
                            "-o", binary], input=source, text=True, check=True)
            subprocess.run([binary], check=True)

    def test_platform_matches_export(self):
        file = ROOT/"build/kensington/district.json"
        if not file.exists():
            self.skipTest("optional Kensington export unavailable")
        guides = {g["name"]: g["points"] for g in json.loads(file.read_text())["guides"]}
        self.assertEqual(guides["District West"][-1], [-118014.582,-358842.022,-21.])
        self.assertEqual(guides["Circle East"][-1], [-117426.928,-358821.859,-21.])


if __name__ == "__main__":
    unittest.main()
