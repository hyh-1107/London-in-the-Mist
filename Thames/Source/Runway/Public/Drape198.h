#pragma once
#include <cmath>
// Stateful secondary motion. The game-space input is the animated cut in centimetres.
// front, edge, side, back on each side, plus camera and the free mass of both sleeves.
// Output is always a correction to the pre-drape pose. Never feed a corrected pose back.
namespace Hem198 {
struct P {
 double x=0,y=0,z=0;
 P operator+(const P& b)const{return {x+b.x,y+b.y,z+b.z};}
 P operator-(const P& b)const{return {x-b.x,y-b.y,z-b.z};}
 P operator*(double f)const{return {x*f,y*f,z*f};}
 double Sq()const{return x*x+y*y+z*z;}
 double Len()const{return std::sqrt(Sq()+1e-18);}
 P Cap(double length)const{double a=Len();return *this*(a>length? length/a:1.);}
};
inline double clamp(double v,double lo,double hi){return v<lo?lo:(v>hi?hi:v);}
struct Tuning {
 bool Short=false;
 double Response=1.,Wind=1.,Gravity=1.,Firm=1.,Follow=1.;
};
struct Panel {
 static constexpr int N=11;
 struct State {P prev,last,acc,d,v;};
 State m[N];bool warm=false;
 void Reset(const P* goals){for(int i=0;i<N;++i)m[i]={goals[i],goals[i],P{},P{},P{}};warm=true;}
 // A strain constraint in a moving reference frame. Both endpoints may be animated;
 // the fibre length follows the authored articulation while transverse slack remains.
 static void Join(const P* ref,P* x,int a,int b,double stiffness,double wa,double wb) {
  const P rest=ref[b]-ref[a],edge=rest+x[b]-x[a];
  const double len=edge.Len(),init=rest.Len();
  if(len<1.e-6||init<.002)return;
  const double r=len-init;
  const P fix=edge*(clamp(r,-.98,1.24)*(r<0?.53:1.)*stiffness/len/(wa+wb));
  x[a]=x[a]+fix*wa;x[b]=x[b]-fix*wb;
 }
 void Step(const P* goal,double dt,P wind,double bike,double loadedL,double loadedR,Tuning c,P* output) {
  if(!warm||dt>.06||dt<.00005)Reset(goal);
  dt=clamp(dt,1./240.,1./24.);
  const int steps=(int)std::ceil(180.*dt-.0001);
  const double h=dt/steps;
  const double large[6]={4.14,6.93,2.80,6.44,2.17,1.12};
  const double small[6]={.78,1.18,.86,1.32,.01,1.7};
  const double wool[6]={36.,25.,40.,22.,32.,39.};
  const double wax[6]={51.,39.,54.,42.,60.,37.};
  P accel[N],off[N],next[N];double limit[N],stiff[N],damp[N];
  for(int j=0;j<N;++j){
   auto& s=m[j];const int g=j<8?j%4:(j==8?4:5);
   const P acceleration=(goal[j]-s.last*2.+s.prev)*(1./(dt*dt));
   s.prev=s.last;s.last=goal[j];
   // Smooth the estimated force, not the absolute position of the cloth.
   s.acc=s.acc+(acceleration.Cap(5400.)-s.acc)*(1.-std::exp(-dt*(c.Short?29.:24.)));
   const double w=(c.Short?wax:wool)[g]*c.Firm;
   limit[j]=(c.Short?small:large)[g]*(g==3?1.-.32*bike:1.);
   const double drag=(g==3?1.4:(g==1?1.2:(g==4?.05:.47)))*c.Wind;
   const double inert=(g==2?.26:g==1?.59:g==5?.39:g==4?.61:.43)*c.Response;
   const double weight=(g==2?72:g==4?274:g==1?241:143)*c.Gravity;
   P push=wind*(drag*(c.Short?.63:1.));
   if(g==0||g==1){
     push.y*=.22;push.x+=(j<4?1:-1.)*std::abs(wind.y)*.38*drag;
     push.z+=std::abs(wind.y)*.38*drag;
   }
   if(g==3)push.z+=std::abs(wind.y)*.32*drag;
   accel[j]=(push-s.acc*inert-P{0,0,weight});
   stiff[j]=w*w;damp[j]=w*(c.Short?1.07:.91)*(g==4?.84:1.);
  }
  for(int sub=0;sub<steps;++sub){
   for(int j=0;j<N;++j){
    State& s=m[j];
    P f=accel[j]-s.d*stiff[j];
    const int k=j<8?j%4:4;
    // The hem follows the panel, but the side seam is the more firmly fixed part.
    if(k==1)f=f+(m[j-1].d-s.d)*(173.*c.Follow);
    if(k==3)f=f+(m[j-1].d-s.d)*(90.*c.Follow);
    off[j]=s.d;
    const P v=(s.v+f*h)*(1./(1.+h*damp[j]));
    next[j]=s.d+v*h;
   }
   for(int pass=0;pass<3;++pass){
    for(int j=0;j<8;j+=4){
     Join(goal,next,j,j+1,.26,.43,1.);
     Join(goal,next,j,j+2,.21,1.,.32);
     Join(goal,next,j+2,j+3,.24,.31,1.);
    }
    Join(goal,next,3,7,c.Short?.28:.125,1.,1.);
    Join(goal,next,0,4,c.Short?.28:.041,1.,1.);
   }
   for(int j=0;j<N;++j){
    State& s=m[j];P d=next[j].Cap(limit[j]);
    if(j<8){
     const double load=j<4?loadedL:loadedR;
     const int part=j%4;const double hnd=j<4?1.:-1.;
     if(part<=1){
      // A lifted thigh supports the panel continually, including during step-through.
      d.y=clamp(d.y,c.Short?-.35:-.91+.78*load,limit[j]);
      d.z=clamp(d.z,c.Short?-.32:-.91+.86*load,limit[j]);
      d.x=hnd*clamp(d.x*hnd,c.Short?-.40:-.79+.69*load,limit[j]);
     }else if(part==3)d.y=clamp(d.y,-limit[j],c.Short?.36:.45);
     else d.x=hnd*clamp(d.x*hnd,-.32,limit[j]);
    }
    if(j==8)d.y=clamp(d.y,-.26,limit[j]);
    s.v=((d-off[j])*(1./h)).Cap(c.Short?92.:158.);
    s.d=d;
   }
  }
  for(int i=0;i<N;++i)output[i]=m[i].d;
 }
};
}
