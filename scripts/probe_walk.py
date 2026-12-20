"""Align UE 5.8 level-state changes and measured frames on the PlaneWalk Route 11 probe."""
import argparse
import csv
import json
import math
import sys
from collections import Counter
from pathlib import Path

from hitch_diagnosis import cell_filename
from walk_frames import read_walk, summarize


# ELevelStreamingState in Engine/LevelStreaming.h (UE 5.8).
LOADING, LOADED, VISIBLE = 3, 4, 6


def cell_intervals(events, origin):
    names = {cell_filename(1, -3): "south", cell_filename(1, -2): "north"}
    cells = {label: {} for label in names.values()}
    last = -math.inf
    for row in events:
        t = float(row["t"]) - origin
        if not math.isfinite(t) or t < last or int(row["dropped"]):
            raise ValueError("Unordered or truncated cell log")
        last = t
        package = row["package"].rsplit("/", 1)[-1]
        if package not in names:
            continue
        stage = int(row["to_state"])
        record = cells[names[package]]
        if stage == LOADING:
            if record:
                raise ValueError(f"Repeated load of {package}")
            record["load"] = t
        elif stage == LOADED and int(row["from_state"]) == LOADING:
            record["ready"] = t
        elif stage == VISIBLE:
            record.setdefault("visible", t)
    for key, rec in cells.items():
        if not {"load", "ready"} <= rec.keys() or not 0 <= rec["load"] <= rec["ready"] <= rec.get("visible", math.inf):
            raise ValueError(f"Missing or invalid {key} cell interval: {rec}")
    return cells


def first_collection(rows):
    # Pre/post can span multiple game frames when incremental reachability is on.
    # Time is sampled at Tick, so include the completion frame and any intervals
    # in the preceding wall-time window. These are not exclusive GC CPU timings.
    data = dict(first_gc_wall_ms="", first_gc_end_ms="", first_gc_window_ms="",
                first_gc_peak_gt_ms="", first_gc_samples="")
    for i, row in enumerate(rows):
        if int(row["gc_count"]) == 0:
            continue
        if int(row["gc_count"]) != 1:
            raise ValueError("Merged GC samples")
        start = float(row["t"]) - float(row["gc_ms"])/1000
        window = [r for r in rows[:i+1] if float(r["t"]) > start]
        if not window:
            raise ValueError("Missing GC duration")
        data.update(first_gc_wall_ms=row["gc_ms"], first_gc_end_ms=row["ms"],
                    first_gc_window_ms=max(float(r["ms"]) for r in window),
                    first_gc_peak_gt_ms=max(float(r["gt_ms"]) for r in window),
                    first_gc_samples=len(window))
        break
    return data


def retry_counts(events):
    retries = Counter()
    for event in events:
        if (int(event["from_state"]), int(event["to_state"])) == (LOADED, LOADING):
            retries[event["package"].rsplit("/", 1)[-1]] += 1
    result = {"recorded_retries": sum(retries.values())}
    for grid, x, y in (("Urban", -1, -1), ("Urban", -2, -1), ("Urban", -1, 0), ("Pedestrian", -1, -1)):
        result[f"{grid}_X{x}_Y{y}"] = retries.pop(cell_filename(x, y, grid), 0)
    result["other_retries"] = sum(retries.values())
    return result


def gc_check(folder):
    # Keep truncated event logs out of timing comparisons. Only count the
    # recorded prefix, including events before the walk starts.
    launch, end, rows, _, profile = read_walk(folder)
    if profile["route"] != 11 or "-THCellEvents" not in launch["command"] or end["walk_probe_m"]:
        raise ValueError("Expected instrumented Route 11 without extra sources")
    with (folder / "frames.csv").open(encoding="utf-8-sig", newline="") as fp:
        frames = list(csv.DictReader(fp))
    with (folder / "cells.csv").open(encoding="utf-8-sig", newline="") as fp:
        events = list(csv.DictReader(fp))
    if not events or len({e["dropped"] for e in events}) != 1 or int(events[0]["dropped"]) < 0:
        raise ValueError("Missing or inconsistent truncation count")
    return dict(run=folder.name, sha256=launch.get("sha256", ""), incremental_gc=end["incremental_gc"],
                parallel_gc=end["parallel_gc"], elapsed_s=end["elapsed"], walk_start_s=rows[0]["t"],
                walk_frames=len(rows), busy_frames=sum(int(r["wp_busy"]) for r in rows),
                gc_all_phases=sum(int(r["gc_count"]) for r in frames),
                recorded=len(events), dropped=events[0]["dropped"], last_recorded_s=events[-1]["t"],
                **retry_counts(events))


def probe(folder):
    launch, end, rows, _, profile = read_walk(folder)
    if profile["route"] != 11 or profile["cm_s"] != 300 or "-THCellEvents" not in launch["command"]:
        raise ValueError("Expected instrumented Route 11 at 3 m/s")
    radius = int(next((s.split("=")[1] for s in launch["command"] if s.startswith("-THWalkProbe=")), "0"))
    if radius not in (0, 16, 181) or radius != end["walk_probe_m"] or "-THLegacyStreaming" in launch["command"]:
        raise ValueError("Probe configuration mismatch")
    origin = float(rows[0]["t"])
    with (folder / "cells.csv").open(encoding="utf-8-sig", newline="") as fp:
        cells = cell_intervals(csv.DictReader(fp), origin)
    stop = max(r["ready"] for r in cells.values())
    if stop > float(rows[-1]["t"]) - origin:
        raise ValueError("Load extends beyond measurement")
    d = summarize(folder)
    data = dict(run=folder.name, sha256=d["sha256"], start_m=profile["start_m"],
                metres=profile["metres"], radius_m=radius, incremental_gc=end["incremental_gc"])
    for label, record in cells.items():
        for key in ("load", "ready", "visible"):
            data[f"{label}_{key}_s"] = round(record[key], 4) if key in record else ""
    data["gap_ms"] = round(1000*abs(cells["north"]["load"]-cells["south"]["load"]), 2)
    data["overlap_ms"] = round(1000*max(0, min(r["ready"] for r in cells.values()) -
                                        max(r["load"] for r in cells.values())), 2)
    # Include a frame that spans a callback even when it ends after the event.
    def peak_in(a, b):
        return max((row for i, row in enumerate(rows) if float(row["t"])-origin >= a and
                    (i == 0 or float(rows[i-1]["t"])-origin <= b)), key=lambda r: float(r["ms"]))
    peaks = []
    for label, rec in cells.items():
        candidate = peak_in(rec["load"], rec["ready"])
        peaks.append(candidate)
        data[label+"_peak_ms"] = candidate["ms"]
        data[label+"_visible_ms"] = (peak_in(rec["visible"], rec["visible"])["ms"]
                                    if "visible" in rec and rec["visible"] <= float(rows[-1]["t"])-origin else "")
    # The gap between non-overlapping loads may contain unrelated work.
    peak = max(peaks, key=lambda r: float(r["ms"]))
    data["load_peak_s"] = round(float(peak["t"])-origin, 4)
    for key in ("ms", "gt_ms", "rt_ms", "gpu_ms", "gc_count", "levels_added"):
        data["load_"+key] = peak[key]
    # A fixed distance window catches work moved outside the original 21–24 s.
    lo, hi = [(dist-profile["start_m"])/3 for dist in (262, 283)]
    if lo < 0 or hi > float(rows[-1]["t"])-origin:
        raise ValueError("Walk must cover 262–283 m")
    fixed = peak_in(lo, hi)
    data["window_peak_ms"] = fixed["ms"]
    data["window_peak_s"] = round(float(fixed["t"])-origin, 4)
    for key in ("frames", "fps", "p99_ms", "max_ms", "gt16_67", "gt33_33", "gt50", "gt100",
                "max_ram_mib", "max_local_mib", "max_over_mib", "sum_gc_count", "max_gc_ms"):
        data[key] = d[key]
    data.update(first_collection(rows))
    usage = folder / "usage.json"
    data["peak_cpu_pct"] = data["cap_adjustments"] = ""
    if usage.exists() and "cpu_cap" in launch:
        samples = json.loads(usage.read_text())
        data["peak_cpu_pct"] = max(sample[1] for sample in samples)
        data["cap_adjustments"] = sum(sample[2] != launch["cpu_cap"] for sample in samples)
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--gc-check", action="store_true", help="Count reloads even on truncated logs")
    args = parser.parse_args()
    results = [(gc_check if args.gc_check else probe)(p) for p in args.folders]
    writer = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)
