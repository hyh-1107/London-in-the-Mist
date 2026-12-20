"""Export the open Kensington study to ThamesForge TMS4 and a streaming index.

Blender --background --factory-startup --disable-autoexec SouthKen.blend
        --python-exit-code 1 --python scripts/kensington_game.py -- pedestrian.zip OUTPUT
"""
import collections
import hashlib
import json
import math
from pathlib import Path
import struct
import sys
import zipfile

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_kensington_pedestrian import load, read, blocked
from kensington_pedestrian import tile
import kensington_detail as detail
import kensington_streets as streets

ORDER = [1, 0, 2]
SIDE = 4096
# East and north limits for the chart, with a small margin around the cells.
WEST, NORTH, SPAN = -5300, 1600, 3200
PIGMENTS = dict(road=0xd6dfe4, walk=0xfffefc, green=0xc2efd6, water=0x92d9ea,
                ground=0xf7f6f5, plaza=0xf7f1e6, cycle=0xcfd8e0, roof=0xe8e9ed)
V1 = '63a45ceabc956ea7dc56c30dbe0f394225d77c2f815d20083ff25853a7dd38cd'


def chart(canvas, xyz, names):
    # Scan convert in blocks to bound temporary memory even for large park triangles.
    xy = (xyz[:, :, :2] - [WEST, NORTH]) * [SIDE / SPAN, -SIDE / SPAN] - .5
    color = np.array([PIGMENTS.get(n, 0xdddcd5) for n in names], dtype=np.uint32)
    for first in range(0, len(xy), 1024):
        t = xy[first:first+1024]
        lo = np.maximum(0, np.ceil(t.min(axis=1))).astype(int)
        size = np.maximum(0, np.minimum(SIDE, 1+np.floor(t.max(axis=1))).astype(int)-lo)
        count = size[:, 0]*size[:, 1]
        i = np.repeat(np.arange(len(t)), count)
        k = np.arange(len(i)) - (count.cumsum()-count)[i]
        x, y = lo[i, 0]+k%size[i, 0], lo[i, 1]+k//size[i, 0]
        a, b, c = t[i].transpose(1, 0, 2)
        d = np.column_stack((x, y))-a
        def cross(u, v):
            return u[:, 0]*v[:, 1] - v[:, 0]*u[:, 1]
        det = cross(b-a, c-a)
        u, v = cross(d, c-a)*np.sign(det), cross(b-a, d)*np.sign(det)
        ok = (u>=0) & (v>=0) & (u+v<=abs(det)) & (det!=0)
        canvas[y[ok], x[ok]] = color[first+i[ok]]


def street_labels(raw, seen, labels):
    # Keep names out of the texture. The HUD rotates and declutters them at draw time.
    for item in raw['features']:
        name = item.get('name')
        if not name or item['layer']!='road' or len(name)>32:
            continue
        geom = item['geometry']
        if geom['type']!='LineString':
            continue
        pts = np.array(geom['coordinates'])
        dist = np.r_[0,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
        length = dist[-1]
        if length<18:
            continue
        half = min(17,length/2)
        a,c,b = np.stack([np.interp(length/2+np.array([-half,0,half]),dist,v) for v in pts.T],axis=1)
        if np.linalg.norm(b-a)<half*1.85 or np.linalg.norm(c-(a+b)/2)>1.6:
            continue
        if any(math.dist(c,p)<48 for p in seen[name]):
            continue
        seen[name].append(c)
        kind = 1 if item.get('highway') in ('primary','secondary','trunk') else 2
        angle = (math.degrees(math.atan2(a[1]-b[1],b[0]-a[0]))+90)%180-90
        labels.append([name,*map(float,c.round(3)),round(angle,2),kind,
                       round(max(2.5 if kind==1 else 4, 22*len(name)/min(length,120)),2)])


def finish_chart(canvas,trees):
    # Use the same street, park and roof inks as green/highstreet.py.
    for name,edge in [('roof',0xd4d8d9),('water',0x82cedf),('green',0xacdcbc),('road',0xbdc8d1)]:
        mask = canvas==PIGMENTS[name]
        inside = mask.copy()
        for axis in (0,1):
            for shift in (-1,1):
                inside &= np.roll(mask,shift,axis=axis)
        canvas[mask & ~inside] = edge
        if name=='roof':
            shadow = np.roll(mask,(1,1),axis=(0,1)) & ~mask
            canvas[shadow] = 0xe0e2e5
    for e,n in trees:
        u,v = round((e-WEST)*SIDE/SPAN),round((NORTH-n)*SIDE/SPAN)
        if 1<=u<SIDE-1 and 1<=v<SIDE-1:
            canvas[v-1:v+2,u-1:u+2] = 0xb2d7bc


def primitive(shape):
    if shape['kind']=='deck':
        return shape['points'], [[0,1,2], [0,2,3]]
    x,y,z = shape['base']
    if shape['kind']=='cylinder':
        n = 20
        r = shape['radius']/math.cos(math.pi/n)
        ring = [(x+r*math.cos(i*math.tau/n), y+r*math.sin(i*math.tau/n)) for i in range(n)]
        h = shape['height']
    else:
        w,d,h = shape['size']
        c,s = math.cos(shape['yaw']), math.sin(shape['yaw'])
        ring = [(x+i*w*c/2-j*d*s/2, y+i*w*s/2+j*d*c/2)
                for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
    n = len(ring)
    points = [(a,b,k) for k in (z,z+h) for a,b in ring]
    faces = []
    for i in range(n):
        j = (i+1)%n
        faces.extend([[i,j,j+n],[i,j+n,i+n]])
    for i in range(1,n-1):
        faces.extend([[0,i+1,i],[n,n+i,n+i+1]])
    return points,faces


def pixels(img):
    w,h = img.size
    if min(w,h)<512:
        raise ValueError(img.name)
    a = np.empty(w*h*4,'f')
    img.pixels.foreach_get(a)
    a = a.reshape(h,w,4)
    return a.reshape(512,h//512,512,w//512,4).mean(axis=(1,3))


def paint(path):
    # One draw section regardless of the number of brick/stone finishes in a tile.
    atlas = np.zeros((4096,4096,4),np.uint8)
    detail = np.zeros_like(atlas)
    palette = {}
    slot = 0
    for m in sorted(bpy.data.materials, key=lambda m:m.name):
        rgb = np.array(m.diffuse_color[:3])
        nodes = list(m.node_tree.nodes) if m.node_tree else []
        bs = next((n for n in nodes if n.type=='BSDF_PRINCIPLED'),None)
        rough,metal,emit = (.76,0,0) if not bs else (
            bs.inputs['Roughness'].default_value,bs.inputs['Metallic'].default_value,
            bs.inputs['Emission Strength'].default_value if any(bs.inputs['Emission Color'].default_value[:3]) else 0)
        # Negative codes encode solid paint and metal, positive codes select the atlas.
        code = -(1+round(metal*10)+min(.99,rough))
        if emit>0:
            code = -20-min(10,emit)
        scale = m.get('repeat_m',1)
        if 'source' in m and 'repeat_m' in m:
            maps = {n.image.name.split('.')[0].split('_')[-1]:n.image for n in nodes if n.type=='TEX_IMAGE'}
            mix = next(n.inputs[0].default_value for n in nodes if n.type=='MIX_RGB' and n.blend_type=='MIX')
            albedo = (1-mix)*rgb+mix*pixels(maps['Diffuse'])[:,:,:3]
            if m.name in ('green','lawn'):
                albedo *= .14+.86*np.array([.35,.96,.13])
            albedo *= .6+.4*pixels(maps['AO'])[:,:,:1]
            srgb = np.where(albedo<.0031308,12.92*albedo,1.055*albedo**(1./2.4)-.055)
            y,x = divmod(slot,8)
            block = np.s_[y*512:y*512+512,x*512:x*512+512]
            atlas[block] = np.rint(np.dstack((srgb[:,:,::-1],pixels(maps['Rough'])[:,:,0]))*255).clip(0,255)
            normal = pixels(maps['gl'])
            normal[:,:,1] = 1-normal[:,:,1]
            detail[block] = np.rint(normal[:,:,[2,1,0,3]]*255).clip(0,255)
            slot += 1
            code = slot
        # The bespoke Exhibition Road paving is a procedural graph, not a flat swatch.
        if m.name in ('basalt','rose'):
            code = -40 if m.name=='basalt' else -41
        palette[m.name] = [*rgb,code,scale,float(m.name=='float')]
    if not 0<slot<=64:
        raise ValueError('Invalid finish atlas')
    print('Texture tiles',slot,flush=True)
    atlas.tofile(path/'Finish.bgra')
    detail.tofile(path/'Normal.bgra')
    return palette


def array(items, key, n, dtype='f'):
    a = np.empty(len(items)*n,dtype=dtype)
    items.foreach_get(key,a)
    return a.reshape(-1,n)


def visual(mesh, mat, palette):
    mesh.calc_loop_triangles()
    if not len(mesh.loop_triangles):
        return None
    p = array(mesh.vertices,'co',3).astype('d')
    loops = array(mesh.loop_triangles,'loops',3,'i')
    f = array(mesh.loop_triangles,'vertices',3,'i')
    ids = array(mesh.loop_triangles,'material_index',1,'i').ravel()
    palette_rows = np.array([palette[m.name] if m else [.5,.5,.5,-1.7,1,0]
                             for m in mesh.materials] or [[.5,.5,.5,-1.7,1,0]],dtype='f')
    attr = palette_rows[ids]
    uv = (array(mesh.uv_layers.active.data,'uv',2)[loops] if mesh.uv_layers.active
          else p[f,:2]).astype('f')
    uv /= attr[:,None,4:5]
    n = array(mesh.corner_normals,'vector',3)[loops]
    if mat is not None:
        rot = mat[:3,:3]
        p = p@rot.T+mat[:3,3]
        n = n@np.linalg.inv(rot)
        n /= np.maximum(1.e-10,np.linalg.norm(n,axis=-1,keepdims=True))
        if np.linalg.det(rot)<0:
            f,n,uv = f[:,::-1],n[:,::-1],uv[:,::-1]
    return p,f,n,uv,attr


def export(path,name,parts,origin,geometry):
    walk = len(parts[0])==2
    offset,faces = 0,[]
    for row in parts:
        faces.append(np.asarray(row[1],dtype='i')+offset)
        offset += len(row[0])
    p = ((np.concatenate([r[0] for r in parts])-origin)[:,ORDER]*100).astype('<f4')
    f = np.concatenate(faces)
    a,b,c = p[f].transpose(1,0,2)
    keep = np.flatnonzero(np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-7)
    if not np.isfinite(p).all() or not len(keep):
        raise ValueError(name)
    sections = [['Walk',len(keep)]]
    if not walk:
        n,uv,attr = [np.concatenate([r[i] for r in parts]) for i in (2,3,4)]
        keep = keep[np.argsort(attr[keep,5],kind='stable')]
        glass = int(attr[keep,5].sum())
        sections = [[s,count] for s,count in [('Street',len(keep)-glass),('Window',glass)] if count]
    with (path/'mesh'/(name+'.bin')).open('wb') as out:
        out.write(struct.pack('<4sIII',b'TMS4',len(p),len(keep),0 if walk else 3))
        p.tofile(out)
        f[keep].astype('<i4').tofile(out)
        if not walk:
            np.rint(n[keep][:,:,ORDER]*32767).clip(-32767,32767).astype('<i2').tofile(out)
            uv[keep].astype('<f4').tofile(out)
            for k in (0,2):
                np.repeat(attr[keep,None,k:k+2],3,axis=1).astype('<f4').tofile(out)
    geometry.append(dict(id=name,triangles=len(keep),materials=sections,collision=walk,
                         distance=False,proxy=False,nanite=not walk and not glass and len(keep)>1600))
    return p.min(axis=0),p.max(axis=0)

def waypoints(world, routes):
    ic, park, street, w2 = (routes['outside'][i] for i in (2,1,0,3))
    subway = routes['station']['Piccadilly west']['points_m']
    places = [(ic[-2],-98,7), (street[-1],84,24), (street[0],1,5),
              (street[7],-90,8), (park[-1],0,18), (park[0],127,0),
              (w2[16],-9,2), (w2[-1],-95,6), (subway[-1],-88,0)]
    def height(p):
        floors = list(world.floors(p))
        z = max(floors)[0] if len(p)==2 else min(floors,key=lambda f:abs(f[0]-p[2]))[0]
        if any(blocked((*p[:2],z),s) for s in world.query(p)):
            raise ValueError(('Blocked',p))
        return [round(p[1],5),round(p[0],5),round(z,5)]
    stops = [[*[v*100 for v in height(p)],yaw,pitch] for p,yaw,pitch in places]
    tests = {}
    lines = dict(imperial=ic, southken=street, gardens=park, bayswater=w2)
    for name,route in routes['station'].items():
        lines[name.lower().replace(' ','_')] = route['points_m']
    for name,line in lines.items():
        points = list(map(height,line))
        tests[name] = dict(points=points, velocity=155, metres=math.ceil(sum(
            math.dist(a,b) for a,b in zip(points,points[1:]))))
    guides = []
    for name,route in tests.items():
        # Densify against the actual grade, not a straight slope between landmarks.
        path = [route['points'][0]]
        for a,b in zip(route['points'],route['points'][1:]):
            steps = math.ceil(math.dist(a[:2],b[:2])/.10)
            for i in range(1,steps+1):
                x,y = (a[k]+(b[k]-a[k])*i/steps for k in (0,1))
                last = path[-1][2]
                h = max(z for z,_ in world.floors((y,x)) if abs(z-last)<=.2803)
                path.append((x,y,h))
        guides.append(dict(name=name.replace('_',' ').title(),
                           points=[[round(v*100,3) for v in p] for p in path]))
    return stops,tests,guides


def main(source, path):
    if hashlib.sha256(source.read_bytes()).hexdigest()!=V1:
        raise ValueError('Expected Kensington-pedestrian-v1')
    z = zipfile.ZipFile(source)
    meta = json.loads(z.read('manifest.json'))
    if hashlib.sha256(Path(bpy.data.filepath).read_bytes()).hexdigest()!=meta['blend']:
        raise ValueError('Visual model and pedestrian package differ')
    (path/'mesh').mkdir(parents=True,exist_ok=True)
    world,routes = load(source)
    stops,tests,guides = waypoints(world,routes)
    labels,seen,trees = [],collections.defaultdict(list),[]
    del world
    print('Spawns',stops,flush=True)
    chart_data = np.full((SIDE,SIDE),0xe0e7e6,dtype=np.uint32)
    shapes = collections.defaultdict(list)
    for name,layer in meta['layers'].items():
        data = read(z,'layers/'+name+'.json',layer['sha256'])
        for shape in data['shapes']:
            if shape['tag']=='trunk':
                trees.append(shape['base'][:2])
            points,faces = primitive(shape)
            key = tile(*np.mean(points,axis=0)[:2])
            if key not in meta['tiles']:
                key = next((k for k in meta['tiles'] if k in data['index'] and
                            any(data['shapes'][i] is shape for i in data['index'][k])),None)
            if key is None:
                raise ValueError(shape)
            shapes[key].append((points,faces))

    palette = paint(path)
    graph = bpy.context.evaluated_depsgraph_get()
    objs = collections.defaultdict(list)
    lamps = collections.defaultdict(list)
    for o in bpy.context.scene.objects:
        if o.type=='LIGHT' and o.data.type=='AREA' and not o.hide_render:
            v = o.matrix_world.translation
            light = o.data
            lamps[tile(v.x,v.y)].append([v.y*100,v.x*100,v.z*100,*light.color,
                                         light.energy,light.get('dusk',light.energy)])
        if o.type not in ('MESH','FONT') or o.hide_render:
            continue
        key = next((c.name for c in o.users_collection if c.name in meta['tiles']),None)
        if not key:
            key = tile(*o.matrix_world.translation[:2])
        if key not in meta['tiles']:
            raise ValueError((key,o.name))
        objs[key].append(o)
    shared,geometry,cells = {},[],[]
    # Use the same taxi and saloon as Queensway. Remove the authored parking slope.
    for i,label in enumerate(('Queensway • parked vehicle','Queensway • parked vehicle.001')):
        motor=visual(bpy.data.objects[label].data,None,palette)
        pts=motor[0]
        left,right=pts[pts[:,0]<-1],pts[pts[:,0]>1]
        slope=(right[:,2].min()-left[:,2].min())/3.058
        pts[:,2]-=pts[:,0]*slope
        pts[:,2]-=pts[:,2].min()
        export(path,'Motor%d'%i,[motor],np.zeros(3),geometry)
    for j,(key,sha) in enumerate(meta['tiles'].items()):
        t = read(z,'tiles/'+key+'.json',sha)
        raw = Path(bpy.data.filepath).with_name(key+'.json').read_bytes()
        if hashlib.sha256(raw).hexdigest()!=t['source_sha256']:
            raise ValueError('Street vector source mismatch '+key)
        street_labels(json.loads(raw),seen,labels)
        origin = np.array(t['ue_center_cm'])[ORDER]/100.
        group = collections.defaultdict(list)
        walk,scene = [],[]
        for layer in ('ground','buildings'):
            m = t[layer]
            if not m['faces']:
                continue
            walk.append((m['vertices'],[(f[0],f[i-1],f[i]) for f in m['faces'] for i in range(2,len(f))]))
        if key=='SK_-31_-4':
            scene.append(detail.hall(palette))
        if key in ('SK_-29_-8','SK_-29_-9'):
            scene.append(detail.street_details(key,t['ground'],palette))
        for o in objs[key]:
            if o.type=='MESH' and o.data.users>1:
                if o.data.name not in shared:
                    part = visual(o.data,None,palette)
                    mid = 'Kit%03d'%len(shared)
                    export(path,mid,[part],np.zeros(3),geometry)
                    shared[o.data.name] = mid
                v,q,s = o.matrix_world.decompose()
                group[shared[o.data.name]].append([v.y*100,v.x*100,v.z*100,-q.y,-q.x,-q.z,q.w,s.y,s.x,s.z])
                continue
            obj = o.evaluated_get(graph)
            mesh = obj.to_mesh() if o.type=='FONT' else obj.data
            part = visual(mesh,np.array(obj.matrix_world),palette)
            # The same stones are also used on lamp bases. Pattern only the boulevard.
            if part and not o.name.startswith('Exhibition • setts'):
                attr = part[4]
                attr[attr[:,3]<=-40,3] = -1.76
            if part:
                if o.name in (key+'_ground',key+'_buildings'):
                    ids = array(mesh.loop_triangles,'material_index',1,'i').ravel()
                    names = np.array([m.name for m in mesh.materials])[ids]
                    mask = names!='wall'
                    chart(chart_data,part[0][part[1][mask]],names[mask])
                    if key in ('SK_-31_-3','SK_-31_-4') and o.name.endswith('_buildings'):
                        part=detail.remove_hall_shell(part,names)
                    if o.name.endswith('_ground'):
                        detail.street_finish(part,names)
                scene.append(part)
            if o.type=='FONT':
                obj.to_mesh_clear()
        tag = '%03d'%j
        # Translucent panes must not disable Nanite on an entire street.
        if any(np.any(r[4][:,5]) for r in scene):
            def subset(flag):
                for row in scene:
                    mask = row[4][:,5]==flag
                    if mask.any():
                        idx,tri = np.unique(row[1][mask],return_inverse=True)
                        yield (row[0][idx],tri.reshape(-1,3),*(v[mask] for v in row[2:]))
            export(path,'Glass'+tag,list(subset(1)),origin,geometry)
            group['Glass'+tag].append([*t['ue_center_cm'],0,0,0,1,1,1,1])
            scene = list(subset(0))
        ranges = [export(path,'View'+tag,scene,origin,geometry),
                  export(path,'Foot'+tag,walk+shapes[key],origin,geometry)]
        # Retain owners until all their geometry is out of range, including cross-cell walls.
        lo = np.minimum(ranges[0][0],ranges[1][0])[:2]
        hi = np.maximum(ranges[0][1],ranges[1][1])[:2]
        cells.append(dict(lamps=lamps.pop(key,[]),id=tag,tile=key,origin=t['ue_center_cm'],bounds=[*map(float,lo),*map(float,hi)],
                          kits={k:np.round(v,8).tolist() for k,v in group.items()}))
        if j%50==0:
            print('Cells',j,len(geometry),flush=True)
    if lamps:
        raise ValueError(list(lamps))
    print('Labels, trees, knots',len(labels),len(trees),sum(len(g['points']) for g in guides))
    assert len(trees)==2395
    finish_chart(chart_data,trees)
    (chart_data|0xff000000).astype('<u4').tofile(path/'Chart.bgra')
    def write(file,data):
        (path/file).write_text(json.dumps(data,ensure_ascii=False,separators=(',',':')),encoding='utf8')
    streets.bake(path,Path(bpy.data.filepath).parent,cells,guides)
    write('geometry.json',dict(meshes=geometry))
    write('district.json',dict(version=2,labels=sorted(labels,key=lambda p:p[4]),guides=guides,credit=meta['credit'],collision=V1,blend=meta['blend'],cells=cells,stops=stops))
    write('kensington.json',dict(tests=tests))
    print('Assets',len(geometry),'triangles',sum(m['triangles'] for m in geometry),
          'instances',sum(len(v) for c in cells for v in c['kits'].values()),flush=True)


if __name__=='__main__':
    main(*map(Path,sys.argv[sys.argv.index('--')+1:]))
