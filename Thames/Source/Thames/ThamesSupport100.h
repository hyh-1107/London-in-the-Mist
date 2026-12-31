#pragma once
// Shared with the offline baker. World and local lengths in centimetres.
// The two BVHs are queried in place. A repeated rail/bench/canopy uses one set of facets.
#include <cstdint>
#include <cmath>
#include <cstddef>
#include <type_traits>
#include <cstring>
#include "ThamesDeckRepair104.h"
namespace ThamesDeck
{
using U=std::uint32_t;using H=std::uint16_t;using L=std::uint64_t;
constexpr U Magic=0x314B4454, Version=3, End=0x80000000u;
enum : U { Paving=1, Body=2, Pane=4, Timber=8, Distant=16, Physical=30, Everything=31 };
struct V
{
    float x,y,z;
    float at(int n)const{return n==0?x:(n==1?y:z);}
    V operator*(float k)const{return {x*k,y*k,z*k};}
    V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    float len()const{return std::sqrt(dot(*this));}
    V unit()const{float m=len();return m>1.e-12f?(*this)*(1.f/m):V{0,0,1};}
};
struct Pose
{
    V loc,im;float re;V scale;
    V Rotate(V v)const{V t=im.cross(v)*2.f;return v+t*re+im.cross(t);}
    V Inverse(V v)const{V t=im.cross(v)*2.f;return v-t*re+im.cross(t);}
    V Forward(V p)const{return loc+Rotate(p*scale);}
    V ReverseScale()const{return {1.f/scale.x,1.f/scale.y,1.f/scale.z};}
};
struct Node {V lo,hi;U first,second;}; // second high bit marks packed leaves
struct Face {H coord[9];H group;};
struct Place {Pose x;U model,tier;};
struct Model {L base;U nn,nf;char id[32];};
struct Header {U magic,version;L size,root;U nn,ni,nm,spare;L facets;char sig[16];};
static_assert(sizeof(Node)==32&&sizeof(Face)==20&&sizeof(Place)==48&&sizeof(Model)==48&&sizeof(Header)==64);
struct Touch
{
    float t=1.000001f;
    V normal{0,0,1};
    U group=0,model=0,instance=0,tier=0,prim=0;
};
struct Ray
{
    V p,d;float inv[3];
    Ray(V a,V b):p(a),d(b){
        for(int n=0;n<3;++n)inv[n]=std::abs(d.at(n))>1.e-10f?1.f/d.at(n):0.f;
    }
    float Near(const Node& box,float limit)const{
        float enter=0.f;
        for(int n=0;n<3;++n){
            float c=p.at(n),l=box.lo.at(n)-.016f,h=box.hi.at(n)+.016f;
            if(!inv[n]){if(c<l||c>h)return 2.f;continue;}
            float a=(l-c)*inv[n],b=(h-c)*inv[n];
            float mn=a<b?a:b,mx=a>b?a:b;
            if(mn>enter)enter=mn;
            if(mx<limit)limit=mx;
            if(enter>limit)return 2.f;
        }
        return enter;
    }
};
// Integer coords are relative to a leaf, not the city. For a 12 metre leaf the
// maximum per-axis rounding error is under a tenth of a millimetre.
inline V Expand(const H* a,V lo,V k){return lo+V{float(a[0]),float(a[1]),float(a[2])}*k;}
inline bool Cut(const Ray& r,V a,V b,V c,float& time,V& normal)
{
    V e=b-a,f=c-a,g=r.d.cross(f);float div=e.dot(g);
    if(std::abs(div)<1.e-8f)return false;
    float inv=1.f/div;V q=r.p-a;float u=q.dot(g)*inv;
    constexpr float eps=.00009f;
    if(u< -eps||u>1.f+eps)return false;
    V h=q.cross(e);float v=r.d.dot(h)*inv;
    if(v< -eps||v+u>1.f+eps)return false;
    float t=f.dot(h)*inv;
    if(!(t>=-.000001f&&t<time&&t<=1.000001f))return false;
    time=t<0?0:t;
    normal=e.cross(f);return true;
}
struct View
{
    const unsigned char* bytes=nullptr;
    const Header* head=nullptr;const Node* root=nullptr;
    const Model* models=nullptr;const Place* sites=nullptr;
    const unsigned char* parking107=nullptr;
    unsigned char race107=0;
    bool Closed107(U i) const {return race107 && parking107 && (parking107[i]&race107);}
    U roof104=~U(0),flue104=~U(0),outlet104=~U(0);
    // Packed BVH order was matched to every TMS4 triangle. In the first
    // stream indices 300..326 are the retained low roof; other meshes unchanged.
    U First104(U id) const {return id==roof104?300u:(id==flue104||id==outlet104)?~U(0):0u;}
    bool Open(const unsigned char* data,L size){
        if(!data||size<sizeof(Header))return false;
        auto h=reinterpret_cast<const Header*>(data);
        if(h->magic!=Magic||h->version!=Version||h->size!=size||h->nn==0||!h->nm||!h->ni||
           h->root>size||h->root<sizeof(Header)||h->root%8||
           L(h->nn)*sizeof(Node)+L(h->ni)*sizeof(Place)+L(h->nm)*sizeof(Model)!=size-h->root)return false;
        bytes=data;head=h;root=reinterpret_cast<const Node*>(bytes+head->root);
        sites=reinterpret_cast<const Place*>(root+head->nn);
        models=reinterpret_cast<const Model*>(sites+head->ni);
        roof104=flue104=outlet104=~U(0);
        for(U i=0;i<head->nm;++i){
            const auto& m=models[i];
            if(m.nf==327&&!std::strncmp(m.id,ThamesRamp104::Roof,sizeof(m.id)))roof104=i;
            else if(m.nf==60&&!std::strncmp(m.id,ThamesRamp104::Flue,sizeof(m.id)))flue104=i;
            else if(m.nf==48&&!std::strncmp(m.id,ThamesRamp104::Outlet,sizeof(m.id)))outlet104=i;
        }
        return true;
    }
    const char* Name(U m)const{return models&&m<head->nm?models[m].id:"";}
    template<class Visit> static void Walk(const Node* nodes,U count,const Ray& ray,Touch& hit,Visit&& visit){
        U todo[64]={0};int num=1;
        while(num>0){
            U i=todo[--num];if(i>=count)return;const Node& b=nodes[i];
            if(ray.Near(b,hit.t)>hit.t)continue;
            if((b.second&End)!=0)visit(b);
            else if(num<62&&b.first<count&&b.second<count&&b.first>i&&b.second>i){
                float a=ray.Near(nodes[b.first],hit.t),c=ray.Near(nodes[b.second],hit.t);
                if(a<c){if(c<=hit.t)todo[num++]=b.second;if(a<=hit.t)todo[num++]=b.first;}
                else {if(a<=hit.t)todo[num++]=b.first;if(c<=hit.t)todo[num++]=b.second;}
            }
        }
    }
    // delta is transformed directly, avoiding cancellation on short local foot probes.
    bool Trace(V from,V delta,Touch& hit,U mask=Everything,float minUp=0)const{
        if(!root)return false;
        Ray ray(from,delta);bool any=false;
        Walk(root,head->nn,ray,hit,[&](const Node& outer){
            U n=outer.second&~End;
            if(L(outer.first)+n>head->ni)return;
            for(U i=outer.first;i<outer.first+n;++i){
                if(Closed107(i))continue;
                const Place& p=sites[i];
                if(p.model>=head->nm)continue;
                if((p.tier==0&&!(mask&Paving))||(p.tier!=0&&!(mask&Physical)))continue;
                const Model& m=models[p.model];
                if(!m.nn||m.base>head->root||L(m.nn)*32+L(m.nf)*20>head->root-m.base)continue;
                auto nodes=reinterpret_cast<const Node*>(bytes+m.base);
                auto faces=reinterpret_cast<const Face*>(nodes+m.nn);
                V rs=p.x.ReverseScale();
                Ray local(p.x.Inverse(from-p.x.loc)*rs,p.x.Inverse(delta)*rs);
                Walk(nodes,m.nn,local,hit,[&](const Node& b){
                    U end=b.second&~End;
                    if(L(b.first)+end>m.nf)return;
                    V k=(b.hi-b.lo)*(1.f/65535.f);
                    const U start104=First104(p.model);
                    for(U j=b.first<start104?start104:b.first;j<b.first+end;++j){
                        const Face& f=faces[j];if((mask&f.group)==0)continue;
                        const H* c=f.coord;V normal;float t=hit.t;
                        if(!Cut(local,Expand(c,b.lo,k),Expand(c+3,b.lo,k),Expand(c+6,b.lo,k),t,normal))continue;
                        V nz=p.x.Rotate(normal*rs).unit();
                        if(nz.dot(delta)>0)nz=nz*(-1.f);
                        if(nz.z<minUp)continue;
                        hit={t,nz,U(f.group),p.model,i,p.tier,j};any=true;
                    }
                });
            }
        });
        return any;
    }
};
}
