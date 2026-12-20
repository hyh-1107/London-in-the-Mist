"""Inspect GC callbacks including pre-walk setup and deferred purge completion."""
import argparse
import bisect
import csv
import math
import sys
from pathlib import Path

from report_pacing import read_csv
from walk_frames import read_walk


def collections(events):
    current = {}
    last = -math.inf
    for entry in events:
        t = float(entry["t"])
        k = entry["event"]
        if not math.isfinite(t) or t < last or int(entry["dropped"]):
            raise ValueError("Unordered or truncated GC log")
        last = t
        if k == "pre":
            if current:
                raise ValueError("Overlapping collections")
            current = {k: entry, "slices": []}
        elif not current:
            # Purge for a collection that began before the observer was bound.
            continue
        elif k == "destroy_begin":
            if "destroy_begin" in current:
                raise ValueError("Unpaired destroy begin")
            current[k] = entry
        elif k == "destroy_end":
            if "destroy_begin" not in current:
                raise ValueError("Unpaired destroy end")
            current["slices"].append(round(1000*(t-float(current.pop("destroy_begin")["t"])), 3))
        elif k in current or k not in {"start","reach","purge","post","complete"}:
            raise ValueError(f"Ambiguous GC phase {k}")
        else:
            current[k] = entry
            if k == "complete":
                if "destroy_begin" in current:
                    raise ValueError("Unfinished destroy interval")
                yield current
                current = {}
    if current:
        yield current


def interval(group, first, last):
    if first not in group or last not in group:
        return ""
    ms = round((float(group[last]["t"]) - float(group[first]["t"]))*1000, 3)
    if ms < 0:
        raise ValueError(f"Reversed phases {first}/{last}")
    return ms


def analyze(folder):
    launch, end, rows, _, _ = read_walk(folder)
    if end["incremental_gc"] != 0 or not end["parallel_gc"] or "-THCellEvents" not in launch["command"]:
        raise ValueError("Expected parallel GC and non-incremental reachability")
    frames = read_csv(folder/"frames.csv")
    times = [float(f["t"]) for f in frames]
    if not all(math.isfinite(t) for t in times) or times != sorted(times):
        raise ValueError("Invalid frame timestamps")
    origin = float(rows[0]["t"])
    for i, group in enumerate(collections(read_csv(folder/"gc.csv")), 1):
        start = float(group["pre"]["t"])
        data = dict(run=folder.name, sha256=launch["sha256"], cpu_cap_pct=launch["cpu_cap"]/100
                    if "cpu_cap" in launch else "", number=i, start_s=round(start-origin, 5),
                    async_at_pre=group["pre"]["async_loading"], occupied_pre=group["pre"]["occupied_slots"],
                    pre_to_start_ms=interval(group,"pre","start"), start_to_reach_ms=interval(group,"start","reach"),
                    reach_to_post_ms=interval(group,"reach","post"), pre_to_post_ms=interval(group,"pre","post"),
                    destroy_slices=len(group["slices"]), destroy_ms=round(sum(group["slices"]), 3),
                    longest_destroy_ms=max(group["slices"], default=""),
                    purge_to_complete_ms=interval(group,"purge","complete"),
                    pre_to_purge_ms=interval(group,"pre","purge"), pre_to_complete_ms=interval(group,"pre","complete"),
                    occupied_complete=group.get("complete",{}).get("occupied_slots",""))
        for tag in ("post","complete"):
            j = bisect.bisect_left(times, float(group[tag]["t"])) if tag in group else len(times)
            r = frames[j] if j < len(times) else {}
            for k in ("phase","frame","ms","gt_ms","gpu_ms","gc_count","wp_busy"):
                data[tag+"_"+k] = r.get(k, "")
        yield data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    results = [r for folder in parser.parse_args().folders for r in analyze(folder)]
    if not results:
        parser.error("No observed collections")
    writer = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)
