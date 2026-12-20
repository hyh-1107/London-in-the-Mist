"""Re-open the actual TMS4 buffers, then test arrivals and walks against a Blender BVH."""
import json
import math
from pathlib import Path
import struct
import sys

from mathutils.bvhtree import BVHTree
from mathutils import Vector
import numpy as np


def check_streets(base,manifest):
    paths=[]
    with (base/'streets.bin').open('rb') as f:
        magic,count=struct.unpack('<4sI',f.read(8))
        assert magic==b'KST1' and 0<count<=5000
        for i in range(count):
            car,n,people,hz=struct.unpack('<IIIf',f.read(16))
            assert car in (0,1) and 8<=n<=8192 and 0<people<=64 and 0<hz<.4
            p=np.fromfile(f,'<f4',n*3).reshape(n,3)
            assert np.isfinite(p).all() and p[:,1].max()<-200000 and p[:,1].min()>-540000
            assert abs(p[:,0]).max()<160000 and abs(p[:,2]).max()<6000
            step=np.linalg.norm(np.roll(p,-1,axis=0)-p,axis=1)
            assert step.max()<130 and abs(step.sum()*hz-(630 if car else 124))<.1
            if not car:
                assert np.linalg.norm(p[:,:2]-p[:,:2].mean(0),axis=1).max()<4800
            paths.append((car,p,people))
        assert not f.read(1)
    assert sum(car for car,_,_ in paths)==3
    assert sum(k for c,_,k in paths if c)==27
    assert sum(k for c,_,k in paths if not c)==8019
    for i in (0,2,3,6):
        for motor in (0,1):
            assert any(np.linalg.norm(p-manifest['stops'][i][:3],axis=1).min()<5000
                       for car,p,_ in paths if car==motor)
    print('Street circuits',count,'people',sum(k for c,_,k in paths if not c),
          'cars',sum(k for c,_,k in paths if c),flush=True)


def check_sight(base,manifest):
    points,indices=[],[]
    for cell in manifest['cells']:
        if np.linalg.norm(np.subtract(cell['origin'][:2],[-117000,-361000]))>26000:continue
        raw=(base/'mesh'/('View'+cell['id']+'.bin')).read_bytes()
        _,n,t,_=struct.unpack_from('<4sIII',raw)
        p=(np.frombuffer(raw,'<f4',3*n,16).reshape(-1,3)+cell['origin'])/100
        f=np.frombuffer(raw,'<i4',3*t,16+12*n).reshape(-1,3)
        indices.extend((f+len(points)).tolist())
        points.extend(p.tolist())
    tree=BVHTree.FromPolygons(points,indices,all_triangles=True)
    failures=[]
    count=0
    for guide in manifest['guides']:
        line=np.asarray(guide['points'])/100
        if guide['name']=='Southken':
            line=line[line[:,0]<-1149]
        elif guide['name'] in ('Imperial','Gardens','Bayswater'):continue
        for a,b in zip(line,line[1:]):
            for height in (.82,1.46):
                start=Vector((a[0],a[1],a[2]+height))
                d=Vector(b-a)
                if tree.ray_cast(start,d.normalized(),d.length)[0] is not None:
                    failures.append((guide['name'],list(np.round(a,2)),height))
                count+=1
    print('Station visible mesh path rays',count,'hits',len(failures),failures[:12],flush=True)
    assert not failures


def check(base):
    manifest = json.loads((base/'district.json').read_text(encoding='utf8'))
    meshes = json.loads((base/'geometry.json').read_text(encoding='utf8'))['meshes']
    cells = manifest['cells']
    assert len(set(c['tile'] for c in cells))==len(cells)==370
    assert sum(len(c['lamps']) for c in cells)==193
    assert all(len(lamp)==8 for c in cells for lamp in c['lamps'])
    origins = {'Foot'+c['id']:c['origin'] for c in cells}
    refs = set(origins)|{'View'+c['id'] for c in cells}
    refs.update(('Motor0','Motor1'))
    for c in cells:
        refs.update(c['kits'])
        for kit,items in c['kits'].items():
            for row in items:
                assert len(row)==10 and abs(math.hypot(*row[3:7])-1)<.0001
    assert len(refs)==len(meshes) and refs=={m['id'] for m in meshes}
    for name,size in [('Normal',4096),('Finish',4096),('Chart',4096)]:
        assert (base/(name+'.bgra')).stat().st_size==size*size*4
    points,indices = [],[]
    setts=approach=0
    for m in meshes:
        raw = (base/'mesh'/(m['id']+'.bin')).read_bytes()
        tag,n,t,ch = struct.unpack_from('<4sIII',raw)
        assert tag==b'TMS4' and t==m['triangles']==sum(s[1] for s in m['materials'])
        walk = m['id'] in origins
        assert walk==m['collision'] and ch==(0 if walk else 3)
        assert len(raw)==16+n*12+t*(12 if walk else 102)
        p = np.frombuffer(raw,'<f4',3*n,16).reshape(-1,3)
        f = np.frombuffer(raw,'<i4',3*t,16+12*n).reshape(-1,3)
        assert np.isfinite(p).all() and f.min()>=0 and f.max()<n
        if walk:
            indices.extend((f+len(points)).tolist())
            points.extend(((p+origins[m['id']])/100).tolist())
        else:
            assert all(s[0] in ('Street','Window') for s in m['materials'])
            uv = np.frombuffer(raw,'<f4',18*t,16+n*12+t*30)
            assert np.isfinite(uv).all()
            code=uv[-6*t:].reshape(-1,6)[:,1]
            # A broken atlas index would draw a black square outside the paving.
            tile=np.where(code>100,code-100,code)
            assert np.all((tile<0)|((tile>=1)&(tile<=36)&(tile==np.round(tile))))
            setts+=np.count_nonzero(code<-39)
            approach+=np.count_nonzero(code>100)
    assert setts and approach
    print('Exhibition Road setts and approaches (triangles)',setts,approach)
    print('Checked',len(refs),'meshes,',len(indices),'collision triangles',flush=True)
    check_streets(base,manifest)
    check_sight(base,manifest)
    tree = BVHTree.FromPolygons(points,indices,all_triangles=True)
    del points,indices

    def floor(x,y,z):
        for dx,dy in ((0,0),(.089,0),(-.089,0),(0,.089),(0,-.089)):
            p,n,_,_ = tree.ray_cast((x+dx,y+dy,z+.284),(0,0,-1),.631)
            if p is not None and abs(n.z)>.591:
                if tree.ray_cast((x,y,p.z+.319),(0,0,1),1.56)[0] is not None:
                    raise ValueError(('headroom',x,y,p.z))
                return p.z
        raise ValueError(('gap',x,y,z))

    for line in Path(__file__).with_name('kensington_visual.cues').read_text().splitlines():
        tokens=line.split()
        if len(tokens)>1 and tokens[1]=='at':
            x,y,z=(float(v)/100 for v in tokens[2:5])
            assert abs(floor(x,y,z)-z)<.02,line
    assert len(manifest['stops'])==9
    mandatory = []
    for x,y,z,_,_ in manifest['stops']:
        def distance(c):
            a,b,r,s = c['bounds']
            u,v = x-c['origin'][0],y-c['origin'][1]
            return math.hypot(max(0,a-u,u-r),max(0,b-v,v-s))
        assert any(distance(c)<1 for c in cells)
        mandatory.append(sum(distance(c)<11500 for c in cells))
        assert abs(floor(x/100,y/100,z/100)-z/100)<.02
    print('9 safe arrivals, mandatory cells by stop',mandatory)
    tests = json.loads((base/'kensington.json').read_text())['tests']
    assert len(tests)==9
    assert manifest['version']==2 and len(manifest['labels'])>10
    assert len(manifest['guides'])==len(tests)
    for guide,(name,route) in zip(manifest['guides'],tests.items()):
        assert guide['name']==name.replace('_',' ').title()
        line = np.asarray(guide['points'])/100.
        assert np.allclose(line[[0,-1]],np.asarray(route['points'])[[0,-1]],atol=.02)
        assert np.linalg.norm(np.diff(line[:,:2],axis=0),axis=1).max()<.101
        for a,b in zip(line,line[1:]):
            assert abs(floor(*b)-b[2])<.03
            mid = (a+b)*.5
            assert abs(floor(*mid)-mid[2])<.28
    # Continue straight from the Tube arrival, following the exit yaw.
    # Reserve room for the sprint, slide and a late interaction on the island.
    origin = tests['district_west']['points'][-1]
    yaw = math.radians(-88.035)
    end = [origin[0]+10*math.cos(yaw),origin[1]+10*math.sin(yaw),origin[2]]
    tests['Island_slide'] = {'points':[origin,end]}
    count,bad = 0,[]
    for name,route in tests.items():
        for sign in (1,-1):
            path = route['points'][::sign]
            z = floor(*path[0])
            try:
                for a,b in zip(path,path[1:]):
                    steps = math.ceil(math.dist(a[:2],b[:2])/.10)
                    for i in range(steps):
                        dx,dy = ((b[k]-a[k])/steps for k in (0,1))
                        x,y = a[0]+dx*i,a[1]+dy*i
                        d = Vector((dx,dy,0))
                        u = d.normalized()
                        for h in (.307,.709,1.077,1.682):
                            for side in (-.145,.145):
                                src = (x-side*u.y,y+side*u.x,z+h)
                                hit = tree.ray_cast(src,u,d.length+(.017 if h<.42 else .17))[0]
                                if hit is not None:
                                    raise ValueError(('wall',src,hit[:]))
                        # Approximate the upright capsule with a stack of radius-15 cm
                        # spheres. This cannot replace the engine's continuous sweep.
                        for level in range(13):
                            centre = (x,y,z+.45+level*(1.18/12))
                            if tree.find_nearest(centre,.15)[0] is not None:
                                raise ValueError(('body',centre))
                        ground = floor(x+dx,y+dy,z)
                        if abs(ground-z)>.2803:
                            raise ValueError(('step',x,y,z,ground))
                        z = ground
                        count += 1
                    if abs(z-b[2])>=.31:
                        raise ValueError(('level',b,z))
            except ValueError as error:
                bad.append((name,sign,str(error)))
    print('Steps',count,'failed traversals',len(bad),bad)
    if bad:
        raise ValueError('Inspect failed traversals')


if __name__=='__main__':
    check(Path(sys.argv[-1]))
