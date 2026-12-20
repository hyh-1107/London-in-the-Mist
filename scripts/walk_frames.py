"""Summarize offscreen 1080p walks, including Shipping builds without a UE log."""
import argparse
import csv
import json
import math
import sys
from pathlib import Path, PureWindowsPath


PROFILE_FLAGS = {"-dx12", "-NoSound", "-NoVSync", "-THRes=2", "-RenderOffscreen", "-THInterface",
                 "-THAA=0", "-THFG=0", "-THQuality=0", "-THSky=3", "-THWarm=5", "-THSeconds=0"}
GC_STAGES = ("gc_pre_ms", "gc_reach_ms", "gc_post_ms")


def hitch_window(name, rows):
    """Find separate peaks by elapsed time and world position on Route11."""
    origin = float(rows[0]["t"])
    window = [r for r in rows if 21 <= float(r["t"]) - origin < 24]
    if not window or float(rows[-1]["t"]) - origin < 24:
        raise ValueError("Incomplete 21–24 s window")
    peak = max(window, key=lambda r: float(r["ms"]))
    data = dict(run=name, frames=len(window),
                gt16_67=sum(float(r["ms"]) > 1000/60 for r in window),
                gt33_33=sum(float(r["ms"]) > 1000/30 for r in window),
                peak_at_s=round(float(peak["t"]) - origin, 3))
    for key in ("ms", "x", "y", "gt_ms", "rt_ms", "rhi_ms", "gpu_ms", "wp_busy", "loading",
                "gc_count", "levels_added", "levels_removed"):
        data["peak_"+key] = peak.get(key, "")
    samples = [next((r for r in window if float(r["t"]) - origin >= s), None) for s in (22, 23)]
    if None in samples or samples[0] is samples[1]:
        raise ValueError("Missing memory sample")
    for key in ("cells", "visible", "ram_mib", "local_mib"):
        data[f"{key}_22"], data[f"{key}_23"] = (r[key] for r in samples)
    # A longer Route11 walk reaches this same 9 m stretch about a minute later.
    # Record the time and position checks separately to avoid conflating them.
    stretch = [r for r in rows if -16250 <= float(r["x"]) < -15350
               and abs(float(r["y"]) + 32461) < 100]
    if (not stretch or float(stretch[0]["x"]) > -16200 or float(stretch[-1]["x"]) < -15400
            or any(float(a["x"]) > float(b["x"]) for a, b in zip(stretch, stretch[1:]))
            or int(stretch[-1]["frame"]) - int(stretch[0]["frame"]) + 1 != len(stretch)):
        raise ValueError("Expected a single complete eastbound pass on Route11")
    spatial_peak = max(stretch, key=lambda r: float(r["ms"]))
    data["pass_at_s"] = round(float(spatial_peak["t"]) - origin, 3)
    for key in ("ms", "x", "y", "rt_ms", "gpu_ms", "wp_busy", "gc_count"):
        data["pass_"+key] = spatial_peak.get(key, "")
    data["cells_in"] = stretch[0]["cells"]
    data["cells_out"] = stretch[-1]["cells"]
    return data


def read_walk(folder, allow_unverified=False):
    launch = json.loads((folder / "launch.json").read_text(encoding="utf-8-sig"))
    result = json.loads((folder / "finish.json").read_text(encoding="utf-8-sig"))
    flags = launch["command"]
    if not PROFILE_FLAGS.issubset(flags) or launch["exitCode"] != 0:
        raise ValueError("Wrong launch profile or process failure")
    args = {}
    for flag in flags:
        if flag.startswith("-TH"):
            key, _, value = flag.partition("=")
            if key in args:
                raise ValueError(f"Repeated argument {key}")
            args[key] = value
    route = int(args["-THRoute"])
    metres = float(args["-THMetres"])
    speed = float(args["-THVelocity"])
    start = float(args["-THAt"])
    turn = float(args["-THInterval"]) if "-THTurns" in args else 0
    if not (all(map(math.isfinite, (start, speed, metres, turn))) and start >= 0 and speed > 0
            and metres > 0 and (turn > 0 or "-THTurns" not in args)
            and result["ok"] and result["route"] == route and not result["free"] and not result["flight"]
            and metres <= result["walk_m"] <= metres + .5 and result["ground_checks"] > 0
            and not result["missing_floor"] and not result["blocked"]):
        raise ValueError(f"Incomplete or obstructed walk: {result}")

    with (folder / "frames.csv").open(encoding="utf-8-sig", newline="") as fp:
        frames = list(csv.DictReader(fp))
    if len(frames) != result["frames"] or any(int(r["frame"]) != i for i, r in enumerate(frames, 1)):
        raise ValueError("Incomplete frame capture")
    rows = [r for r in frames if r["phase"] == "1"]
    if not rows or int(rows[-1]["frame"]) - int(rows[0]["frame"]) + 1 != len(rows):
        raise ValueError("Missing or interrupted measurement")
    if "-THBack" in args and (rows[0]["leg"] != "0" or rows[-1]["leg"] != "1"):
        raise ValueError("Missing return leg")
    events = {"levels_added", "levels_removed", "gc_count", "gc_ms", "dx12", "dlss_on"}
    verified = events.issubset(rows[0])
    if not verified and (not allow_unverified or events.intersection(rows[0])):
        raise ValueError("Missing runtime instrumentation")
    if set(GC_STAGES).intersection(rows[0]) and (not verified or not set(GC_STAGES).issubset(rows[0])):
        raise ValueError("Incomplete GC instrumentation")
    expected = dict(out_x="1920", out_y="1080", internal_x="1281", internal_y="721",
                    quality="0", aa="0", weather="3", fg_request="0", fg_active="0")
    if verified:
        expected.update(dx12="1", dlss_on="1")
    for i, r in enumerate(rows):
        if any(r[k] != v for k, v in expected.items()):
            raise ValueError(f"Unexpected rendering profile at frame {r['frame']}")
        if None in r or any(v is None or not math.isfinite(float(v)) for v in r.values()) or float(r["ms"]) <= 0:
            raise ValueError("Invalid sample")
        if i and abs(1000 * (float(r["t"]) - float(rows[i-1]["t"])) - float(r["ms"])) > .002:
            raise ValueError("Timestamp mismatch")

    if "-THVerifyClips" in args and (result.get("verified_keys", 0) <= 0 or result.get("clip_bytes", 0) <= 0):
        raise ValueError("Missing clip verification")
    profile = dict(route=route, start_m=start, metres=metres, cm_s=speed, turn_s=turn)
    return launch, result, rows, verified, profile


GC_FIELDS = ("run", "parallel", "cap", "frame", "time", "count", "ms", "pre", "reach",
             "post", "total", "complete", "gt", "rt", "gpu")


def gc_intervals(folder):
    launch, result, rows, _, _ = read_walk(folder)
    if not set(GC_STAGES).issubset(rows[0]) or result.get("parallel_gc") not in (0, 1):
        raise ValueError("GC stage instrumentation required")
    origin = float(rows[0]["t"])
    for row in rows:
        count = int(row["gc_count"])
        pre, reach, post = (float(row[k]) for k in GC_STAGES)
        total = float(row["gc_ms"])
        # The engine can skip intermediate callbacks. Preserve the full duration
        # but flag partial intervals, allowing for four rounded CSV fields.
        if min(count, pre, reach, post, total) < 0 or pre + reach + post > total + .00021:
            raise ValueError("Invalid GC intervals")
        if not count:
            if total or pre or reach or post:
                raise ValueError("GC timing without collection")
            continue
        yield dict(run=folder.name, parallel=result["parallel_gc"], cap=launch.get("cpu_cap", ""),
                   frame=int(row["frame"]), time=round(float(row["t"]) - origin, 3),
                   count=count, ms=float(row["ms"]), pre=pre, reach=reach, post=post, total=total,
                   complete=int(abs(pre + reach + post - total) <= .00021),
                   gt=float(row["gt_ms"]), rt=float(row["rt_ms"]), gpu=float(row["gpu_ms"]))


def summarize(folder, *, allow_unverified=False, window=False):
    launch, result, rows, verified, profile = read_walk(folder, allow_unverified)
    check = "runtime" if verified else "request-only"
    if window:
        if profile["route"] != 11:
            raise ValueError("Hitch window requires Route11")
        return dict(hitch_window(folder.name, rows), **profile, sha256=launch.get("sha256", ""),
                    render_check=check)
    flags = launch["command"]
    ms = sorted(float(r["ms"]) for r in rows)
    peak = max(rows, key=lambda r: float(r["ms"]))
    controls = sorted(f for f in flags if f.startswith("-TH") and f not in PROFILE_FLAGS
                      and f.partition("=")[0] not in {"-THFolder", "-THRoute", "-THMetres",
                                                       "-THVelocity", "-THAt", "-THTurns", "-THInterval"})
    data = dict(run=folder.name, binary=PureWindowsPath(launch["binary"]).name,
                sha256=launch.get("sha256", ""), render_check=check, **profile, extra=" ".join(controls),
                frames=len(ms), seconds=round(sum(ms)/1000, 3), fps=round(1000*len(ms)/sum(ms), 2))
    for key, fraction in (("p99_ms", .99), ("p999_ms", .999), ("max_ms", 1)):
        data[key] = round(ms[math.ceil(len(ms)*fraction)-1], 2)
    for key, limit in (("gt16_67", 1000/60), ("gt33_33", 1000/30), ("gt50", 50), ("gt100", 100)):
        data[key] = sum(t > limit for t in ms)
    for key in ("gt_ms", "rt_ms", "rhi_ms", "gpu_ms", "draws", "local_mib", "ram_mib", "commit_mib"):
        data["mean_"+key] = round(sum(float(r[key]) for r in rows)/len(ms), 2)
    for key in ("local_mib", "nonlocal_mib", "ram_mib", "commit_mib", "over_mib"):
        data["max_"+key] = max(float(r[key]) for r in rows)
    data["peak_at_s"] = round(float(peak["t"]) - float(rows[0]["t"]), 3)
    for key in ("frame", "wp_busy", "gt_ms", "rt_ms", "gpu_ms", "levels_added", "levels_removed", "gc_ms"):
        data["peak_"+key] = peak.get(key, "")
    for key in ("levels_added", "levels_removed", "gc_count"):
        data["sum_"+key] = sum(int(r[key]) for r in rows) if verified else ""
    data["max_gc_ms"] = max(float(r["gc_ms"]) for r in rows) if verified else ""
    data["clip_bytes"] = result.get("clip_bytes", "")
    data["verified_keys"] = result.get("verified_keys", "")
    for key in ("driver_cache", "pso_log", "pso_save", "sky_texture", "parallel_gc"):
        data[key] = result.get(key, "")
    if "gc_pre_ms" in rows[0]:
        largest = max(rows, key=lambda r: float(r["gc_ms"]))
        data["largest_gc_frame"] = largest["frame"] if float(largest["gc_ms"]) else ""
        for key in GC_STAGES:
            data["largest_"+key] = largest[key]
    else:
        for key in ("frame", "pre_ms", "reach_ms", "post_ms"):
            data["largest_gc_"+key] = ""
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--allow-unverified", action="store_true",
                        help="Allow older captures without DX12, DLSS and level/GC fields")
    output = parser.add_mutually_exclusive_group()
    output.add_argument("--hitch-window", action="store_true",
                        help="Compare 21–24 s and a fixed 9 m stretch on Route11 and Turns11")
    output.add_argument("--gc-events", action="store_true",
                        help="Report each measurement interval containing one or more collections")
    opts = parser.parse_args()
    if opts.gc_events:
        results = [event for p in opts.folders for event in gc_intervals(p)]
    else:
        results = [summarize(p, allow_unverified=opts.allow_unverified, window=opts.hitch_window)
                   for p in opts.folders]
    writer = csv.DictWriter(sys.stdout, fieldnames=GC_FIELDS if opts.gc_events else results[0],
                            lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)
