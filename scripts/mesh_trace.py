"""Compare Route 11 walk mesh requests, frame boundaries and RT markers in Shipping."""
import argparse
import csv
import math
import sys
from pathlib import Path

from probe_walk import probe
from walk_assets import target_names
from walk_frames import read_walk


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def requests(items, mode, origin, names):
    if [r["mesh"] for r in items] != names or any(r["mode"] != mode for r in items):
        raise ValueError("Unexpected mesh list or mode")
    if mode not in ("Watch", "Burst", "Paced"):
        raise ValueError("Unknown mesh probe")
    expected = 4 if mode == "Watch" else 6
    if any(int(r["present_mask"]) != expected for r in items):
        raise ValueError("Unexpected residency at 5, 18 or 24.5 s")
    v, t = 0, 0
    for row in items:
        vertices, triangles = int(row["vertices"]), int(row["triangles"])
        if min(vertices, triangles) <= 0:
            raise ValueError("Missing LOD0 geometry")
        v += vertices
        t += triangles
    result = dict(vertices=v, triangles=t, request_s="", completed_s="", slowest_request_ms="")
    intervals = [(float(r["requested_s"]), float(r["completed_s"])) for r in items]
    if mode == "Watch":
        if any(pair != (-1, -1) for pair in intervals):
            raise ValueError("Unexpected intervention in Watch")
        return result
    if not all(7.9 <= a-origin <= b-origin < 18 for a, b in intervals):
        raise ValueError("Missing, invalid or late request")
    for (start, end), (next_start, _) in zip(intervals, intervals[1:]):
        if next_start < start or (mode == "Paced" and next_start < end):
            raise ValueError("Out-of-order or overlapping paced requests")
    result.update(request_s=round(intervals[0][0]-origin, 4),
                  completed_s=round(max(b for a, b in intervals)-origin, 4),
                  slowest_request_ms=round(1000*max(b-a for a, b in intervals), 3))
    return result


def boundaries(previous, current, stamp, prior_stamp):
    # The sampled interval ends at the pawn Tick. The RT executes a marker
    # submitted just after that Tick's timestamp. This is not GPU duration.
    t0, t1 = float(previous["t"]), float(current["t"])
    end, begin, submit, render = (float(stamp[k]) for k in
                                  ("previous_end_s", "begin_s", "submitted_s", "render_s"))
    prior_rt = float(prior_stamp["render_s"])
    prior_submit = float(prior_stamp["submitted_s"])
    if not (t0 <= prior_submit <= end <= begin <= t1 <= submit <= render and prior_submit <= prior_rt <= render):
        raise ValueError("Unordered frame or unavailable render marker")
    return dict(tail_ms=round(1000*(end-t0), 3), between_ms=round(1000*(begin-end), 3),
                head_ms=round(1000*(t1-begin), 3), rt_lag_ms=round(1000*(prior_rt-prior_submit), 3),
                rt_interval_ms=round(1000*(render-prior_rt), 3))


def paced_windows(run, items, frames, origin):
    # Include all Tick intervals intersecting the request, including the
    # completion poll. This is a wall-clock window, not an exclusive cost.
    for item in items:
        start, end = float(item["requested_s"]), float(item["completed_s"])
        samples = [r for prev, r in zip(frames, frames[1:])
                   if float(r["t"]) >= start and float(prev["t"]) <= end]
        if not samples or start < float(frames[0]["t"]) or end > float(frames[-1]["t"]):
            raise ValueError("Missing request interval")
        peak = max(samples, key=lambda r: float(r["ms"]))
        yield dict(run=run, mesh=item["mesh"], triangles=item["triangles"], vertices=item["vertices"],
                   start_s=round(start-origin, 5), observed_ms=round(1000*(end-start), 3),
                   samples=len(samples), peak_s=round(float(peak["t"])-origin, 5),
                   peak_ms=peak["ms"], peak_rt_ms=peak["rt_ms"], peak_gt_ms=peak["gt_ms"],
                   gc_count=sum(int(r["gc_count"]) for r in samples))


def trace(folder, names, details=None):
    launch, end, rows, _, profile = read_walk(folder)
    mode = next((arg.split("=", 1)[1] for arg in launch["command"] if arg.startswith("-THMeshProbe=")), "")
    if (profile != dict(route=11, start_m=208, metres=80, cm_s=300, turn_s=0) or end["walk_probe_m"] or
            end["incremental_gc"] or end["parallel_gc"] != 1 or "-THBack" in launch["command"]):
        raise ValueError("Expected the default Route 11 mesh test")
    summary = probe(folder)
    origin = float(rows[0]["t"])
    data = dict(run=folder.name, mode=mode, sha256=summary["sha256"])
    items = read_csv(folder/"meshes.csv")
    data.update(requests(items, mode, origin, names))
    if details is not None and mode == "Paced":
        details.extend(paced_windows(folder.name, items, rows, origin))
    stamps = {}
    by_frame = {r["frame"]: r for r in rows}
    for stamp in read_csv(folder/"markers.csv"):
        key = stamp["frame"]
        if (key in stamps or key not in by_frame or stamp["t"] != by_frame[key]["t"] or
                not all(math.isfinite(float(v)) for v in stamp.values()) or
                not float(stamp["t"]) <= float(stamp["submitted_s"]) <= float(stamp["render_s"])):
            raise ValueError("Invalid marker")
        stamps[key] = stamp
    for row in rows:
        if 6 <= float(row["t"])-origin <= 25 and row["frame"] not in stamps:
            raise ValueError("Missing frame marker")
    for prefix, lo, hi in (("early_", 7.9, 13.5), ("cell_", 21, 24)):
        i = max((j for j, r in enumerate(rows) if lo <= float(r["t"])-origin < hi),
                key=lambda j: float(rows[j]["ms"]))
        peak = rows[i]
        data[prefix+"s"] = round(float(peak["t"])-origin, 4)
        for field in ("ms", "gt_ms", "rt_ms", "gpu_ms", "gc_count", "levels_added"):
            data[prefix+field] = peak[field]
        parts = boundaries(rows[i-1], peak, stamps[peak["frame"]], stamps[rows[i-1]["frame"]])
        data.update({prefix+k: v for k, v in parts.items()})
    # Use the first recorded frame at each fixed time. Memory counters
    # refresh every ~311 ms, so these deltas cannot resolve individual frames.
    for prefix, a, b in (("preload", 7, 13.5), ("crossing", 22, 23.5), ("total", 7, 23.5)):
        first, last = (next(r for r in rows if float(r["t"])-origin >= t) for t in (a, b))
        for field in ("ram_mib", "local_mib", "commit_mib"):
            data[f"{prefix}_{field}"] = round(float(last[field])-float(first[field]), 2)
    for key in ("south_load_s", "north_load_s", "south_ready_s", "north_ready_s", "overlap_ms", "load_ms",
                "frames", "fps", "p99_ms", "max_ms", "gt16_67", "gt33_33", "gt50", "gt100",
                "max_ram_mib", "max_local_mib", "max_over_mib", "max_gc_ms", "peak_cpu_pct", "cap_adjustments"):
        data[key] = summary[key]
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--per-mesh", action="store_true", help="Show individual Paced request windows")
    parser.add_argument("--table", type=Path, default=Path("docs/benchmarks/hitch-editor.csv"))
    args = parser.parse_args()
    names = target_names(args.table)
    details = [] if args.per_mesh else None
    results = [trace(p, names, details) for p in args.folders]
    if len({r["sha256"] for r in results}) != 1:
        raise ValueError("Mismatched binaries")
    if args.per_mesh:
        if not details:
            parser.error("Expected at least one Paced run")
        results = details
    writer = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)
