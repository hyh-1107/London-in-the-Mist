"""Build offline collision candidates from Kensington tiles. No game import."""
import argparse
import csv
import hashlib
import json
import math
import re
import sys
from pathlib import Path

AXES = "east,north,AOD metres"
HEADROOM = 5.0


def digest(data):
    return hashlib.sha256(data).hexdigest()


def write(path, obj):
    data = json.dumps(obj, ensure_ascii=False, allow_nan=False, separators=(",", ":")).encode()
    with path.open("xb") as stream:
        stream.write(data)
    return digest(data)


def grid(tile, size):
    match = re.fullmatch(r"SK_(-?\d+)_(-?\d+)", tile["tile"])
    if not match:
        raise ValueError("Unexpected tile name")
    x, y = map(int, match.groups())
    x0, y0, x1, y1 = tile["bounds"]
    if not (x*size <= x0 < x1 <= (x+1)*size and y*size <= y0 < y1 <= (y+1)*size):
        raise ValueError("Tile bounds mismatch")
    return x, y


def ceiling(heights, xy):
    # At the edge of the survey, adjacent terrain may be unknown.
    x, y = xy
    neighbours = [heights.get((i, j)) for i in range(x-1, x+2) for j in range(y-1, y+2)]
    return None if None in neighbours else max(neighbours) + HEADROOM


def validate(mesh, bounds, count):
    verts = mesh["vertices"]
    if len(mesh["faces"]) != count or len(mesh["materials"]) != count:
        raise ValueError("Face count mismatch")
    x0, y0, x1, y1 = bounds
    for x, y, z in verts:
        if not (x0-.001 <= x <= x1+.001 and y0-.001 <= y <= y1+.001 and math.isfinite(z)):
            raise ValueError("Invalid position")
    for face in mesh["faces"]:
        if len(face) not in (3, 4) or any(type(i) is not int or not 0 <= i < len(verts) for i in face):
            raise ValueError("Unexpected polygon or invalid index")
        if len({tuple(verts[i]) for i in face}) != len(face):
            raise ValueError("Face has coincident corners")


def upward(points):
    a, b, c = points
    return (b[0]-a[0])*(c[1]-a[1]) > (c[0]-a[0])*(b[1]-a[1])


def compact(mesh, limit=None, relief=False):
    # Work in the original axes. No snapping, decimation, hulls or cross-tile welds.
    positions, faces, materials, omitted = [], [], [], []
    indices = {}
    for n, (face, mat) in enumerate(zip(mesh["faces"], mesh["materials"])):
        points = [mesh["vertices"][i] for i in face]
        # The survey exporter tags the sampled roof skin as landmark and its walls as stone.
        cap = mat == "roof" and all(p[2] == points[0][2] for p in points)
        if (limit is not None and len(points) == 3 and (cap or (relief and mat == "landmark"))
                and upward(points) and min(p[2] for p in points) > limit):
            omitted.append(n)
            continue
        out = []
        for pt in points:
            key = tuple(pt)
            if key not in indices:
                indices[key] = len(positions)
                positions.append(pt)
            out.append(indices[key])
        faces.append(out)
        materials.append(mat)
    return dict(vertices=positions, faces=faces, materials=materials), omitted


def verify(source, proxy, limit, relief=False):
    if source["ground"] != proxy["ground"]:
        raise ValueError("Ground changed")
    original, result = source["buildings"], proxy["buildings"]
    validate(result, source["bounds"], len(result["faces"]))
    omitted = set(proxy["omitted_building_faces"])
    cursor = 0
    for n, face in enumerate(original["faces"]):
        points = [original["vertices"][i] for i in face]
        material = original["materials"][n]
        if n in omitted:
            zs = {pt[2] for pt in points}
            allowed = (material == "roof" and len(zs) == 1) or (relief and material == "landmark")
            if (limit is None or len(face) != 3 or not allowed or not upward(points) or min(zs) <= limit):
                raise ValueError("Removed protected surface")
            continue
        if (cursor >= len(result["faces"]) or result["materials"][cursor] != material or
                [result["vertices"][i] for i in result["faces"][cursor]] != points):
            raise ValueError("Retained face changed")
        cursor += 1
    if (cursor != len(result["faces"]) or cursor + len(omitted) != len(original["faces"]) or
            len(omitted) != len(proxy["omitted_building_faces"])):
        raise ValueError("Face accounting mismatch")


def triangles(mesh):
    return sum(len(f)-2 for f in mesh["faces"])


def build(source, out, street=False, relief=False):
    if relief and not street:
        raise ValueError("Relief filtering requires street mode")
    source, out = source.resolve(), out.resolve()
    if source == out or source in out.parents:
        raise ValueError("Output must be outside source")
    raw = (source/"manifest.json").read_bytes()
    meta = json.loads(raw)
    if meta["axes"] != AXES or meta["size"] != 128 or not meta["tiles"] or not meta["credit"]:
        raise ValueError("Unexpected survey layout")
    heights, fingerprints = {}, {}
    for tile in meta["tiles"]:
        xy = grid(tile, meta["size"])
        if xy in heights:
            raise ValueError("Repeated tile")
        name = tile["tile"]
        data = (source/(name+".json")).read_bytes()
        block = json.loads(data)
        if any(block[k] != tile[k] for k in ("tile", "bounds", "ue_center_cm")) or block["credit"] != meta["credit"]:
            raise ValueError("Tile metadata mismatch")
        for layer, count in (("ground", "ground_faces"), ("buildings", "building_faces")):
            validate(block[layer], tile["bounds"], tile[count])
        if not block["ground"]["faces"]:
            raise ValueError("Missing ground")
        x0, y0, x1, y1 = tile["bounds"]
        full = x1-x0 == y1-y0 == meta["size"]
        heights[xy] = max(p[2] for p in block["ground"]["vertices"]) if full else None
        fingerprints[name] = digest(data)

    out.mkdir()
    entries = []
    mode = "street-relief" if relief else ("street" if street else "exact")
    totals = dict(ground_vertices=0, ground_triangles=0, building_vertices=0, proxy_building_vertices=0,
                  building_triangles=0, proxy_building_triangles=0, changed_roof_tiles=0)
    for tile in meta["tiles"]:
        name = tile["tile"]
        data = (source/(name+".json")).read_bytes()
        if digest(data) != fingerprints[name]:
            raise ValueError("Input changed between passes")
        block = json.loads(data)
        limit = ceiling(heights, grid(tile, meta["size"])) if street else None
        buildings, removed = compact(block["buildings"], limit, relief)
        ground = block["ground"]
        proxy = dict(tile=name, bounds=tile["bounds"], ue_center_cm=tile["ue_center_cm"],
                     credit=meta["credit"], axes=AXES, mode=mode, source_sha256=fingerprints[name],
                     protected_through_m=limit, omitted_building_faces=removed, ground=ground, buildings=buildings)
        path = out/(name+".collision.json")
        sha = write(path, proxy)
        saved = path.read_bytes()
        if digest(saved) != sha:
            raise ValueError("Candidate digest mismatch")
        verify(block, json.loads(saved), limit, relief)
        stats = dict(ground_vertices=len(ground["vertices"]), ground_triangles=triangles(ground),
                     building_vertices=len(block["buildings"]["vertices"]),
                     proxy_building_vertices=len(buildings["vertices"]),
                     building_triangles=triangles(block["buildings"]), proxy_building_triangles=triangles(buildings),
                     changed_roof_tiles=int(bool(removed)))
        for k, v in stats.items():
            totals[k] += v
        entries.append(dict(tile=name, source_sha256=fingerprints[name], sha256=sha, **stats))

    if (source/"manifest.json").read_bytes() != raw:
        raise ValueError("Manifest changed")
    result = {k: meta[k] for k in ("credit", "source", "origin", "crs", "axes", "size", "custom_models")}
    result.update(mode=mode, source_manifest_sha256=digest(raw), tiles=entries, totals=totals,
                  street_headroom_m=HEADROOM if street else None)
    # The manifest is the completion marker. A partial directory must never be consumed.
    write(out/"collision-manifest.json", result)
    return result


def summary(result):
    entries = result["tiles"]
    row = dict(mode=result["mode"], source_manifest_sha256=result["source_manifest_sha256"],
               tiles=len(entries), **result["totals"])
    for key in ("building_triangles", "proxy_building_triangles"):
        counts = sorted(t[key]+t["ground_triangles"] for t in entries)
        row[key+"_with_ground_p95"] = counts[math.ceil(.95*len(counts))-1]
        row[key+"_with_ground_max"] = counts[-1]
    return row


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--out", type=Path, required=True, help="New directory outside the source")
    parser.add_argument("--street", action="store_true", help="Omit high flat ordinary roofs for street trials only")
    parser.add_argument("--relief", action="store_true", help="With --street, also omit elevated landmark roof faces")
    args = parser.parse_args()
    result = build(args.source, args.out, args.street, args.relief)
    row = summary(result)
    writer = csv.DictWriter(sys.stdout, fieldnames=row, lineterminator="\n")
    writer.writeheader()
    writer.writerow(row)
