"""Cross-check Route 11 mesh waits, level transitions and GC in independent captures."""
import argparse
import bisect
import csv
import datetime as dt
import hashlib
import json
import math
import re
import struct
import sys
import zipfile
from pathlib import Path

from bench1080 import summarize
from walk_frames import hitch_window, read_walk


def cell_filename(x, y, grid="Pedestrian"):
    # UE 5.8 CreateRuntimeCell serializes the ASCII FString including its terminator.
    raw = f"PlaneWalk_{grid}_L0_X{x}_Y{y}\0".encode("ascii")
    digest = hashlib.md5(struct.pack("<i", len(raw)) + raw, usedforsecurity=False).digest()
    guid = int.from_bytes(struct.pack(">4I", *struct.unpack("<4I", digest)), "big")
    name = ""
    for _ in range(25):
        guid, digit = divmod(guid, 36)
        name = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[digit] + name
    return name


def log_events(lines, start_s, end_s):
    origin = None
    meshes, progress, additions = {}, [], []
    for line in lines:
        if not any(k in line for k in ("THAMES_START ", "Waiting on static mesh ",
                                       "Waiting for static meshes to be ready", "AddToWorld: updating")):
            continue
        timestamp = dt.datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f")
        if "THAMES_START " in line:
            if origin is not None:
                raise ValueError("Ambiguous start marker")
            origin = timestamp
            continue
        if origin is None:
            continue
        t = (timestamp - origin).total_seconds()
        # Log dates have millisecond precision. Use one millisecond of slack.
        if not start_s - .001 <= t <= end_s + .001:
            continue
        match = re.search(r"Waiting on static mesh StaticMesh /Game/Thames/Mesh/\w+/(\w+)\.", line)
        if match:
            meshes.setdefault(match[1], t)
        elif "Waiting for static meshes to be ready" in line:
            progress.append(t)
        elif "AddToWorld: updating" in line:
            match = re.search(r"PlaneWalk/(\w+) took \(less than\) ([\d.]+) ms", line)
            if match:
                additions.append(match.groups())
    if origin is None:
        raise ValueError("Missing start marker")
    return meshes, progress, additions


def predict_crossings(steps, legacy=False, fraction=1.0):
    """Steady 3 m/s guide approximation, not UE frame or scheduler timing."""
    distances = [step[0]/100 for step in steps]
    if not distances or distances[0] > 270 or distances[-1] <= 350:
        raise ValueError("Missing Route 11 waypoints")

    def sample(s):
        i = bisect.bisect_right(distances, s)
        u = (s-distances[i-1])/(distances[i]-distances[i-1])
        return [(a + u*(b-a))/100 for a, b in zip(steps[i-1][1:3], steps[i][1:3])]

    # Match the 44 m horizon, speed scale, VInterpTo lag and Next/Ahead
    # interpolation in ThamesWalker. Grid size 128 m and radius 181 m in ForgeMap.
    ahead = 44 * (1 if legacy else .65 + (1.1-.65)*300/400) - 3/2.44
    for cell_y in (-3, -2):
        def gap(s):
            x, y = [a+fraction*(b-a) for a, b in zip(sample(s), sample(s+ahead))]
            return math.hypot(max(abs(x-128)-64, 0), max(abs(y-cell_y*128)-64, 0))-181

        lo, hi = 270, 305
        if not gap(lo) > 0 > gap(hi):
            raise ValueError("Route does not cross the expected cell edge")
        for _ in range(30):
            mid = (lo+hi)/2
            if gap(mid) > 0:
                lo = mid
            else:
                hi = mid
        yield cell_y, hi


def editor_peak(folder):
    result = summarize(folder)
    if result["runtime"] != "editor-game":
        raise ValueError("Expected an editor -game capture")
    frame = result["windows"]["s21_24"]["frame"]
    with (folder / "frames.csv").open(encoding="utf-8-sig", newline="") as fp:
        rows = [r for r in csv.DictReader(fp) if r["phase"] == "1"]
    peak = next(r for r in rows if int(r["frame"]) == frame)
    # THAMES_START precedes the first phase 1 interval. Other tables use its end.
    end = float(peak["t"]) - float(rows[0]["t"]) + float(rows[0]["ms"]) / 1000
    start = end - float(peak["ms"]) / 1000
    log = folder / "engine.log"
    if not log.exists():
        log = folder / (folder.name + ".log")
    with log.open(encoding="utf-8-sig", errors="replace") as fp:
        meshes, progress, adds = log_events(fp, start, end)
    first = min(meshes.values(), default=None)
    span = round(1000*(max(progress)-first), 2) if progress and first is not None else ""
    return dict(run=folder.name, frame=frame, begin_s=round(start, 4), end_s=round(end, 4),
                ms=peak["ms"], mesh_count=len(meshes), first_wait_s=first, progress_span_ms=span,
                add_cells=" ".join(k for k, _ in adds), add_upper_ms=" ".join(t for _, t in adds),
                matches_pedestrian_1_minus3=int(any(k == cell_filename(1, -3) for k, _ in adds)),
                meshes=" ".join(sorted(meshes)))


def check_assets(path, records):
    groups = [set(r["meshes"].split()) for r in records]
    shared = set.intersection(*groups)
    print(f"{len(shared)} shared / {len(set.union(*groups))} unique mesh references", file=sys.stderr)
    if not shared:
        return
    # Inspect the name table as a cross-check. Do not unpack or modify scene files.
    hits = {key: [] for key in shared}
    with zipfile.ZipFile(path) as scene:
        steps = json.loads(scene.read("Thames/Content/Survey/Survey.json"))["routes"][10]["waypoints"]
        for mode, legacy, fraction in (("Legacy", True, 1), ("Ahead", False, 1), ("Next", False, .4)):
            for y, s in predict_crossings(steps, legacy, fraction):
                print(mode, cell_filename(1, y), f"{s:.3f} m, from 208 m: {(s-208)/3:.3f} s, "
                      f"from 24 m: {(s-24)/3:.3f} s", file=sys.stderr)
        for entry in scene.namelist():
            if "/__ExternalActors__/Thames/Maps/PlaneWalk/" not in entry:
                continue
            raw = scene.read(entry)
            for key in set(re.findall(rb"/Game/Thames/Mesh/\w+/(\w+)\x00", raw)):
                name = key.decode("ascii")
                if name in shared:
                    actor = re.search(rb"PersistentLevel\.(\w+)\x00", raw)
                    if actor and b"Pedestrian\x00" in raw and b"ECollisionEnabled::QueryOnly\x00" in raw:
                        hits[name].append(actor[1].decode("ascii"))
    for name, actors in sorted(hits.items()):
        if len(actors) != 1:
            raise ValueError(f"Expected one Pedestrian QueryOnly match for {name}, got {actors}")
        print(name, actors[0], file=sys.stderr)


def streaming_peak(folder):
    launch, _, rows, _, profile = read_walk(folder)
    if profile["route"] != 11 or profile["cm_s"] != 300:
        raise ValueError("Expected a Route 11 walk at 300 cm/s")
    window = hitch_window(folder.name, rows)
    origin = float(rows[0]["t"])
    time = window["pass_at_s"]
    nearby = [r for r in rows if abs(float(r["t"]) - origin - time) <= .100]
    busy = [r for prev, r in zip(rows, rows[1:]) if prev["wp_busy"] == "0" and r["wp_busy"] == "1"
            and -16000 <= float(r["x"]) < -15700 and abs(float(r["y"])+32461) < 100]
    record = dict(run=folder.name, sha256=launch.get("sha256", ""), start_m=profile["start_m"],
                  legacy=int("-THLegacyStreaming" in launch["command"]),
                  busy_start_s=" ".join(f'{float(r["t"])-origin:.3f}' for r in busy),
                  pass_s=time, x=window["pass_x"], ms=window["pass_ms"], rt_ms=window["pass_rt_ms"],
                  gpu_ms=window["pass_gpu_ms"], wp_busy=window["pass_wp_busy"])
    for key in ("gc_count", "levels_added", "levels_removed"):
        record[key] = sum(int(r[key]) for r in nearby)
    # Count every addition 7–10 seconds later, even if the prediction is wrong.
    covered = float(rows[-1]["t"]) - origin >= time + 10
    later = [r for r in rows if 7 <= float(r["t"]) - origin - time <= 10 and int(r["levels_added"])]
    record["later_additions"] = sum(int(r["levels_added"]) for r in later) if covered else ""
    record["later_s"] = " ".join(f'{float(r["t"])-origin:.3f}' for r in later) if covered else ""
    record["later_ms"] = " ".join(r["ms"] for r in later) if covered else ""
    return record


def collections(folder):
    launch, _, rows, _, profile = read_walk(folder)
    events = [r for r in rows if int(r["gc_count"])]
    previous = None
    for i, row in enumerate(events, 1):
        t = float(row["t"])
        yield dict(run=folder.name, sha256=launch.get("sha256", ""), route=profile["route"],
                   ordinal=i, frame=row["frame"], time_s=round(t-float(rows[0]["t"]), 4),
                   interval_s=round(t-previous, 4) if previous is not None else "",
                   **{k: row[k] for k in ("gc_count", "gc_ms", "ms", "gt_ms", "rt_ms", "gpu_ms",
                                          "free_ram_mib", "local_mib", "budget_mib", "over_mib")})
        previous = t


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("editor", "streaming", "gc"))
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--scene", type=Path, help="Check shared editor mesh references in the Scene zip")
    opts = parser.parse_args()
    if opts.scene and opts.mode != "editor":
        parser.error("--scene requires editor mode")
    if opts.mode == "gc":
        records = [event for folder in opts.folders for event in collections(folder)]
    else:
        measure = editor_peak if opts.mode == "editor" else streaming_peak
        records = [measure(folder) for folder in opts.folders]
    if opts.scene:
        check_assets(opts.scene, records)
    if records:
        out = csv.DictWriter(sys.stdout, fieldnames=records[0], lineterminator="\n")
        out.writeheader()
        out.writerows(records)
