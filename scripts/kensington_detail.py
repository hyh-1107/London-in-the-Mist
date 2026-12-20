"""Additional visual sections for the street export. Never edit the walk mesh."""
import math
from math import sin,cos,pi,tau

import numpy as np


class Panels:
    def __init__(self, palette):
        self.palette=palette
        self.triangles=[]
        self.finish=[]

    def face(self, mat, *pts):
        for i in range(2,len(pts)):
            self.triangles.append((pts[0],pts[i-1],pts[i]))
            self.finish.append(mat)

    def part(self):
        p=np.asarray(self.triangles)
        n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
        n/=np.maximum(1.e-10,np.linalg.norm(n,axis=1))[:,None]
        a=np.asarray([self.palette[k] for k in self.finish],dtype='f')
        # Orient metre UVs on the dominant plane for vertical piers and horizontal sills.
        dim=np.argmax(abs(n),axis=1)[:,None]
        uv=np.stack((np.where(dim==0,p[:,:,1],p[:,:,0]),np.where(dim==2,p[:,:,1],p[:,:,2])),axis=-1)
        uv/=a[:,None,4:5]
        uv-=np.floor(uv[:,:1])
        return p.reshape(-1,3),np.arange(p.size//3).reshape(-1,3),np.repeat(n[:,None,:],3,axis=1),uv,a


def hall(palette):
    # OSM w372860405, local axes measured from the four porches. Heights are
    # estimated from the DSM. Five stages and opening types follow list 1217742.
    m=Panels(palette)
    def pos(x,y,z):
        return (-3897.47+x*cos(.143)-y*sin(.143),-417.2+y*cos(.143)+x*sin(.143),z+18.39)
    bays=64
    def circle(a,z,r=0):
        t=a*tau/bays
        return pos((38.88+r)*cos(t),(43.92+r)*sin(t),z)
    def panel(fn,mat,a,b,lo,hi,d):
        m.face(mat,fn(a,lo,d),fn(b,lo,d),fn(b,hi,d),fn(a,hi,d))
    def window(fn,c,w,base,top,rise):
        panel(fn,'night',c-w,c+w,base,top,.085)
        panel(fn,'portland',c-w-.045,c+w+.045,base-.18,base,.18)
        for x in (-1,1):
            panel(fn,'ivory',c+x*w-.024,c+x*w+.024,base,top,.15)
        for x in (-.5,0,.5):
            panel(fn,'bronze',c+w*x-.01,c+w*x+.01,base,top,.135)
        panel(fn,'bronze',c-w,c+w,top-.88,top-.81,.14)
        if not rise:
            panel(fn,'ivory',c-w-.04,c+w+.04,top,top+.24,.17)
            return
        def arc(t,outer):
            return fn(c+(w+outer*.058)*cos(t),top+(rise+outer*.24)*sin(t),.14)
        for j in range(12):
            a,b=pi*j/12,pi*(j+1)/12
            m.face('night',fn(c,top,.08),arc(a,0),arc(b,0))
            m.face('ivory' if j%3 else 'sand',arc(a,0),arc(a,1),arc(b,1),arc(b,0))
    for k in range(bays):
        for z,t,d,mat in [(-5,1.6,0,'stone'),(1.6,22.7,0,'brick'),(5.4,5.88,.17,'portland'),
                (10.3,10.87,.18,'ivory'),(17.9,18.35,.18,'ivory'),(18.5,20.83,.06,'terra'),
                (21,21.36,.19,'portland'),(22.28,22.78,.26,'ivory')]:
            panel(circle,mat,k,k+1,z,t,d)
        # Recessed glazing, buff piers and a simplified polychrome frieze.
        window(circle,k+.5,.255,1.9,4,.92)
        window(circle,k+.5,.305,6.34,9.45,0)
        window(circle,k+.5,.315,11.13,15.75,1.47)
        panel(circle,'portland',k-.058,k+.058,5.8,17.85,.19)
        for z in (5.84,10.98,17.53):
            panel(circle,'ivory',k-.099,k+.099,z,z+.32,.26)
        for j in range(4):
            x=k+.125+j*.25
            m.face(('sand','honey','ivory','ochre')[j],circle(x-.11,18.75,.12),
                   circle(x+.11,18.75,.12),circle(x+.043,20.2,.12),circle(x-.043,20.2,.12))
            panel(circle,'bath',x-.034,x+.034,20.28,20.55,.125)
        def roof(a,t,h=0):
            phi=pi*.5*t
            return pos(39.15*cos(phi)*cos(a*tau/bays),44.2*cos(phi)*sin(a*tau/bays),
                       22.75+17.6*sin(phi)+h)
        for j in range(14):
            s,t=j/14,(j+1)/14
            m.face('rooflead' if j<2 else 'smoke',roof(k,s),roof(k+1,s),roof(k+1,t),roof(k,t))
            m.face('iron',roof(k-.022,s,.09),roof(k+.022,s,.09),roof(k+.022,t,.09),roof(k-.022,t,.09))
            if j in (2,5,8,11):
                m.face('iron',roof(k,s,.06),roof(k+1,s,.06),roof(k+1,s+.005,.06),roof(k,s+.005,.06))
    for i in range(4):
        angle=i*pi/2
        def port(x,z,d):
            r=(45.5 if i%2==0 else 50.55)+d
            return pos(r*cos(angle)-x*sin(angle),r*sin(angle)+x*cos(angle),z)
        panel(port,'brick',-8,8,-5,18.4,0)
        for x in (-8,8):
            m.face('brick',port(x,-5,-10),port(x,-5,0),port(x,18.4,0),port(x,18.4,-10))
        m.face('rooflead',port(-8,18.4,-10),port(-8,18.4,0),port(8,18.4,0),port(8,18.4,-10))
        for z in (5.1,10.38,17.95):
            panel(port,'portland',-8.1,8.1,z,z+.44,.24)
        for x in (-5,0,5):
            window(port,x,1.59,-1,3.2,1.6)
            window(port,x,1.36,6.3,9.64,0)
            window(port,x,1.49,11,15.53,1.54)
        for x in (-7.5,-2.5,2.5,7.5):
            panel(port,'ivory',x-.26,x+.26,-1,17.94,.2)
    return m.part()


def remove_hall_shell(part,names):
    # The old landmark is a DSM cap and walls, split over two tiles.
    p,f,n,uv,a=part
    q=p[f].mean(axis=1)-[-3897.47,-417.2,0]
    x,y=abs(q[:,0]*cos(.143)+q[:,1]*sin(.143)),abs(q[:,1]*cos(.143)-q[:,0]*sin(.143))
    mask=((x/40)**2+(y/45)**2<1.02)|((x<47)&(y<9.5))|((y<52)&(x<9.7))
    keep=~(np.isin(names,['landmark','stone'])&mask)
    return p,f[keep],n[keep],uv[keep],a[keep]


def street_finish(part,names):
    # Preserve the excavated ground itself. Only change the surface used by the
    # footway and highway triangles where the shared paving continues past the study.
    p,f,n,uv,a=part
    xy=p[f,:2]
    x,y=xy.mean(axis=1).T
    across=x+3671.55+(y+627)*.146
    pick=(abs(across)<26)&(y< -330)&(y> -1138)&np.isin(names,['ground','plaza','walk','road'])
    # Mark the old texture index as an eligible ground tile, so paving can be
    # clipped per pixel at junctions rather than exposing clipped triangle edges.
    a[pick,3]+=100


def street_details(key,mesh,palette):
    from mathutils.bvhtree import BVHTree
    from random import Random
    tree=BVHTree.FromPolygons(mesh['vertices'],mesh['faces'],all_triangles=True)
    out=Panels(palette)
    def xyz(p,z):
        hit=tree.ray_cast((*p,60),(0,0,-1),65)[0]
        if hit is None:raise ValueError(('No road surface',key,p))
        return (p[0],p[1],hit.z+z)
    def stripe(p,q,width,colour):
        a,b=np.asarray(p),np.asarray(q)
        d=b-a
        side=np.array([-d[1],d[0]])*(width/2/math.hypot(*d))
        pieces=math.ceil(math.hypot(*d)/.48)
        for j in range(pieces):
            u,v=a+d*j/pieces,a+d*(j+1)/pieces
            out.face(colour,*(xyz(t,.021) for t in (u-side,v-side,v+side,u+side)))
    if key=='SK_-29_-9':
        # Marked crossing at Thurloe Place, OSM node 5146303890.
        centre=np.array([-3683.34,-1108.62])
        along=np.array([.741,.671])
        for j in range(-3,4):
            p=centre+j*1.025*np.array([-.671,.741])
            stripe(p-along*1.66,p+along*1.66,.53,'ivory')
    else:
        # Dotted pedestrian limits at Cromwell Road. Split at the refuge.
        for a,b in [((-3627.46,-988.83),(-3626.19,-997.04)),((-3625.91,-998.81),(-3624.83,-1005.81)),
                    ((-3604.14,-996.07),(-3603.49,-1002.29)),((-3594.81,-984.35),(-3593.86,-991.82))]:
            d=np.subtract(b,a)
            for j in range(1,16):
                for side in (-1,1):
                    p=a+d*j/16+side*np.array([1.68,.24])
                    stripe(p,p+d*.018,.14,'ivory')
        # Low planting in the surveyed East Garden beds, clear of the corner entrance.
        rng=Random(934)
        for j in range(330):
            x,y=rng.uniform(-3708,-3643),rng.uniform(-983,-945)
            idx=tree.ray_cast((x,y,60),(0,0,-1),65)[2]
            if idx is None or mesh['materials'][idx]!='green':continue
            if abs(y+971-.16*(x+3654))<2.1 or x> -3643-.15*(y+978):continue
            q=np.array([x,y])
            for k in range(7):
                phi=k*tau/7+rng.random()*.3
                u=np.array([cos(phi),sin(phi)])
                w=np.array([-u[1],u[0]])*.085
                r=rng.uniform(.12,.33)
                a=xyz(q,.01)
                mid=xyz(q+u*r*.42,r*.71)
                end=xyz(q+u*r,r*.85)
                out.face('green',a,(*np.add(mid[:2],w),mid[2]),end,(*np.subtract(mid[:2],w),mid[2]))
    return out.part()
