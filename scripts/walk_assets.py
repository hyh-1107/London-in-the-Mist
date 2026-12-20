"""Read the narrow UE 5.8 asset-tag layout used by the 1.0 PlaneWalk W_ meshes."""
import argparse
import csv
import re
import struct
import sys
import zipfile
from pathlib import Path

MESH = re.compile(r"W_[0-9a-f]{22}")
CLASS = b"/Script/Engine.StaticMesh\0"


def tags(data, name):
    # This asset release stores ASCII FString key/value pairs immediately
    # after the asset name and class. Refuse other layouts instead of guessing.
    marker = name.encode("ascii") + b"\0" + struct.pack("<i", len(CLASS)) + CLASS
    if data.count(marker) != 1:
        raise ValueError(f"Missing or ambiguous registry entry for {name}")
    pos = data.index(marker) + len(marker)

    def integer():
        nonlocal pos
        if pos+4 > len(data):
            raise ValueError("Incomplete size")
        value, = struct.unpack_from("<i", data, pos)
        pos += 4
        return value

    def string():
        nonlocal pos
        n = integer()
        if not 1 <= n <= 1024 or pos+n > len(data) or data[pos+n-1] or 0 in data[pos:pos+n-1]:
            raise ValueError("Invalid asset tag string")
        pos += n
        return data[pos-n:pos-1].decode("ascii")

    count = integer()
    if not 1 <= count <= 128:
        raise ValueError("Invalid tag count")
    result = {string(): string() for _ in range(count)}
    if len(result) != count:
        raise ValueError("Duplicate asset tag")
    return result


def target_names(table):
    with table.open(encoding="utf-8-sig", newline="") as stream:
        groups = [sorted(row["meshes"].split()) for row in csv.DictReader(stream)]
    if not groups or any(g != groups[0] for g in groups) or len(groups[0]) != 14 or len(set(groups[0])) != 14:
        raise ValueError("Expected the same 14 mesh names in every run")
    if not all(MESH.fullmatch(n) for n in groups[0]):
        raise ValueError("Invalid walk mesh name")
    return groups[0]


def inventory(archive):
    assets = {}
    with zipfile.ZipFile(archive) as package:
        for info in package.infolist():
            key = Path(info.filename).stem
            if not MESH.fullmatch(key):
                continue
            if info.filename != f"Thames/Content/Thames/Mesh/{key[2:4]}/{key}.uasset" or key in assets:
                raise ValueError(f"Unexpected entry {info.filename}")
            with package.open(info) as fp:
                props = tags(fp.read(8192), key)
            if (props["CollisionComplexity"] != "CTF_UseComplexAsSimple" or props["CollisionPrims"] != "0"
                    or props["SectionsWithCollision"] != "1" or props["NaniteEnabled"] != "False"):
                raise ValueError(f"Unexpected geometry profile for {key}")
            tri, vert, physics = (int(props[k]) for k in ("Triangles", "Vertices", "PhysicsSize"))
            if min(tri, vert, physics) <= 0:
                raise ValueError(f"Empty mesh {key}")
            assets[key] = dict(mesh=key, triangles=tri, vertices=vert, physics_size=physics,
                               source_bytes=info.file_size, approx_cm=props["ApproxSize"])
    if not assets:
        raise ValueError("No PlaneWalk collision assets")
    return assets


def actors(archive, names):
    matches = {}
    with zipfile.ZipFile(archive) as package:
        for info in package.infolist():
            if "/__ExternalActors__/Thames/Maps/PlaneWalk/" not in info.filename:
                continue
            data = package.read(info)
            if b"Pedestrian\0" not in data or b"ECollisionEnabled::QueryOnly\0" not in data:
                continue
            for key in set(re.findall(rb"/Game/Thames/Mesh/\w+/(W_\w+)\x00", data)):
                name = key.decode("ascii")
                if name in names:
                    actor = re.search(rb"PersistentLevel\.(\w+)\x00", data)
                    if name in matches or not actor:
                        raise ValueError(f"Ambiguous actor for {name}")
                    matches[name] = actor[1].decode("ascii")
    if set(matches) != set(names):
        raise ValueError("Missing walk actors")
    return matches


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("meshes", type=Path)
    parser.add_argument("scene", type=Path)
    parser.add_argument("--table", type=Path, default=Path("docs/benchmarks/hitch-editor.csv"))
    args = parser.parse_args()
    targets = target_names(args.table)
    all_assets = inventory(args.meshes)
    owners = actors(args.scene, targets)
    rows = [dict(**all_assets[k], actor=owners[k]) for k in targets]
    for label, group in (("targets", rows), ("archive", list(all_assets.values()))):
        print(label, len(group), {key: sum(row[key] for row in group)
              for key in ("triangles", "vertices", "physics_size", "source_bytes")}, file=sys.stderr)
    writer = csv.DictWriter(sys.stdout, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
