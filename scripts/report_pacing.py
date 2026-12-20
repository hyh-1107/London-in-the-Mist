"""Verify bounded walk prefetch and compare matched 1080p Shipping captures."""
import argparse
import csv
import json
import math
import sys
from pathlib import Path

from probe_walk import cell_intervals
from walk_frames import read_walk, summarize


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def check_events(events):
    slots, pending, starts, ready, released, cancelled = {}, None, [], [], 0, 0
    peak, largest, last = 0, 0, 0.
    for event in events:
        t = float(event["t"])
        name, cost, action = event["mesh"], int(event["physics_size"]), event["action"]
        if not math.isfinite(t) or t < last or int(event["dropped"]) or cost <= 0:
            raise ValueError("Invalid or truncated pacing record")
        last = t
        if action == "request":
            if pending or name in slots or (starts and t-starts[-1] < .23999):
                raise ValueError("Overlapping, repeated or burst requests")
            starts.append(t)
            slots[name] = cost
            pending = name
            largest = max(largest, sum(slots.values()))
            peak = max(peak, len(slots))
            if largest > 28*1024**2 or peak > 12:
                raise ValueError("Speculative budget exceeded")
        elif slots.get(name) != cost:
            raise ValueError("No matching prefetch")
        elif action == "ready" and pending == name:
            ready.append(t)
            pending = None
        elif action == "release" and pending != name:
            released += 1
            slots.pop(name)
        elif action == "cancel" and pending == name:
            cancelled += 1
            slots.pop(name)
            pending = None
        else:
            raise ValueError(f"Unexpected event {action} for {name}")
    return dict(requests=len(starts), ready=len(ready), releases=released, cancels=cancelled,
                held_at_finish=len(slots), peak_held=peak, peak_estimate_mib=round(largest/1024**2, 3),
                min_spacing_ms=round(min(b-a for a, b in zip(starts, starts[1:]))*1000, 2)
                if len(starts) > 1 else "")


def report(folder):
    launch, end, rows, _, profile = read_walk(folder)
    flags = launch["command"]
    if ("-THCellEvents" not in flags or "-THLegacyStreaming" in flags or end["walk_probe_m"] or
            end["incremental_gc"] or not end["parallel_gc"] or any(f.startswith("-THMeshProbe") for f in flags)):
        raise ValueError("Expected standard staged walk with cell and GC events")
    profile["back_m"] = next((float(f.split("=")[1]) for f in flags if f.startswith("-THBack=")), 0.)
    enabled = "-THNoWalkPacing" not in flags
    path = folder/"pacing.csv"
    if enabled != path.exists():
        raise ValueError("Pacing mode mismatch")
    events = read_csv(path) if enabled else []
    stat = summarize(folder)
    data = dict(run=folder.name, sha256=stat["sha256"], enabled=int(enabled), **profile, **check_events(events))
    origin = float(rows[0]["t"])
    for tag in ("request", "ready", "release", "cancel"):
        times = [float(r["t"])-origin for r in events if r["action"] == tag]
        data[f"first_{tag}_s"] = round(min(times), 4) if times else ""
        data[f"last_{tag}_s"] = round(max(times), 4) if times else ""
    reverse = next((r for r in rows if r["leg"] == "1"), None)
    data["reverse_s"] = round(float(reverse["t"])-origin, 4) if reverse else ""
    data["cancel_on_reverse_frame"] = ""
    if reverse:
        i = rows.index(reverse)
        data["cancel_on_reverse_frame"] = int(any(
            float(rows[i-1]["t"]) < float(e["t"]) <= float(reverse["t"]) and e["action"] == "cancel"
            for e in events))
    keys = ("early_ms", "crossing_ms", "crossing_s", "load_start_s", "load_span_ms",
            "crossing_ram_mib", "crossing_local_mib")
    data.update(dict.fromkeys(keys, ""))
    if profile == dict(route=11, start_m=208, metres=80, cm_s=300, turn_s=0, back_m=0):
        cells = cell_intervals(read_csv(folder/"cells.csv"), origin)
        start = min(c["load"] for c in cells.values())
        stop = max(c["ready"] for c in cells.values())
        data["load_start_s"] = round(start, 4)
        data["load_span_ms"] = round((stop-start)*1000, 3)
        for key, lo, hi in (("early", 15, 21), ("crossing", 21, 24)):
            peak = max((r for r in rows if lo <= float(r["t"])-origin < hi), key=lambda r:float(r["ms"]))
            data[key+"_ms"] = peak["ms"]
            if key == "crossing":
                data["crossing_s"] = round(float(peak["t"])-origin, 4)
        first, last = [next(r for r in rows if float(r["t"])-origin >= t) for t in (22, 23.5)]
        for k in ("ram_mib", "local_mib"):
            data["crossing_"+k] = round(float(last[k])-float(first[k]), 2)
    for field in ("frames", "fps", "p99_ms", "max_ms", "gt16_67", "gt33_33", "gt50", "gt100",
                  "max_ram_mib", "max_local_mib", "max_over_mib", "sum_gc_count", "max_gc_ms"):
        data[field] = stat[field]
    data["peak_cpu_pct"] = data["cap_adjustments"] = ""
    if (folder/"usage.json").exists() and "cpu_cap" in launch:
        samples = json.loads((folder/"usage.json").read_text())
        data["peak_cpu_pct"] = max(r[1] for r in samples)
        data["cap_adjustments"] = sum(r[2] != launch["cpu_cap"] for r in samples)
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    results = [report(folder) for folder in parser.parse_args().folders]
    if len({r["sha256"] for r in results}) > 1:
        raise ValueError("Different binaries")
    out = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    out.writeheader()
    out.writerows(results)
