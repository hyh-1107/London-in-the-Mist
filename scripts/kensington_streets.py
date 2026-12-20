"""Bake street motion against the shipped walk surfaces in Blender. East, north, up in metres."""
from pathlib import Path
import json
import math
import struct

from mathutils.bvhtree import BVHTree
import numpy as np


def sampled(line, step):
    p = np.array(line, dtype=float)
    length = np.r_[0., np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
    t = np.linspace(0.,length[-1],max(2,math.ceil(length[-1]/step)+1))
    return np.column_stack([np.interp(t,length,a) for a in p.T])


def loop(line, left, step):
    # Arc length resampling keeps speed continuous through tile boundaries.
    p = sampled([*line,line[0]],.35)[:-1]
    for radius in (4,7,9) if left>1 else (1,2):
        p = sum(np.roll(p,i,axis=0) for i in range(-radius,radius+1))/(2*radius+1)
    v = np.roll(p,-1,axis=0)-np.roll(p,1,axis=0)
    p += left*np.column_stack((-v[:,1],v[:,0]))/np.maximum(.001,np.linalg.norm(v,axis=1)[:,None])
    return sampled(np.vstack((p,p[0])),step)[:-1]


def street_world(folder,cells):
    points,faces = [],[]
    for cell in cells:
        raw = (folder/'mesh'/('Foot'+cell['id']+'.bin')).read_bytes()
        _,n,t,_ = struct.unpack_from('<4sIII',raw)
        p = np.frombuffer(raw,'<f4',3*n,16).reshape(-1,3)
        f = np.frombuffer(raw,'<i4',3*t,16+12*n).reshape(-1,3)
        faces.extend((f+len(points)).tolist())
        points.extend(((p+cell['origin'])[:,[1,0,2]]/100).tolist())
    return BVHTree.FromPolygons(points,faces,all_triangles=True)


def bake(folder,source,cells,guides):
    tree = street_world(folder,cells)
    def ground(p, radius=.32):
        x,y=p
        hit,n,_,_=tree.ray_cast((x,y,55),(0,0,-1),58)
        if hit is None or abs(n.z)<.92 or hit.z>40:
            return None
        z=hit.z
        # Reject walls, trees, benches and raised platforms on the swept path.
        for height in (.65,1.38):
            if tree.find_nearest((x,y,z+height),min(radius,height-.08))[0] is not None:
                return None
        return (x,y,z)
    paths=[]
    def add(points,vehicle=False):
        xyz=np.asarray(points)
        length=np.linalg.norm(np.roll(xyz,-1,axis=0)-xyz,axis=1).sum()
        speed=6.3 if vehicle else 1.24
        count=max(1,round(length/(93 if vehicle else 20)))
        paths.append((int(vehicle),count,speed/length,xyz[:,[1,0,2]]*100))
    for i,line in enumerate(json.loads(Path(__file__).with_name('kensington_circuits.json').read_text())):
        lane=loop(line,1.43,.75)
        # Shift gently toward the centre past kerbside objects and parked vehicles.
        for x,y,shift,width in [(-4033,-734,-1.16,12),(-4624,767,-1.4,42),(-4596,655,-1.4,20)]:
            d=np.linalg.norm(lane-[x,y],axis=1)
            v=np.roll(lane,-1,axis=0)-np.roll(lane,1,axis=0)
            left=np.column_stack((-v[:,1],v[:,0]))/np.linalg.norm(v,axis=1)[:,None]
            lane+=left*(shift*np.exp(-(d/width)**4))[:,None]
        path=[ground(p,.98) for p in lane]
        bad=[j for j,p in enumerate(path) if p is None]
        if bad:
            print('Blocked motor lane',i,len(bad),lane[bad[:5]],flush=True)
            continue
        if np.max(abs(np.diff([p[2] for p in path+[path[0]]])))>.21:
            print('Steep motor lane',i,flush=True)
            continue
        add([(x,y,z+.05) for x,y,z in path],True)
    seen=set()
    def walkers(line):
        # Keep each loop within the original pavement grid's 48 m radius.
        if len(line)<2 or math.dist(line[0],line[-1])<14:return
        pts=sampled(line,.8)
        for start in range(0,len(pts)-16,82):
            p=pts[start:start+83]
            v=np.gradient(p,axis=0)
            side=np.column_stack((-v[:,1],v[:,0]))/np.maximum(.001,np.linalg.norm(v,axis=1)[:,None])
            legs=np.stack((p+.32*side,p-.32*side),axis=1)
            run=[]
            def publish():
                if len(run)<18:return
                centre=np.mean(run,axis=(0,1))
                cell=tuple(np.floor(centre[:2]/22))
                if cell in seen:return
                seen.add(cell)
                a,b=zip(*run)
                add([*a,*reversed(b)])
            for pair in legs:
                q=[ground(u) for u in pair]
                if any(u is None for u in q) or abs(q[0][2]-q[1][2])>.11 or (
                        run and any(abs(a[2]-b[2])>.16 for a,b in zip(run[-1],q))):
                    publish()
                    run=[]
                else:run.append(q)
            publish()
    for guide in guides[:4]:
        walkers([(p[1]/100,p[0]/100) for p in guide['points'][::15]])
    for cell in cells:
        raw=json.loads((source/(cell['tile']+'.json')).read_bytes())
        for f in raw['features']:
            if f['layer']=='walk' and f['geometry']['type']=='LineString' and f.get('access') not in ('private','no'):
                walkers(f['geometry']['coordinates'])
    with (folder/'streets.bin').open('wb') as out:
        out.write(struct.pack('<4sI',b'KST1',len(paths)))
        for car,count,hz,p in paths:
            out.write(struct.pack('<IIIf',car,len(p),count,hz))
            p.astype('<f4').tofile(out)
    print('Street circuits, cars, pedestrians',len(paths),sum(c for v,c,*_ in paths if v),
          sum(c for v,c,*_ in paths if not v),flush=True)
