"""Approximate level-zero Pedestrian grid coverage on the authored guide paths.

This counts geometric cell contacts, including empty cells. It cannot estimate GPU
timings, loading duration, allocation size or which levels are actually resident.
"""
import argparse
import bisect
import csv
import json
import math
import sys
import zipfile


def mix(a, b, weight):
    return a[0]+weight*(b[0]-a[0]), a[1]+weight*(b[1]-a[1])


def cells(center, radius):
    # Non-aligned level zero is centered on the origin with 128 m square cells.
    x, y = center
    a, b = round(x/128), round(y/128)
    n = math.ceil(radius/128)
    return {(i, j) for i in range(a-n, a+n+1) for j in range(b-n, b+n+1)
            if max(0, abs(x-i*128)-64)**2 + max(0, abs(y-j*128)-64)**2 <= radius**2}


def path_samples(waypoints, tick):
    dist = [row[0]/100 for row in waypoints]
    xy = [(row[1]/100, row[2]/100) for row in waypoints]

    def pos(s):
        if s >= dist[-1]:
            return xy[-1]
        if s <= 0:
            return xy[0]
        i = bisect.bisect_right(dist, s)
        return mix(xy[i-1], xy[i], (s-dist[i-1])/(dist[i]-dist[i-1]))

    # Constant 3 m/s on flat ground. Ignore start-up speed easing and traffic stops.
    lead = trail = xy[0]
    for k in range(1, 1+int(dist[-1]/3/tick)):
        s = k*3*tick
        center = pos(s)
        lead = mix(lead, pos(s+43.45), 2.44*tick)
        front, back = pos(s+3.61), pos(s-.63)
        length = math.dist(front, back)
        if length:
            vx, vy = (front[0]-back[0])/length, (front[1]-back[1])/length
            trail = mix(trail, (center[0]-vx*24, center[1]-vy*24), .741*tick)
        base = cells(center, 181) | cells(lead, 181) | cells(mix(center, lead, .4), 181) | cells(trail, 181)
        result = {0: base}
        length = math.dist(lead, center)
        for radius in (16, 181):
            extra = set()
            if length > 30:
                point = mix(center, lead, 1+(189-radius)/length)
                extra = cells(point, radius)
            result[radius] = base | extra
        yield result


def coverage(samples, tick):
    # Track new contacts until the ordinary sources reach the same cell.
    previous = None
    stats = {r: dict(entries=0, early=0, missed_5s=0, extra_cell_ticks=0) for r in (0, 16, 181)}
    pending = []
    for i, row in enumerate(samples):
        for r, counts in stats.items():
            counts["extra_cell_ticks"] += len(row[r]-row[0])
            if previous is None:
                continue
            entries = row[r]-previous[r]
            counts["entries"] += len(entries)
            for key in entries-row[0]:
                counts["early"] += 1
                pending.append((r, key, i))
        keep = []
        for r, key, start in pending:
            if (i-start)*tick >= 5:
                stats[r]["missed_5s"] += 1
            elif key not in row[0]:
                keep.append((r, key, start))
        pending = keep
        previous = row
    for radius, counts in stats.items():
        extra_s = round(counts.pop("extra_cell_ticks")*tick, 3)
        yield dict(radius_m=radius, **counts, censored=sum(r == radius for r, _, _ in pending),
                   extra_cell_seconds=extra_s)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scene")
    parser.add_argument("--step-ms", type=int, choices=(25, 50), default=25)
    args = parser.parse_args()
    with zipfile.ZipFile(args.scene) as archive:
        routes = json.loads(archive.read("Thames/Content/Survey/Survey.json"))["routes"]
    step = args.step_ms/1000
    results = [dict(route=i, **r) for i, route in enumerate(routes, 1)
               for r in coverage(path_samples(route["waypoints"], step), step)]
    out = csv.DictWriter(sys.stdout, fieldnames=results[0], lineterminator="\n")
    out.writeheader()
    out.writerows(results)
