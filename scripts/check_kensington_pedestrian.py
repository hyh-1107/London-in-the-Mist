"""Check the serialized pedestrian layers and sample clearance and support along foot routes."""
import argparse
import csv
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import zipfile

from kensington_collision import digest, verify
from kensington_pedestrian import buckets, Frame, xy_angle


def samples(points, step=.1):
    for a,b in zip(points,points[1:]):
        n = math.ceil(math.dist(a,b)/step)
        for j in range(n):
            yield tuple(u+(v-u)*j/n for u,v in zip(a,b))
    yield points[-1]


def elevation(p, a,b,c):
    x,y = p[:2]
    ux,uy = b[0]-a[0],b[1]-a[1]
    vx,vy = c[0]-a[0],c[1]-a[1]
    det = ux*vy-vx*uy
    if abs(det)<1e-10:
        return None
    i = ((x-a[0])*vy-(y-a[1])*vx)/det
    j = (ux*(y-a[1])-uy*(x-a[0]))/det
    if min(i,j,1-i-j)<-1e-7:
        return None
    return a[2]+i*(b[2]-a[2])+j*(c[2]-a[2])


def blocked(p, obj, radius=.15):
    if obj["kind"]=="deck":
        return False
    x,y,z = p
    u,v,h = obj["base"]
    dx,dy = x-u,y-v
    if obj["kind"]=="cylinder":
        return h<z+1.78 and h+obj["height"]>z+.30 and math.hypot(dx,dy)<radius+obj["radius"]
    w,d,t = obj["size"]
    if h>=z+1.78 or h+t<=z+.30:
        return False
    c,s = math.cos(obj["yaw"]),math.sin(obj["yaw"])
    return math.hypot(max(abs(dx*c+dy*s)-w/2,0),max(abs(dy*c-dx*s)-d/2,0))<radius


class World:
    def __init__(self):
        self.bins = defaultdict(list)
        self.objects = []

    def register(self,obj):
        self.objects.append(obj)
        for key in buckets(obj,4,.2):
            self.bins[key].append(obj)

    def query(self,p):
        return self.bins[math.floor(p[0]/4), math.floor(p[1]/4)]

    def floors(self,p):
        for obj in self.query(p):
            if obj["kind"]=="deck":
                pts = obj["points"]
                for i in range(2,len(pts)):
                    z = elevation(p,pts[0],pts[i-1],pts[i])
                    if z is not None:
                        yield z,obj["tag"]

    def route(self, name, points, step=.1):
        errors, count, last, worst, delta = [],0,None,0,0
        for p in samples(points,step):
            count += 1
            floors = list(self.floors(p))
            if not floors:
                errors.append(("gap",p))
                continue
            if last is None:
                z,tag = min(floors,key=lambda r:abs(r[0]-p[2])) if len(p)==3 else max(floors)
            else:
                # The downward probe sees the highest reachable surface, even with two floors at this XY.
                reachable = [r for r in floors if -.347 <= r[0]-last <= .284]
                z,tag = max(reachable or floors)
            if len(p)==3:
                delta = max(delta,abs(z-p[2]))
                if abs(z-p[2])>.28:
                    errors.append(("offset",p,z))
            if last is not None:
                worst = max(worst,abs(last-z))
                if abs(last-z)>.2803:
                    errors.append(("step",p,z,last))
            last = z
            if any(.30<h-z<1.78 for h,_ in floors):
                errors.append(("overhead",p,z,floors))
            for obj in self.query(p):
                if obj["kind"]!="deck" and blocked((*p[:2],z),obj):
                    errors.append((obj["tag"],p,z,obj["owner"]))
                    break
        return dict(name=name,samples=count,max_step_m=round(worst,5),max_offset_m=round(delta,5),
                    errors=len(errors)),errors


def read(src,name,expected):
    raw = src.read(name)
    if digest(raw)!=expected:
        raise ValueError(name)
    return json.loads(raw)


def load(path):
    world = World()
    with zipfile.ZipFile(path) as src:
        m = json.loads(src.read("manifest.json"))
        routes = read(src,"paths.json",m["paths"])
        for name,meta in m["layers"].items():
            data = read(src,"layers/"+name+".json",meta["sha256"])
            expected = defaultdict(list)
            for i,obj in enumerate(data["shapes"]):
                for x,y in buckets(obj,128,.16):
                    if f"SK_{x}_{y}" in m["tiles"]:
                        expected[f"SK_{x}_{y}"].append(i)
                world.register(obj)
            if expected!=data["index"] or len(data["shapes"])!=meta["count"]:
                raise ValueError("Bad spatial index")
        # Only retain terrain close to a route or an additional test deck.
        needed = {(math.floor(x/4),math.floor(y/4)) for path in routes["outside"] for x,y in samples(path)}
        needed.update(k for k,objs in world.bins.items() if any(o["kind"]=="deck" for o in objs))
        needed = {(x+i,y+j) for x,y in needed for i in (-1,0,1) for j in (-1,0,1)}
        for key, sha in m["tiles"].items():
            t = read(src,"tiles/"+key+".json",sha)
            if t["tile"]!=key or "water" in t["ground"]["materials"]:
                raise ValueError(key)
            _,x,y = key.split("_")
            if not any(i//32==int(x) and j//32==int(y) for i,j in needed):
                continue
            for layer in ("ground","buildings"):
                mesh = t[layer]
                for face,mat in zip(mesh["faces"],mesh["materials"]):
                    pts = [mesh["vertices"][i] for i in face]
                    if layer=="buildings" and len(face)==4:
                        p,q = pts[:2]
                        lo,hi = min(a[2] for a in pts),max(a[2] for a in pts)
                        geom = []
                        Frame(geom,owner=key).wall("existing",p[:2],q[:2],lo,hi-lo,.001)
                        obj = geom[0]
                    else:
                        obj = dict(kind="deck",points=pts,tag=mat,owner=key)
                    for bucket in buckets(obj,4,.16):
                        if bucket in needed:
                            world.bins[bucket].append(obj)
    return world,routes


def compare_ground(path, source):
    """Independently compare every retained ground triangle and all collision buildings."""
    with zipfile.ZipFile(path) as package:
        m = json.loads(package.read("manifest.json"))
        cut = read_source(source/"excavation.json",m["inputs"]["excavation"])
        survey = read_source(source/"manifest.json",m["inputs"]["manifest"])
        shore = read(package,"layers/shore.json",m["layers"]["shore"]["sha256"])["shapes"]
        borders = Counter()
        wet = 0
        if set(m["tiles"])!={t["tile"] for t in survey["tiles"]}:
            raise ValueError("Incomplete survey")
        for name,sha in m["tiles"].items():
            t = read(package,"tiles/"+name+".json",sha)
            original = read_source(source/(name+".json"),t["source_sha256"])
            g = cut["tiles"].get(name,original["ground"])
            dry = t["ground"]
            i = 0
            for mat,face in zip(g["materials"],g["faces"]):
                points = [tuple(g["vertices"][k]) for k in face]
                if mat=="water":
                    wet += 1
                    for p,q in zip(points,points[1:]+points[:1]):
                        borders[tuple(sorted((p,q)))] += 1
                else:
                    if (dry["materials"][i]!=mat or
                            [tuple(dry["vertices"][k]) for k in dry["faces"][i]]!=points):
                        raise ValueError("Unexpected floor change "+name)
                    i += 1
            if len(dry["faces"])!=i:
                raise ValueError("Duplicate surface")
            verify(dict(original,ground=dry),t,t["protected_through_m"],True)
        boundary = sorted(pair for pair,count in borders.items() if count==1)
        if len(shore)!=len(boundary) or wet!=m["water_faces"]:
            raise ValueError("Water coverage mismatch")
        for obj,(p,q) in zip(shore,boundary):
            if not all(blocked(pos,obj,.01) for pos in (p,q)):
                raise ValueError("Unprotected shore")
        print("Ground and buildings checked",len(m["tiles"]),"water removed",wet,"shore edges",len(shore))


def read_source(path, expected):
    data = path.read_bytes()
    if digest(data)!=expected:
        raise ValueError("Source file changed: "+path.name)
    return json.loads(data)


def check(path):
    world,routes = load(path)
    tests = {name:route["points_m"] for name,route in routes["station"].items()}
    tests.update({name:p for name,p in zip(("Station","Gardens","Imperial","Bayswater"),routes["outside"])})
    for dx in (-3,0,3):
        tests["Arcade "+str(dx)] = [(x+dx,y) for x,y in
            [(-3655.78,-1195.5),(-3655.72,-1191.87),*routes["outside"][0][:2],(-3655.05,-1151)]]
    bridge = [obj["points"] for obj in world.objects if obj["tag"]=="bridge"]
    for f in (.15,.5,.85):
        tests["Bridge "+str(f)] = [[a+(b-a)*f for a,b in zip(p,q)] for p,q in
            [(r[0],r[3]) for r in bridge]+[(bridge[-1][1],bridge[-1][2])]]
    ramp, = [o["points"] for o in world.objects if o["tag"]=="entrance-ramp"]
    centre = [sum(p[i] for p in ramp[:2])/2 for i in range(3)]
    portal = Frame([],centre,xy_angle(*ramp[:2]))
    for s in (-1,1):
        tests["Imperial lane "+str(s)] = [portal.point(s*2.96,y,z) for y,z in [(0,0),(2.66,.96),(11,.96)]]
    for tag,stop in [("museum-stairs",17.25),("tower-steps",2.49),("threshold",1.2)]:
        for i,obj in enumerate(o for o in world.objects if o["tag"]==tag):
            a,b = obj["points"][:2]
            f = Frame([],[(x+y)/2 for x,y in zip(a,b)],xy_angle(a,b))
            tests[tag+" "+str(i+1)] = [f.point(0,y,0)[:2] for y in (-1,stop)]
    start,landing = tests["District west"][:2]
    f = Frame([], [*start[:2],0], xy_angle(start,landing))
    for i in range(2,7):
        y = -3.593+(i+.5)*1.193
        tests["gate "+str(i)] = [f.point(x,y,3.49) for x in (18.8,22.7)]
    tests["second escalator"] = [f.point(x,-17.59,z) for x,z in
                                     [(30,3.49),(31.91,3.49),(67.41,-17.43),(70,-17.43)]]
    for y in (0,8.1):
        for side in (-1,1):
            tests[f"entry {y} side {side}"] = [f.point(x,y+side,0)[:2] for x in (0,15)]
    # Independent negative probes avoid accepting empty layers that leave the routes clear.
    probes = []
    for i in range(10):
        probes.append(("gate",20.656,-3.593+1.193*i,3.49))
    for y in (-5.22,5.22):
        for x in (33,60,118):
            probes.append(("island-edge",x,y,-.21))
    for y in (-24.2,-9.8):
        for x in (36,71,137):
            probes.append(("track-edge",x,y,-17.43))
    for y in (-1.79,1.79,6.31,9.89):
        probes.append(("stair-side",7,y,5.8))
    for y in (-18.45,-16.65,-14.85):
        probes.append(("handrail",49.66,y,-6.97))
    for tag,x,y,z in probes:
        pos = f.point(x,y,z)
        if not any(o["tag"]==tag and blocked(pos,o) for o in world.query(pos)):
            raise ValueError(f"Missing barrier {tag} at {pos}")
    for obj in world.objects:
        if obj["tag"]=="shore" and not blocked(obj["base"],obj):
            raise ValueError("Invalid shoreline barrier")
    print("Barrier probes",len(probes))
    tests.update({k+" return":v[::-1] for k,v in list(tests.items())})
    results = []
    for name,points in tests.items():
        row,errors = world.route(name,points)
        print(row,Counter(e[0] for e in errors) if errors else "",errors[:1] or "")
        results.append(row)
    return results


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package",type=Path)
    parser.add_argument("--csv",type=Path)
    parser.add_argument("--source",type=Path)
    args = parser.parse_args()
    if args.source:
        compare_ground(args.package,args.source)
    results = check(args.package)
    if args.csv:
        with args.csv.open("x") as out:
            writer = csv.DictWriter(out,fieldnames=results[0],lineterminator="\n")
            writer.writeheader()
            writer.writerows(results)
    if any(r["errors"] for r in results):
        raise SystemExit(1)
