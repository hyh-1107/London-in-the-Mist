"""Read the saved Bayswater scene in background Blender, without saving any scene edits."""
import hashlib
import json
from pathlib import Path
import sys

import bpy


def export():
    source = Path(bpy.data.filepath)
    objects, surfaces = [], {}
    for ob in bpy.context.scene.objects:
        if ob.type != "MESH" or ob.hide_render:
            continue
        name = ob.name
        key = name.rsplit(".", 1)[0]
        loc, a, scale = list(ob.location), ob.rotation_euler.z, list(ob.scale)
        bounds = [list(ob.bound_box[i]) for i in (0, 6)]
        objects.append([name, loc, a, scale, *bounds])
        if key in ("Arcade • iron and glass", "Serpentine • masonry"):
            mat = "road" if key.startswith("Serpentine") else "tilefloor"
            surfaces[key] = [[list(ob.data.vertices[i].co) for i in f.vertices]
                             for f in ob.data.polygons if ob.data.materials[f.material_index].name == mat]
    out = dict(blend=hashlib.sha256(source.read_bytes()).hexdigest(), objects=sorted(objects), surfaces=surfaces)
    with Path(sys.argv[-1]).open("x") as f:
        json.dump(out, f, ensure_ascii=False, allow_nan=False)
    print(len(objects), {k: len(v) for k, v in surfaces.items()})


if __name__ == "__main__":
    export()
