#pragma once
#include <cmath>

// Pure admission policy. Distances and speeds here are in metres and seconds.
namespace ThamesWalkBudget
{
    constexpr int MaxHandles=12;
    constexpr int MaxPhysicsBytes=28*1024*1024;
    inline double Gap(double X,double Y)
    {
        const double DX=std::fmax(0.,std::abs(X)-64.);
        const double DY=std::fmax(0.,std::abs(Y)-64.);
        return std::sqrt(DX*DX+DY*DY)-181.;
    }
    inline double Candidate(double X,double Y,double DX,double DY,double Speed)
    {
        if(Speed<.8||X*DX+Y*DY<=0.)return -1.;
        const double Distance=Gap(X,Y);
        const double Ahead=std::fmin(24.,Speed*6.);
        if(Distance<=0.||Distance>Ahead||Gap(X-DX*Ahead,Y-DY*Ahead)>0.)return -1.;
        return Distance;
    }
    // A turn in place does not invalidate a walking prediction. Never
    // withdraw on an ambiguous angle or at an imminent WP handoff.
    inline bool OffCourse(double X,double Y,double DX,double DY,double Speed)
    {
        const double Distance=Gap(X,Y);
        if(Distance<=2.||Speed<.8)return false;
        const double Dot=X*DX+Y*DY;
        return Dot<-.20*std::sqrt(X*X+Y*Y)||Distance>28.;
    }
    inline double Interval(double FrameMs)
    {
        if(FrameMs>=24.)return 0.;
        if(FrameMs>=16.)return .55;
        return FrameMs>=12.?.36:.24;
    }
    inline bool Admit(int Count,int HeldBytes,int Extra,bool Pending)
    {
        return !Pending&&Count<MaxHandles&&Extra>0&&HeldBytes<=MaxPhysicsBytes-Extra;
    }
}
