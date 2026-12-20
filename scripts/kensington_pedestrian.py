"""Generate a standalone, versioned pedestrian collision package from the street-relief candidate."""
import argparse
import collections
import json
import math
from pathlib import Path
import zipfile

from kensington_collision import digest, validate


def xy_angle(a, b):
    return math.atan2(b[1]-a[1], b[0]-a[0])


def tile(x, y):
    return f"SK_{math.floor(x/128)}_{math.floor(y/128)}"


class Frame:
    """Metre-space, positive local Z up. Only positive-Z deck faces support walking."""
    def __init__(self, layer, anchor=(0, 0, 0), angle=0, owner=""):
        self.layer, self.anchor, self.angle, self.owner = layer, anchor, angle, owner
        self.c, self.s = math.cos(angle), math.sin(angle)

    def point(self, x, y, z):
        u, v, h = self.anchor
        return [u+x*self.c-y*self.s, v+x*self.s+y*self.c, h+z]

    def add(self, tag, **data):
        self.layer.append(dict(tag=tag, owner=self.owner, **data))

    def box(self, tag, x, y, z, w, d, h, a=0):
        if min(w, d, h) <= 0:
            raise ValueError(tag)
        self.add(tag, kind="box", base=self.point(x, y, z), size=[w, d, h], yaw=self.angle+a)

    def wall(self, tag, p, q, z, h=2.4, depth=.14):
        self.box(tag, (p[0]+q[0])/2, (p[1]+q[1])/2, z, math.dist(p, q)+.01, depth, h, xy_angle(p, q))

    def post(self, tag, x, y, z, r, h=2.4):
        self.add(tag, kind="cylinder", base=self.point(x, y, z), radius=r, height=h)

    def quad(self, tag, points):
        self.add(tag, kind="deck", points=[self.point(*p) for p in points])

    def deck(self, tag, x1, x2, y1, y2, z, end=None):
        z2 = z if end is None else end
        self.quad(tag, [(x1,y1,z),(x2,y1,z2),(x2,y2,z2),(x1,y2,z)])


def station(layer, transit):
    paths = transit["paths"]
    start, landing = paths["District west"]["points_m"][:2]
    a = xy_angle(start, landing)
    f = Frame(layer, [*start[:2], 0], a, "South Kensington")
    hall, upper, deep = 3.49, -.21, -17.43
    for name, y in [("District west",0), ("Circle east",8.1)]:
        z = paths[name]["points_m"][0][2]
        mid = (z+hall)/2
        for left, right, h, end in [(3.50,4.53,z,z),(4.53,8.27,z,mid),(8.27,9.65,mid,mid),
                                     (9.65,13.39,mid,hall),(13.39,14,hall,hall)]:
            f.deck("entry", left, right, y-1.79, y+1.79, h, end)
        for s in (-1, 1):
            f.box("stair-side", 9.04, y+s*1.794, 3, 10.1, .138, 6)
    f.deck("booking",14,31.91,-18.98,12.1,hall)
    f.deck("museum",15,18.87,12.1,17.7,hall)
    for x, spans in [(14,[(-19,-1.79),(1.79,6.31),(9.89,12.12)]),
                     (31.03,[(-19,-18.72),(-14.58,-1.756),(1.756,12.1)]),
                     (20.68,[(-19,-3.61),(7.16,12)])]:
        for lo, hi in spans:
            f.wall("hall-barrier",(x,lo),(x,hi),hall)
    for p,q in [((14,-19),(31.91,-19)),((14,12),(15,12)),((18.87,12),(31.91,12)),
                ((15,12),(15,17.7)),((18.87,12),(18.87,17.7)),((15,17.7),(18.87,17.7))]:
        f.wall("hall-wall",p,q,hall)
    for i in range(10):
        y = -3.593+i*1.193
        f.box("gate",20.656,y,hall,1.92,.35,1.1)
        if i not in range(2,8):
            f.box("gate-leaf",20.48,y,hall,.09,.95,1.04)
    for i in range(5):
        f.box("ticket",19.35,11.166-i*1.288,hall,.82,1.12,2.25)
    for x in (17.04,23.861,29.011):
        for y in (-9.54,5.8):
            f.box("column",x,y,hall,.52,.57,2.6)

    f.deck("island-stairs",31.87,40.19,-1.74,1.74,hall,upper)
    # Block under-stair entry. Keep the island accessible on both sides.
    for s in (-1,1):
        f.box("stair-side",36.02,s*1.826,upper-.15,8.43,.165,4.1)
        f.wall("island-edge",(32.42,s*5.22),(119,s*5.22),upper)
        for x in (32.42,118.51):
            f.wall("island-end",(x,s*1.75),(x,s*5.22),upper)
        for i in range(13):
            f.post("platform-column",41.4+6.02*i,s*1.821,upper,.21)
            if i%4!=2 and i%3==1:
                f.box("platform-seat",41.4+6.02*i-2.391,s*.63,upper,2.51,.53,.91)
    f.wall("island-end",(118.51,-1.8),(118.51,1.8),upper)
    f.deck("island",32.42,119,-5.22,5.22,upper)
    for s in (-1,1):
        y = -16.65+s*.94
        f.deck("escalator",31.91,67.41,y-.8,y+.8,hall,deep)
    # Short vertical boxes track the gradient without blocking the street above.
    for y in (-18.45,-16.65,-14.85):
        for i in range(18):
            x = 31.91+35.5*i/18
            f.box("handrail",x+35.5/36,y,hall+(deep-hall)*(i+1)/18-.04,35.5/18+.01,.16,2.21)
    f.deck("lower",67.41,68.84,-18.72,-14.58,deep)
    f.deck("passage",68.84,73.54,-20.6,-13.4,deep)
    f.wall("lower-wall",(73.54,-20.6),(73.54,-13.4),deep)
    for y,z in [(-18.72,-20.6),(-14.58,-13.4)]:
        f.wall("lower-wall",(67.41,y),(68.84,y),deep)
        f.wall("lower-wall",(68.84,y),(68.84,z),deep)
    for edge, inner in [(-24.2,-20.6),(-9.8,-13.4)]:
        f.deck("tube",35,138,min(edge,inner),max(edge,inner),deep)
        f.wall("track-edge",(35,edge),(138,edge),deep)
        for x in (35,138):
            f.wall("tube-end",(x,edge),(x,inner),deep)
        for l,r in [(35,68.84),(73.54,138)]:
            f.wall("tube-wall",(l,inner),(r,inner),deep)
            for j in range(1,int((r-l)/8),2):
                f.box("tube-seat",l+3.994+j*8,inner+math.copysign(.46,edge-inner),deep,2.57,.55,.9)
    # The surveyed grade drops below sea level near the railway. Extend the
    # retaining walls down to the tracks, but stay above the booking passages.
    for side in (-1,1):
        f.wall("cut-rail",(31.76,side*10.23),(123.14,side*10.23),-2,11)
    f.wall("cut-rail",(123.14,-10.23),(123.14,10.23),-2,11)
    rim = [(13.84,-18.98),(31.51,-18.98),(31.51,-19.06),(46.38,-19.06),
           (46.38,-14.35),(31.76,-14.35),(31.76,-10.23)]
    north = [(31.76,10.23),(31.76,12.22),(18.97,12.22),(18.97,17.89),
             (14.95,17.89),(14.95,12.22),(13.84,12.22)]
    for chain in (rim,north):
        for p,q in zip(chain,chain[1:]):
            f.wall("cut-rail",p,q,5.56,3.44)
    for lo,hi in [(-18.98,-1.8),(1.8,6.3),(9.9,12.22)]:
        f.wall("cut-rail",(13.84,lo),(13.84,hi),5.56,3.44)
    return f


def instance(anchors, key):
    row, = [r for r in anchors["objects"] if r[0] == key]
    return row[1], row[2]


def openings(p, q, station_frame):
    # Project the OSM wall onto the station's transverse axis, then subtract both stair mouths.
    def offset(pt):
        x,y,_ = station_frame.anchor
        return (pt[1]-y)*station_frame.c-(pt[0]-x)*station_frame.s
    a,b = offset(p),offset(q)
    if a>b:
        p,q,a,b = q,p,b,a
    if not (a < -1.79 and b > 9.89):
        raise ValueError("Station entry wall changed")
    def point(y):
        return tuple(x+(u-x)*(y-a)/(b-a) for x,u in zip(p,q))
    return [(p,point(-1.79)),(point(1.79),point(6.31)),(point(9.89),q)]


def custom(layer, anchors, streets, station_frame):
    arcade = "Arcade • iron and glass"
    f = Frame(layer,*instance(anchors,arcade),"w101322157")
    for face in anchors["surfaces"][arcade]:
        f.quad("arcade",face)
    for ob, p, a, _, lo, hi in anchors["objects"]:
        key = ob.split(".")[0]
        g = Frame(layer,p,a,"w101322157")
        if key in ("Thurloe • station","Pelham • station"):
            for s in (-1,1):
                g.post("portal",s*1.56,0,-.2,.26,3)
                g.box("jamb",s*4.68,.085,-.5,.83,.91,4)
                g.box("shop",s*7.12,.13,-1,4.15,1.1,5)
        if key in ("Arcade • display","Arcade • greeting cards","Arcade • newsstand"):
            g.box("shop",0,-.09,-1,hi[0]-lo[0],1.8,5)
        if key == "Arcade • western parade":
            g.box("crescent",0,0,-1,hi[0]-lo[0],1.1,5)
    # Open only the pedestrian thresholds. Keep station shells above the underground hall.
    for p,q in zip(streets["arcade"]["coordinates"][0],streets["arcade"]["coordinates"][0][1:]):
        if max(p[0],q[0]) < -3661:
            Frame(layer,owner="w101322157").wall("outer",p,q,5.6,5)
    for owner, ring in [
        ("w101322161",[(-3646.23,-1158.09),(-3624.41,-1159.69),(-3625.26,-1173.56),
                       (-3622.79,-1173.68),(-3623.77,-1186.5),(-3626.66,-1190.32),
                       (-3626.93,-1196.76),(-3636.97,-1195.84),(-3647.8,-1194.17)]),
        ("w867652117",[(-3623.77,-1186.5),(-3621.26,-1188.31),(-3598.12,-1190.02),
                       (-3598.31,-1198.3),(-3624.58,-1196.97),(-3624.28,-1192.38),(-3626.66,-1190.32)])]:
        g = Frame(layer,owner=owner)
        for p,q in zip(ring,ring[1:]+ring[:1]):
            spans = openings(p,q,station_frame) if owner=="w101322161" and q==ring[0] else [(p,q)]
            for left,right in spans:
                g.wall("station-shell",left,right,5.6,5,.28)
    portal = instance(anchors,"Imperial • Portal")
    g = Frame(layer,*portal,"w110085216")
    g.deck("vestibule",-9.2,9.2,-1.82,23.83,.96)
    g.quad("entrance-ramp",[(-9.19,-4.48,0),(9.19,-4.48,0),(9.19,-1.82,.96),(-9.19,-1.82,.96)])
    for s in (-1,1):
        g.box("flank",s*9.15,12,-1,.18,24,5)
        g.box("vestibule-glass",s*5.46,2.05,.96,.1,3.8,3)
        for y in (.22,3.88):
            g.box("sidelight",s*6.7,y,.96,4.97,.16,3)
    for y in (.22,3.88):
        g.box("mullion",0,y,.96,3.5,.16,3)
    g.box("reception",-5.9,7.6,.96,5.55,1.16,1.09)
    g.box("rear",0,19,-2,18.3,.2,6)
    g = Frame(layer,*portal,"w110085223")
    for p,q in [((9.2,0),(47,0)),((47,0),(47,24)),((47,24),(9.2,24))]:
        g.wall("business",p,q,-2,6,.23)
    g = Frame(layer,*instance(anchors,"Queen's Tower"),"w788526940")
    g.box("tower",0,0,-1,13.7,13.7,6)
    for i in range(4):
        f = Frame(layer,g.anchor,g.angle+i*math.pi/2,g.owner)
        # The west approach is 29 cm below the tower datum. Blend the first riser into the surveyed grade.
        toe = (-.12,-.08,-.15,-.28)[i]
        f.quad("tower-steps",[(-2.92,-9.59,toe),(2.92,-9.59,toe),(2.92,-7.27,1.26),(-2.92,-7.27,1.26)])
        f.deck("tower-landing",-2.92,2.92,-7.27,-6.85,1.26)
        for s in (-1,1):
            f.box("tower-base",s*5.3,-7.25,-1,4.8,.9,2.32)
    memorial = instance(anchors,"Albert • terrace and seated figure")
    for i in range(4):
        f = Frame(layer,memorial[0],memorial[1]+i*math.pi/2,"w372965957")
        f.wall("fence",(-23.67,-23.67),(23.67,-23.67),-.6,2.45,.36)
        f.quad("terrace",[(-23.59,-23.59,.06),(23.59,-23.59,.06),(10,-10,4.17),(-10,-10,4.17)])
    f.box("memorial",0,0,-1,20.1,20.1,10)
    for n,x,y in [(958,-1,1),(959,1,-1),(960,1,1),(961,-1,-1)]:
        Frame(layer,*memorial,f"w372965{n}").box("sculpture",18.78*x,18.78*y,-1,4.98,4.98,6.5)

def landmarks(layer, anchors):
    g = Frame(layer,*instance(anchors,"Imperial • Portal"),"Imperial")
    for i in range(13):
        g.post("colonnade",-30+6.4*i,-5.13,-1.48,.31,5)
    for x in (-30,-23.6,-17.2,-10.8):
        g.post("colonnade",x,24.32,-2,.3,5)
    for s in (-1,1):
        for i in range(3):
            g.post("planter",s*(5.957+.938*i),-.397,.96,.37,.69)
    g.box("planter",0,-.306,.96,2.2,.72,.69)
    f = Frame(layer,*instance(anchors,"Sherfield • north side of lawn"),"Sherfield")
    for start,stop in [(-39,-10),(-8,21),(23,47)]:
        for i in range(5):
            f.box("pier",start+1.6+i*(stop-start-3.2)/4,-2.46,-.72,.32,.52,3.4)
    for name,p,a,_,lo,hi in anchors["objects"]:
        key = name.split(".")[0]
        if key not in ("Natural History Museum","Science Museum"):
            continue
        f = Frame(layer,p,a,key)
        if lo[1] < -18:
            f.deck("portico",-8,8,-7.21,-.4,3.28)
            f.quad("museum-stairs",[(-11.96,-18.81,.57),(11.96,-18.81,.57),(8,-7.21,3.28),(-8,-7.21,3.28)])
            for s in (-1,1):
                f.box("planting-bed",s*12.34,-6.31,-2.4,8.83,4.37,6.27)
                f.box("arch-wing",s*6.91,-2.28,2.39,.66,4.07,4)
                f.box("rail",s*3.81,-4.53,3.28,.09,4.88,1)
                for i in range(8):
                    f.box("arch-pier",s*(3.085+i*.479),-.89-i*.446,1.77,.485,.52,5)
        elif lo[1]<-3 and a>1:
            earth = key.startswith("Natural")
            w = 49.8 if earth else 68
            gaps = [(-4,4)] if earth else [(x-1.69,x+1.69) for x in (-16.04,16.04)]
            left = -w/2
            for right,after in gaps+[(w/2,w/2)]:
                f.box("plinth",(left+right)/2,-.56,-2.1,right-left,1.81,3.2)
                left = after
            for l,r in gaps:
                # Retain the shallow outer tread. Without it the Science doors approach the step limit.
                f.deck("outer-tread",l-.185,r+.185,-2.575,-2.14,-.06)
                f.deck("threshold",l,r,-2.14,-.7,.075)
                for s in (-1,1):
                    f.box("door-jamb",(l+r)/2+s*((r-l)/2-.18),-1,-.2,.36,.75,3)
    bridge = "Serpentine • masonry"
    f = Frame(layer,*instance(anchors,bridge),bridge)
    faces = anchors["surfaces"][bridge]
    for i in range(0,len(faces),4):
        x,_,z = faces[i][0]
        u,_,h = faces[i+3][1]
        f.deck("bridge",x,u,-8.96,8.96,z,h)
        for s in (-1,1):
            f.box("parapet",(x+u)/2,8.914*s,min(z,h)-.3,u-x+.01,.49,1.65+abs(z-h))
    return f


def furniture(layer, anchors, north):
    trunks = {"Garden tree","Park • plane tree","London plane • branches"}
    poles = {"lamp","Queensway • street lamp","Exhibition • light mast","Thurloe • steel column",
             "Queensway • Belisha beacon","Thurloe • bollard"}
    for name,p,a,scale,lo,hi in anchors["objects"]:
        key = name.split(".")[0]
        f = Frame(layer,p,a,name)
        if key in trunks:
            f.post("trunk",0,0,-.25,min(.34,max(.13,.21*scale[0])),2.8)
        elif key in poles:
            f.post("pole",0,0,-.15,.105 if key!="Exhibition • light mast" else .17,min(2.8,hi[2]+.15))
        elif key in ("bench","Library • bench","Sheffield • cycle stand","Bayswater • telephone box"):
            f.box("stand" if "stand" in key else "phone" if "telephone" in key else "bench",
                  0,0,-.09,hi[0]-lo[0],hi[1]-lo[1],hi[2]+.09)
        elif key == "Queensway • parked vehicle":
            f.box("vehicle",0,0,-.1,hi[0]-lo[0]-.16,1.91,hi[2]+.1)
        elif key == "Princes Gate • terrace" and hi[0]-lo[0]>3.4:
            f.wall("railing",(lo[0]+1.99,-1.02),(hi[0],-1.02),-.32,1.33,.07)
        elif key in ("Litter bin","Thurloe • tree pot"):
            f.post("bin" if key=="Litter bin" else "pot",0,0,-.1,.32 if key=="Litter bin" else .44,.94)
        elif key in ("Thurloe • coffee","Pelham • repairs","Pelham • bakery"):
            f.box("storefront",0,-.31,-.44,hi[0]-lo[0]-.18,.64,2.8)
    for row in north["walls"]:
        if not row["shops"]:
            continue
        matches = [r for r in anchors["objects"] if r[0].startswith("W2 • ") and row["id"] in r[0]
                   and math.dist(row["xy"],r[1][:2])<.005]
        if len(matches)!=1:
            raise ValueError("Check storefront placement "+row["id"])
        f = Frame(layer,matches[0][1],matches[0][2],row["id"])
        depth = .83 if row["street"] in ("Queensway","Westbourne Grove") else .51
        f.box("storefront",0,-depth/2,-1.5,row["length"]-.05,depth,4.5)


def area(mesh):
    total = 0
    for face in mesh["faces"]:
        a,b,c = [mesh["vertices"][i] for i in face]
        total += abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))/2
    return total


def dry(mesh, edges):
    faces, materials = [], []
    for face,m in zip(mesh["faces"],mesh["materials"]):
        if m != "water":
            faces.append(face)
            materials.append(m)
            continue
        pts = [tuple(mesh["vertices"][i]) for i in face]
        for p,q in zip(pts,pts[1:]+pts[:1]):
            edges[tuple(sorted((p,q)))] += 1
    used = sorted(set(i for face in faces for i in face))
    ids = {i:j for j,i in enumerate(used)}
    return dict(vertices=[mesh["vertices"][i] for i in used],
                faces=[[ids[i] for i in face] for face in faces], materials=materials)


def shoreline(layer, edges, bridge):
    f = Frame(layer,owner="banks")
    for (p,q), count in sorted(edges.items()):
        if count == 2:
            continue
        if count != 1:
            raise ValueError("Nonmanifold water edge")
        # Limit guard height below the footway where the span crosses the bank.
        dx,dy = [(p[i]+q[i])/2-bridge.anchor[i] for i in (0,1)]
        under = abs(dx*bridge.c+dy*bridge.s)<72 and abs(dy*bridge.c-dx*bridge.s)<10
        z = min(p[2],q[2])-.4
        height = max(p[2],q[2])+1.1-z
        if under:
            height = min(height,19.7-z)
        if height>0:
            f.wall("shore",p[:2],q[:2],z,height,.08)


def bounds(shape):
    if shape["kind"]=="deck":
        x,y,_ = zip(*shape["points"])
        return min(x),min(y),max(x),max(y)
    x,y,_ = shape["base"]
    if shape["kind"]=="box":
        w,d,_ = shape["size"]
        c,s = abs(math.cos(shape["yaw"])),abs(math.sin(shape["yaw"]))
        dx,dy = (w*c+d*s)/2,(w*s+d*c)/2
    else:
        dx = dy = shape["radius"]
    return x-dx,y-dy,x+dx,y+dy


def buckets(shape, size, grow=0):
    l,b,r,t = bounds(shape)
    for x in range(math.floor((l-grow)/size),math.floor((r+grow)/size)+1):
        for y in range(math.floor((b-grow)/size),math.floor((t+grow)/size)+1):
            yield x,y


def send(z, name, obj):
    data = json.dumps(obj,allow_nan=False,separators=(",",":"),ensure_ascii=False).encode()
    z.writestr(zipfile.ZipInfo(name),data,compress_type=zipfile.ZIP_DEFLATED)
    return digest(data)


def build(source, base, placements, out):
    if source.resolve() in out.resolve().parents:
        raise ValueError("Keep generated packages outside the survey")
    refs = {}
    def load(name):
        raw = (source/(name+".json")).read_bytes()
        refs[name] = digest(raw)
        return json.loads(raw)
    meta, cut, transit = load("manifest"), load("excavation"), load("transit")
    route = load("route")
    anchors = json.loads(placements.read_bytes())
    if digest((source/"SouthKen.blend").read_bytes()) != anchors["blend"]:
        raise ValueError("Re-export placements after updating the studio")
    if (len(anchors["surfaces"]["Arcade • iron and glass"])!=48 or
            len(anchors["surfaces"]["Serpentine • masonry"])!=144):
        raise ValueError("Check revised bridge and arcade")
    layers = {k:[] for k in ("custom","station","landmarks","furniture","shore")}
    frame = station(layers["station"],transit)
    custom(layers["custom"],anchors,load("streets"),frame)
    if set(meta["custom_models"])!={s["owner"] for s in layers["custom"]}:
        raise ValueError("Custom building list changed")
    bridge = landmarks(layers["landmarks"],anchors)
    furniture(layers["furniture"],anchors,load("north"))
    manifest = dict(version=1, axes=meta["axes"],origin=meta["origin"],crs=meta["crs"],credit=meta["credit"],
                    source=meta["source"], inputs=refs, blend=anchors["blend"], base=digest(base.read_bytes()),
                    custom_models=meta["custom_models"],excavated_m2={},water_faces=0,tiles={},layers={})
    edges = collections.Counter()
    with zipfile.ZipFile(base) as src, zipfile.ZipFile(out,"x") as dst:
        original = json.loads(src.read("street-relief/collision-manifest.json"))
        if original["mode"]!="street-relief" or original["source_manifest_sha256"]!=refs["manifest"]:
            raise ValueError("Regenerate street-relief")
        if [t["tile"] for t in original["tiles"]]!=[t["tile"] for t in meta["tiles"]]:
            raise ValueError("Tile inventory mismatch")
        for t in original["tiles"]:
            key = t["tile"]
            raw = src.read("street-relief/"+key+".collision.json")
            if digest(raw)!=t["sha256"] or digest((source/(key+".json")).read_bytes())!=t["source_sha256"]:
                raise ValueError("Source mismatch "+key)
            block = json.loads(raw)
            g = block["ground"]
            if key in cut["tiles"]:
                edited = cut["tiles"][key]
                validate(edited,block["bounds"],len(edited["faces"]))
                manifest["excavated_m2"][key] = area(g)-area(edited)
                g = edited
            manifest["water_faces"] += g["materials"].count("water")
            block["ground"] = dry(g,edges)
            block["mode"] = "pedestrian"
            manifest["tiles"][key] = send(dst,"tiles/"+key+".json",block)
        removed = manifest["excavated_m2"]
        if set(removed)!={"SK_-29_-10","SK_-28_-10"} or abs(sum(removed.values())-cut["area"])>.01:
            raise ValueError("Incomplete station cut")
        shoreline(layers["shore"],edges,bridge)
        for name, shapes in layers.items():
            index = collections.defaultdict(list)
            for i,shape in enumerate(shapes):
                for x,y in buckets(shape,128,.16):
                    k = f"SK_{x}_{y}"
                    if k in manifest["tiles"]:
                        index[k].append(i)
            if {i for values in index.values() for i in values}!=set(range(len(shapes))):
                raise ValueError("Shape outside survey")
            manifest["layers"][name] = dict(count=len(shapes),tags=collections.Counter(s["tag"] for s in shapes),
                sha256=send(dst,"layers/"+name+".json",dict(shapes=shapes,index=index)))
        manifest["paths"] = send(dst,"paths.json",dict(outside=[d["path"] for d in
            (route,route["park"],route["imperial"],route["bayswater"])],station=transit["paths"]))
        manifest["schema"] = {
            "scope":"Pedestrian only. Replace all old collision tiles. No flight, camera or rooftop queries.",
            "units":"XYZ east/north/AOD metres. UE XYZ = 100 * (north,east,up). Reverse triangle winding when swapping axes.",
            "tiles":"Retain buildings and dry ground. Excavation is baked into the two replacement ground meshes.",
            "layers":"Union indexes of loaded tiles. Deduplicate by layer name and zero-based shape index.",
            "box":"Solid. base is bottom centre. size is full XYZ. yaw in radians CCW about +Z in source axes.",
            "cylinder":"Solid. Vertical from base to base.z + height. radius in metres.",
            "deck":"Walkable. Triangulate ordered points 012 and 023. No extrusion below the walking plane."}
        send(dst,"manifest.json",manifest)
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("source","base","placements","out"):
        parser.add_argument(arg,type=Path)
    m = build(**vars(parser.parse_args()))
    print(m["excavated_m2"],m["water_faces"],{k:v["count"] for k,v in m["layers"].items()})
