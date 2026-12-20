"""Validate the fixed Thames walk and summarize only measured game frames."""
import argparse
import csv
import datetime as dt
import json
import math
import re
from pathlib import Path


def walk_windows(rows):
    # Use the same origin as peak_at_s. Keep adjacent counters separate from wall time.
    start = float(rows[0]["t"])
    times = [float(r["t"]) - start for r in rows]
    if any(not math.isfinite(t) for t in times) or any(b <= a for a, b in zip(times, times[1:])):
        raise ValueError("Invalid walk timestamps")
    windows = {}
    for name, lo, hi in (("first10", 0, 10), ("after10", 10, math.inf), ("s21_24", 21, 24)):
        indices = [i for i, t in enumerate(times) if lo <= t < hi]
        if not indices:
            continue
        ms = sorted(float(rows[i]["ms"]) for i in indices)
        peak = max(indices, key=lambda i: float(rows[i]["ms"]))
        r = rows[peak]
        windows[name] = dict(frames=len(ms), gt20=sum(t > 20 for t in ms),
                             gt50=sum(t > 50 for t in ms), gt100=sum(t > 100 for t in ms),
                             p99_ms=round(ms[math.ceil(.99 * len(ms)) - 1], 2),
                             max_ms=round(ms[-1], 2), frame=int(r["frame"]),
                             at_s=round(times[peak], 3), x=float(r["x"]), y=float(r["y"]),
                             wp_busy=int(r["wp_busy"]), loading=int(r["loading"]),
                             gt_ms=round(float(r["gt_ms"]), 2),
                             next_gt_ms=round(float(rows[peak+1]["gt_ms"]), 2)
                             if peak+1 < len(rows) else None)
    return windows


def summarize(folder):
    result = json.loads((folder / "finish.json").read_text(encoding="utf-8-sig"))
    if not (result["ok"] and result["route"] == 11 and 80 <= result["walk_m"] <= 80.5
            and result["ground_checks"] > 0 and not result["missing_floor"] and not result["blocked"]):
        raise ValueError(f"Incomplete or obstructed walk: {result}")
    with (folder / "frames.csv").open(encoding="utf-8-sig") as fp:
        all_rows = list(csv.DictReader(fp))
    rows = [r for r in all_rows if r["phase"] == "1"]
    if len(all_rows) != result["frames"] or not rows or any(
            int(row["frame"]) != i for i, row in enumerate(all_rows, 1)):
        raise ValueError("Incomplete frame capture")
    for row in rows:
        if (row["out_x"], row["out_y"], row["quality"], row["aa"], row["weather"], row["fg_active"]) != (
                "1920", "1080", "0", "0", "3", "0"):
            raise ValueError(f"Unexpected profile at frame {row['frame']}")
    ms = sorted(float(r["ms"]) for r in rows)
    if any(not math.isfinite(t) or t <= 0 for t in ms):
        raise ValueError("Invalid frame interval")

    def pct(p):
        return round(ms[math.ceil(p * len(ms)) - 1], 2)

    data = dict(run=folder.name, frames=len(ms), walk_m=result["walk_m"],
                seconds=round(sum(ms) / 1000, 2), fps=round(1000 * len(ms) / sum(ms), 1),
                p50_ms=pct(.5), p95_ms=pct(.95), p99_ms=pct(.99), max_ms=pct(1),
                gt50=sum(t > 50 for t in ms), gt100=sum(t > 100 for t in ms),
                gt1000=sum(t > 1000 for t in ms))
    for field in ("local_mib", "ram_mib", "commit_mib", "over_mib", "visible", "cells"):
        data["max_" + field] = max(float(r[field]) for r in rows)
    data["peak_at_s"] = round(float(max(rows, key=lambda r: float(r["ms"]))["t"]) - float(rows[0]["t"]), 3)
    log = folder / "engine.log"
    if not log.exists():
        log = folder / (folder.name + ".log")
    if not log.exists():
        raise ValueError("Missing engine log for profile validation")
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    for field, pattern in (("map_s", r"Took ([\d.]+) seconds to LoadMap"),
                           ("cached", r"NumCachedFiles (\d+)"),
                           ("uncached", r"NumUncachedFiles (\d+)"),
                           ("library_kib", r"from existing disk cache \((\d+) KiB\)")):
        match = re.search(pattern, text)
        if match:
            data[field] = round(float(match[1]), 2)
    if re.search(r"Fatal error:|: Error:|THAMES Missing streamed mesh", text):
        raise ValueError(f"Check runtime errors in {log}")
    profile = re.search(r"THAMES_PROFILE quality=0 sky=3 output=1920,1080 AA=DLSS Quality .*enabled=1 requestedFG=0", text)
    if not profile:
        raise ValueError(f"Cannot verify DLSS Quality in {log}")
    if not re.search(r"THAMES_START .*route=11 onguide=1 flight=0 distance=208\.000 m", text):
        raise ValueError("Unexpected starting point")
    flags = set(text.split())
    for flag in ("-THWarm=5", "-THVelocity=300", "-RenderOffscreen", "-NoSound", "-THInterface"):
        if flag not in flags:
            raise ValueError(f"Missing benchmark flag {flag}")
    if "Creating D3D12 RHI" not in text:
        raise ValueError("Cannot verify DX12")
    data["traced"] = any(f.startswith("-THProfile=") for f in flags)
    data["legacy_flag"] = "-THLegacyStreaming" in flags
    data["json_lights_flag"] = "-THJsonLights" in flags
    data["windows"] = walk_windows(rows)
    # launch.json uses local time with an offset. UE log line timestamps use UTC.
    launch = folder / "launch.json"
    ready_line = re.search(r"\[([0-9.:-]+)\].*THAMES_READY", text)
    if not ready_line:
        raise ValueError("Missing ready marker")

    def utc_stamp(stamp):
        return dt.datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=dt.timezone.utc)

    ready_time = utc_stamp(ready_line[1])
    # Both the editor and the game can report Development. Identify the executable separately.
    config = re.search(r"LogInit: Build Configuration: (\w+)", text)
    data["configuration"] = config[1] if config else None
    data["runtime"] = "editor-game" if "-game" in flags else "unknown"
    startup = text[:ready_line.start()]
    # Reconstruct intervals only from matching milestones in the same startup.
    # A log interval includes concurrent work and is not a CPU profiler scope.
    def milestone(pattern):
        entries = re.findall(r"^\[([0-9.:-]+)\].*" + pattern, startup, re.MULTILINE)
        if len(entries) == 1:
            return utc_stamp(entries[0])

    rhi = milestone("Creating D3D12 RHI")
    engine = milestone("LogInit: Display: Game Engine Initialized")
    if rhi and engine and rhi <= engine <= ready_time:
        data["rhi_to_engine_s"] = round((engine - rhi).total_seconds(), 3)
    load = milestone(r"LogLoad: LoadMap: /Game/Thames/Maps/PlaneWalk\b")
    loaded = milestone(r"LogLoad: Took [\d.]+ seconds to LoadMap\(/Game/Thames/Maps/PlaneWalk\)")
    if load and loaded and load <= loaded <= ready_time:
        data["after_loadmap_s"] = round((ready_time - loaded).total_seconds(), 3)
    lights = re.search(r"THAMES_LIGHT_LOAD source=(binary|json) worker_ms=(\d+(?:\.\d+)?) "
                       r"wait_ms=(\d+(?:\.\d+)?) fixtures=(\d+) displays=(\d+)\s*$", startup, re.MULTILINE)
    if startup.count("THAMES_LIGHT_LOAD") > 1:
        raise ValueError("Ambiguous light measurement")
    if lights:
        data.update(light_source=lights[1], light_worker_ms=float(lights[2]), light_wait_ms=float(lights[3]),
                    light_fixtures=int(lights[4]), light_displays=int(lights[5]))
        if data["json_lights_flag"] and lights[1] != "json":
            raise ValueError("Requested JSON light control did not run")
    elif "THAMES_LIGHT_LOAD" in startup or data["json_lights_flag"]:
        raise ValueError("Missing or malformed light measurement")
    # UE emits cumulative milestones. The last one is a lower bound, never a per-frame count.
    milestones = re.findall(r"LogPSOHitching: Encountered (\d+) PSO creation hitches so far", startup)
    data["pre_ready_pso_hitches_min"] = max(map(int, milestones), default=None)
    cache = re.search(r"Opened FPipelineCacheFile: .*/Saved/Thames_PCD3D_SM6\.upipelinecache .*?with (\d+) entries", startup)
    data["user_pso_entries"] = int(cache[1]) if cache else None
    data["new_library"] = "Creating new Pipeline Library" in startup
    data["walk_mesh_wait_logs"] = text.partition("THAMES_START ")[2].partition("THAMES_COMPLETE ")[0].count(
        "Waiting on static mesh ")
    if launch.exists():
        info = json.loads(launch.read_text(encoding="utf-8-sig"))
        binary = info.get("binary", "").replace("\\", "/").lower()
        if binary.endswith(("/thames.exe", "/thames-win64-shipping.exe")) and "-game" not in flags:
            data["runtime"] = "standalone"
        if info.get("exitCode") != 0:
            raise ValueError("Run did not exit cleanly")
        start = dt.datetime.fromisoformat(info["start"])
        data["launch_to_ready_s"] = round((ready_time - start).total_seconds(), 2)
        if load and start <= load <= ready_time:
            data["launch_to_loadmap_s"] = round((load - start).total_seconds(), 3)
    ready = re.search(r"THAMES_READY t=([0-9.]+)s", text)
    if ready:
        data["meter_to_ready_s"] = float(ready[1])
    data["built_meshes"] = text.count("Built static mesh [")
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", type=Path, nargs="+")
    for path in parser.parse_args().runs:
        print(json.dumps(summarize(path)))
