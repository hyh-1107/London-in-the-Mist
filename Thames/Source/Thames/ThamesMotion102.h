#pragma once
#include "ThamesRideDrive.h"

// Keyboard steering uses time in seconds, not a count of rendered frames.
// Enter a corner progressively. Release immediately, with faster tyre return.
// A smoothstep integral keeps very short taps consistent on a slow frame.
namespace LondonRide
{
struct Handling102
{
    double age=0.,last=0.,lag=0.;
    static double Integral(double x){
        if(x>=1.)return x-.5;
        return x*x*x*(1.-.5*x);
    }
    void Release(){age=last=0.;}
    double Key(double input,double dt,double cmSec,double grip,int setting)
    {
        if(std::abs(input)<.001||dt<=0.){Release();return 0.;}
        if(last*input<=0.)age=0.;
        last=input;
        const double high=Bound((std::abs(cmSec)-280.)/1250.,0.,1.);
        const double bias=Bound((grip-1.)*.28,-.04,.08);
        const double ramp=(.216+.142*high)*(setting==0?1.34:setting==2?.73:1.)*(1.-bias);
        const double pre=(setting==0?.082:setting==2?.212:.141)*(1.-.34*high);
        const double smooth=(Integral((age+dt)/ramp)-Integral(age/ramp))*ramp/dt;
        age=Bound(age+dt,0.,1.);
        return input*(pre+(1.-pre)*Bound(smooth,0.,1.));
    }
    // Lag of a continuous, linear heading change. Mouse orbit is intentionally
    // not part of this damper. A switchback cannot rotate the camera past centre.
    double Follow(double deltaYaw,double dt,int setting,bool cockpit)
    {
        if(std::abs(deltaYaw)>48.||dt>.25){lag=0.;return 0.;}
        const double tau=(setting==0?.152:setting==2?.058:.107)*(cockpit?.76:1.);
        const double limit=(setting==0?10.5:setting==2?4.5:8.)*(cockpit?.64:1.);
        const double u=dt/tau;
        const double a=std::exp(-u);
        lag=Bound(lag*a-deltaYaw*(u>1.e-6?(1.-a)/u:1.),-limit,limit);
        return lag;
    }
    // Always return a full-scale input for computer guidance. A player's
    // corrective tap and a computer-generated servo target are not equivalent.
    static double Slew(double steer,double target,double dt,bool autoSteer)
    {
        const double rate=autoSteer?10.:(steer*target<0.||std::abs(target)<.01?22.:15.);
        return target+(steer-target)*std::exp(-dt*rate);
    }
};
}
