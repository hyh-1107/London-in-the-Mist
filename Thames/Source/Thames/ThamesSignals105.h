#pragma once
// Site schedules, not a reproduction of live SCOOT timings. The same function
// feeds the rendered lenses, vehicle reservation and pedestrian invitation.
// No game state, integration step or frame counter is needed for signal timing.
#include <cmath>
#include <initializer_list>
namespace ThamesSignals105
{
    enum Aspect : unsigned char {Red=1,Amber=2,RedAmber=3,Green=4};
    struct Phase
    {
        Aspect lane[2]{Red,Red};
        bool walk=false;
        int cycle=0;
        double age=0.;
    };
    struct Plan
    {
        int code=0;
        bool dual=false;
        double span=0.;
        Plan()=default;
        Plan(int id,bool two,double width):code(id),dual(two),span(width){}
        double First()const{return (dual?14.:18.)+double(code%5);}
        double Second()const{return 12.+double((code/7)%4);}
        double Invite()const{return span>0.?5.5:0.;}
        // Allow late starters time to walk the entire path and step up
        // onto the far kerb before showing red + amber to vehicles.
        double Rest()const{return span>0.?Invite()+span/132.+2.25:0.;}
        double Entry()const{return First()+8.+(dual?Second()+8.:0.);}
        double Period()const{return Entry()+Rest();}
        static Aspect Arm(double t,double go){
            if(t<0.)return Red;
            if(t<2.)return RedAmber;
            if(t<go+2.)return Green;
            if(t<go+5.)return Amber;
            return Red;
        }
        Phase At(double time)const{
            const double len=Period();
            const double t=time+double((code*127)%4001)*.193;
            const double n=std::floor(t/len),local=t-n*len;
            Phase v;
            v.cycle=int(n);
            v.lane[0]=Arm(local,First());
            v.lane[1]=dual?Arm(local-First()-8.,Second()):v.lane[0];
            v.age=local-Entry();
            v.walk=v.age>=0.&&v.age<Invite();
            return v;
        }
    };
    // A moving front axle that is already too close to stop safely at amber
    // may finish crossing. A vehicle already at rest never launches on amber.
    inline bool Halt(Aspect light,double gap,double speed)
    {
        if(gap<-.25||light==Green)return false;
        return light!=Amber||speed<35.||gap>=speed*speed/600.+speed*.16;
    }
    inline double TimeToWalk(double length,int key){return length/(134.+double(key%20))+.39;}
    struct Gait{double p,speed;};
    inline Gait Stride(double t,double span){
        if(t<=0.)return {0.,0.};
        if(t>=span)return {1.,0.};
        const double edge=.36,base=span-edge;
        if(t<edge)return {.5*t*t/(base*edge),t/(base*edge)};
        if(t>span-edge){const double r=span-t;return {1.-.5*r*r/(base*edge),r/(base*edge)};}
        return {(t-.5*edge)/base,1./base};
    }
}
