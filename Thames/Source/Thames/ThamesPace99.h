#pragma once
#include "ThamesRideDrive.h"

namespace LondonRide {
inline double SpeedRequest99(bool cruise,bool sprint,bool braking,bool slow,double scale){
    if(braking||(!cruise&&!sprint))return 0.;
    return Bound((sprint?19.4:slow?3.30:12.0)*scale,1.65,21.5);
}
struct Indication99 { int n,shift; double rpm; };
inline Indication99 Gauge99(int gear,double metresPerSec,double cadence,bool driving,bool air,double ratios=1.){
    const int g=gear<1?1:gear>8?8:gear;
    const double rpm=air?0.:Bound(driving?cadence:60.*metresPerSec/(Drive::DevelopmentFor(g)*ratios),0.,360.);
    const int n=static_cast<int>(Bound((rpm-40.)/5.35+.5,0.,12.));
    const int shift=air?0:(g<8&&rpm>=99.)?1:(g>1&&rpm<62.)?-1:0;
    return {n,shift,rpm};
}
}
