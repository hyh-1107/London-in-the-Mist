#pragma once
// Portable narrow phase shared with offline sweeps. Centimetres, bike-local X forward.
// Uses the actual non-HLOD city triangles. No physics actors, scene-wide overlap
// queries, per-frame allocations or mesh copies. Handles mirrored instances.
#include "ThamesSupport100.h"
namespace ThamesLane104
{
using namespace ThamesDeck;
inline float Smaller(float a,float b){return a<b?a:b;}
inline float Larger(float a,float b){return a>b?a:b;}
inline V Abs3(V v){return {std::abs(v.x),std::abs(v.y),std::abs(v.z)};}
inline V Low(V a,V b){return {Smaller(a.x,b.x),Smaller(a.y,b.y),Smaller(a.z,b.z)};}
inline V High(V a,V b){return {Larger(a.x,b.x),Larger(a.y,b.y),Larger(a.z,b.z)};}
struct Area
{
    V lo,hi;
    bool Over(const Node& b)const{
        return !(lo.x>b.hi.x||lo.y>b.hi.y||lo.z>b.hi.z||hi.x<b.lo.x||hi.y<b.lo.y||hi.z<b.lo.z);
    }
    Area Inverse(const Pose& p)const{
        const V scale=p.ReverseScale(),c=p.Inverse((lo+hi)*.5f-p.loc)*scale;
        const V e=(hi-lo)*.5f;
        const V size=(Abs3(p.Inverse({e.x,0,0}))+Abs3(p.Inverse({0,e.y,0}))+Abs3(p.Inverse({0,0,e.z})))*Abs3(scale);
        return {c-size,c+size};
    }
};
template<class F> inline void Overlap(const Node* nodes,U count,const Area& bounds,F&& fn)
{
    U stack[64]={0};int top=1;
    while(top){
        U i=stack[--top];if(i>=count)continue;
        const Node& b=nodes[i];if(!bounds.Over(b))continue;
        if(b.second&End)fn(b);
        else if(top<62&&b.first>i&&b.second>i){stack[top++]=b.first;stack[top++]=b.second;}
    }
}
struct Pad
{
    V c,e;
    void Set(float x0,float x1,float side,float low,float high){
        c={.5f*(x0+x1),0,.5f*(low+high)};
        e={.5f*(x1-x0),side,.5f*(high-low)};
    }
};
struct Slab
{
    V step;
    float first=-1.e20f,last=1.f;
    float embed=1.e20f;
    bool entering=false;
    V plane{},shallow{};
    // Intersect the time intervals on all separating axes. A touch parallel to a
    // surface is free. From interpenetration only allow motion that isn't deeper.
    bool Limit(float low,float high,float delta,float len2,V axis={0,0,1})
    {
        if(len2<1.e-11f)return true;
        if(low<=0.f&&high>=0.f){
            const bool atMin=-low<=high;
            const float d=atMin?-low:high;
            if(d*d<embed*len2){
                embed=d*d/len2;
                entering=atMin?delta>0.f:delta<0.f;
                shallow=axis*(atMin?-1.f:1.f);
            }
        }
        if(delta*delta<1.e-9f*len2)return low<=0.f&&high>=0.f;
        float a=low/delta,b=high/delta;
        if(Smaller(a,b)>first){first=Smaller(a,b);plane=axis*(delta>0.f?-1.f:1.f);}
        last=Smaller(last,Larger(a,b));
        return last>=0.f&&last>=first&&first<=1.f;
    }
    bool Range(V axis,const Pad& p,V a,V b,V c)
    {
        const float x=axis.dot(a-p.c),y=axis.dot(b-p.c),z=axis.dot(c-p.c);
        const float width=Abs3(axis).dot(p.e);
        return Limit(Smaller(x,Smaller(y,z))-width,Larger(x,Larger(y,z))+width,axis.dot(step),axis.dot(axis),axis);
    }
    bool Edges(V e,const Pad& p,V a,V b,V c)
    {
        return Range({0,e.z,-e.y},p,a,b,c)&&Range({-e.z,0,e.x},p,a,b,c)&&Range({e.y,-e.x,0},p,a,b,c);
    }
    bool Touch(bool test)const{return last>=0.f&&(test||first>=0.f||entering);}
};
struct Sweep
{
    V from,fwd,side,step,worldStep;
    V outward{};
    Pad pads[5];
    float tilt=0.f,limit=1.01f,margin=0.f;
    int which=0,kind=0,key=-1;
    U model=0,tier=0,facet=0;
    bool test=false;
    float travel=0.f,clearance=0.f;
    Sweep(V start,V direction,V movement,float slope,bool occupied,int bike,float back,float backR,float front,float frontR,float rise):
        from(start),fwd(direction),side{-fwd.y,fwd.x,0},worldStep(movement),tilt(slope),test(occupied)
    {
        travel=movement.dot(fwd);
        step={travel,movement.dot(side),movement.z-tilt*travel};
        const float rim=Smaller(34.f,frontR);
        // Tyres, frame/crank, bars (including cargo) and shoulders have separate footprints.
        // The supporting tread is resolved by Treads100. A kerb lip is not a wall.
        pads[0].Set(front-frontR*.71f,front+frontR,8.4f,Smaller(30.f,rim+3.f),1.79f*frontR+2.f);
        pads[1].Set(back-backR,back+backR*.75f,bike==4?27.f:8.4f,Smaller(30.f,backR+6.f),1.81f*backR+5.f);
        pads[2].Set(back-3.f,front,16.8f,33.f,81.f+rise*.32f);
        pads[3].Set(15.f,bike==6?84.f:front+3.f,bike==3?24.f:30.f,71.f+rise*.42f,111.f+rise*.66f);
        pads[4].Set(-23.f,35.f,23.7f,77.f+rise*.5f,156.f+rise);
    }
    V Map(V position) const {
        const V d=position-from;const float x=d.dot(fwd);return {x,d.dot(side),d.z-tilt*x};
    }
    bool Store(const Slab& h,int band,int what,int id)
    {
        if(!h.Touch(test))return false;
        const float t=Larger(0.f,h.first);
        if(t>=limit)return false;
        const V n=h.first<0.f?h.shallow:h.plane;
        outward=fwd*(n.x-tilt*n.z)+side*n.y;
        which=band;kind=what;key=id;limit=t;clearance=std::sqrt(h.embed);return true;
    }
    // Visible people are upright moving columns. The sweep also covers a fast
    // jump or a short reverse stroke between any two snapshots of the crowd.
    void Person(V origin,float radius,float height,int id,int type=1)
    {
        const V q=Map(origin);
        for(int i=0;i<5;++i){
            const Pad& p=pads[i];Slab h{step};
            const V v=q-p.c;
            const float x=p.e.x+radius, y=p.e.y+radius;
            if(!h.Limit(v.x-x,v.x+x,step.x,1.f,{1,0,0})||!h.Limit(v.y-y,v.y+y,step.y,1.f,{0,1,0})||
               !h.Limit(v.z-p.e.z,v.z+p.e.z+height,step.z,1.f))continue;
            // Four chamfered corners approximate a round jacket, not a big square.
            const float k=p.e.x+p.e.y+1.414214f*radius;
            if(!h.Limit(v.x+v.y-k,v.x+v.y+k,step.x+step.y,2.f,{1,1,0})||
               !h.Limit(v.x-v.y-k,v.x-v.y+k,step.x-step.y,2.f,{1,-1,0}))continue;
            Store(h,i,type,id);
        }
    }
    void Car(V origin,V nose,float halfLength,float halfWidth,float height,int id)
    {
        const V q=Map(origin),a{nose.dot(fwd),nose.dot(side),0.f},b{-a.y,a.x,0.f};
        const V extent=Abs3(a)*halfLength+Abs3(b)*halfWidth;
        for(int i=0;i<5;++i){
            const Pad& p=pads[i];Slab h{step};const V d=q-p.c;
            const float x=extent.x+p.e.x, y=extent.y+p.e.y;
            const float length=halfLength+Abs3(a).dot(p.e), width=halfWidth+Abs3(b).dot(p.e);
            if(!h.Limit(d.x-x,d.x+x,step.x,1.f,{1,0,0})||!h.Limit(d.y-y,d.y+y,step.y,1.f,{0,1,0})||
               !h.Limit(d.z-p.e.z,d.z+p.e.z+height,step.z,1.f)||
               !h.Limit(d.dot(a)-length,d.dot(a)+length,step.dot(a),1.f,a)||
               !h.Limit(d.dot(b)-width,d.dot(b)+width,step.dot(b),1.f,b))continue;
            Store(h,i,2,id);
        }
    }
    void Tri(V a,V b,V c,U site,U mesh,U layer,U j)
    {
        const V low=Low(a,Low(b,c)),high=High(a,High(b,c));
        if(high.z<19.f+Smaller(0.f,step.z)||low.z>173.f+Larger(0.f,step.z)||
           low.y>31.f+margin+Larger(0.f,step.y)||high.y<-31.f-margin+Smaller(0.f,step.y)||
           low.x>116.f+Larger(0.f,step.x)||high.x<-90.f+Smaller(0.f,step.x))return;
        const V ab=b-a,bc=c-b,ca=a-c,normal=ab.cross(bc);
        if(normal.dot(normal)<1.e-9f)return;
        for(int i=0;i<5;i++){
            const Pad& p=pads[i];
            const V u=low-p.c-p.e,v=high-p.c+p.e;
            if(u.y>Larger(0.f,step.y)||v.y<Smaller(0.f,step.y)||u.z>Larger(0.f,step.z)||v.z<Smaller(0.f,step.z))continue;
            Slab h{step};
            if(!h.Limit(u.x,v.x,step.x,1.f,{1,0,0})||!h.Limit(u.y,v.y,step.y,1.f,{0,1,0})||!h.Limit(u.z,v.z,step.z,1.f)||
               !h.Range(normal,p,a,b,c)||!h.Edges(ab,p,a,b,c)||!h.Edges(bc,p,a,b,c)||!h.Edges(ca,p,a,b,c))continue;
            if(Store(h,i,3,int(site))){model=mesh;tier=layer;facet=j;}
        }
    }
    void Street(const View& bank)
    {
        if(!bank.root)return;
        const V extent=Abs3(fwd)*117.f+Abs3(side)*(32.f+margin);
        const float spare=117.f*std::abs(tilt);
        const Area box{Low(from,from+worldStep)-extent+V{0,0,18.f-spare},
                       High(from,from+worldStep)+extent+V{0,0,174.f+spare}};
        Overlap(bank.root,bank.head->nn,box,[&](const Node& outer){
            U n=outer.second&~End;
            if(L(outer.first)+n>bank.head->ni)return;
            for(U i=outer.first;i<outer.first+n;++i){
                if(bank.Closed107(i))continue;
                const Place& p=bank.sites[i];
                if(p.tier==0||p.model>=bank.head->nm)continue;
                const Model& m=bank.models[p.model];
                if(!m.nn||m.base>bank.head->root||L(m.nn)*32+L(m.nf)*20>bank.head->root-m.base)continue;
                const auto nodes=reinterpret_cast<const Node*>(bank.bytes+m.base);
                const Area local=box.Inverse(p.x);
                if(!local.Over(nodes[0]))continue;
                const auto faces=reinterpret_cast<const Face*>(nodes+m.nn);
                Overlap(nodes,m.nn,local,[&](const Node& node){
                    const U count=node.second&~End;
                    if(L(node.first)+count>m.nf)return;
                    const V k=(node.hi-node.lo)*(1.f/65535.f);
                    const U start104=bank.First104(p.model);
                    for(U j=node.first<start104?start104:node.first;j<node.first+count;++j){
                        const Face& f=faces[j];if(!(f.group&Physical))continue;
                        auto corner=[&](int n0){return Map(p.x.Forward(Expand(f.coord+n0,node.lo,k)));};
                        Tri(corner(0),corner(3),corner(6),i,p.model,p.tier,j);
                    }
                });
            }
        });
    }
};
}
