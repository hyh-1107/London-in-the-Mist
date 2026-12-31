#pragma once
#include <cmath>

// Game tuning, SI units. Pure model, shared by the Windows game and the offline tests.
namespace LondonRide {
enum class Mode : int { Leisure, Sport, Manual };
inline double Bound(double x,double lo,double hi){return x<lo?lo:(x>hi?hi:x);}
struct Input {
    double target=6.8, gradeDegrees=0., wet=0., draft=0.;
    bool pedal=false, brake=false, sprint=false;
    // Set for the round-one trial only. Fixed-step costs are shared by all five bikes.
    bool peloton107=false, trailingBrake107=false;
    double break107=0.;
    Mode mode=Mode::Sport;
};
struct Drive {
    double reserve=1., cadence=0., power=0., shiftWait=0., stand=0., surge=0.;
    int gear=3;
    bool spent=false;
    double manualLeft=0.,clean99=0.,lock99=0.;
    int model99=0,Ratio102=1;
    // Rated speed in m/s, rolling launch, dry cornering, dry brake m/s^2,
    // stamina range and the fractional brake loss on standing water.
    struct Machine102 { double Ratio,Speed,Thrust,Yaw,Brake,Range,WetLoss; };
    static const Machine102& Table102(int code){
        static constexpr Machine102 Bikes[]={
            {1.,    19.4,1.,   1.,    12.7,1.15,.265}, // roadster
            {1.052, 20.5,1.32, 1.235, 14.1,1.04,.151}, // gravel
            {1.144, 22.8,1.16, 1.105, 13.3,1.11,.223}, // road
            {1.265, 25., 1.035,.956,  11.9,1.06,.279}, // TT
            {.81,   15.2,1.52, 1.19,  14.6,1.,  .224}, // trike
            {.978,  18.7,1.36, 1.29,  13.7,1.09,.253}, // folding
            {.92,   17.8,.95,  .974,  12.1,1.37,.176}, // carrier
            {1.15,  21.4,1.08, 1.04,  11.7,1.25,.301}  // high wheel
        };
        return Bikes[code<0||code>=8?0:code];
    }
    double GearScale99()const{return Table102(model99).Ratio*(Ratio102==0?.932:Ratio102==2?1.068:1.);}
    double SpeedScale99()const{return Table102(model99).Speed/19.4;}
    double Launch99()const{return Table102(model99).Thrust*(Ratio102==0?1.067:Ratio102==2?.947:1.);}
    double Brake102(double wet)const{
        const auto& spec=Table102(model99);return spec.Brake*(1.-spec.WetLoss*Bound(wet,0.,1.));
    }
    double Corner99()const{return Table102(model99).Yaw;}
    
    static double DevelopmentFor(int selected) { // metres per crank revolution
        constexpr double ratios[]={2.20,2.94,3.89,5.05,6.45,8.00,9.90,12.10};
        return ratios[selected-1];
    }
    double Development()const{return DevelopmentFor(gear)*GearScale99();}
    void PlayerShift(int step) {
        if(!step)return;
        const int old=gear;
        Shift(step);
        if(gear!=old){
            manualLeft=3.;
            if(gear>old&&lock99<=0.&&cadence>=99.&&cadence<=111.){
                clean99=.69;
                lock99=1.65;
                reserve=Bound(reserve+.012,0.,1.);
            }
        }
    }
    void Shift(int step) {gear=static_cast<int>(Bound(gear+step,1,8));shiftWait=.35;}
    double Advance(double speed, double dt, const Input& in){
        if(!(dt>0.)||!std::isfinite(dt))return speed;
        dt=Bound(dt,0.,.25);
        const int n=static_cast<int>(std::ceil(dt*120.));
        const double h=dt/n;
        const double hill=9.81*std::sin(Bound(in.gradeDegrees,-13.,13.)*.01745329252);
        const double wet=Bound(in.wet,0.,1.);
        const double shelter=Bound(in.draft,0.,1.);
        const bool drive=in.pedal&&!in.brake;
        for(int i=0;i<n;++i){
            shiftWait=Bound(shiftWait-h,0.,1.);
            manualLeft=Bound(manualLeft-h,0.,3.);
            clean99=in.brake?0.:Bound(clean99-h,0.,.69);
            lock99=Bound(lock99-h,0.,1.65);
            if(in.mode!=Mode::Manual&&manualLeft<=0.&&shiftWait<=0.){
                const double rpm=speed*60./Development();
                if(rpm>105. && gear<8)Shift(1);
                else if(rpm<62. && gear>1)Shift(-1);
            }
            if(reserve<.001)spent=true;
            if(reserve>.30)spent=false;
            const bool burst=drive&&in.sprint&&!spent;
            const double effort=burst?Bound(reserve/.22,0.,1.):0.;
            surge+=(effort-surge)*(1.-std::exp(-5.*h));
            const double easy=in.peloton107?Table102(model99).Speed*.715:12.;
            double requested=in.sprint?Bound(in.target,0.,easy)+(in.target-Bound(in.target,0.,easy))*surge:in.target;
            if(in.peloton107&&drive){
                const double exit=Bound(in.break107,0.,1.);
                requested*=1.+(.029+.041*surge)*shelter+.092*exit*surge;
            }
            const double target=Bound(requested,.5,in.peloton107?28.3:model99>0?26.6:21.5);
            const double rpm=speed*60./Development();
            const double cadenceFactor=in.mode==Mode::Manual?
                Bound(1.-Bound(rpm-104.,0.,60.)/42.-Bound(61.-rpm,0.,61.)*.010*(gear-1)/7.,0.,1.):1.;
            const double rolling=.075+.038*wet;
            const double aero=.0037*(1.-(in.peloton107?.49:.32)*shelter);
            const double resistance=rolling+aero*speed*speed+hill;
            const double gradeComp=Bound(.65*hill,0.,.42);
            const double legs=Bound((target-speed)*1.65+rolling+.0037*target*target+gradeComp,0.,
                (4.15+2.10*surge)*Launch99()/(1.+(model99>=2?.0019:.0048)*speed*speed));
            const double shove99=clean99>0.?Bound((target-speed)*1.6,0.,1.25):0.;
            const double force=drive?(legs+shove99)*cadenceFactor:0.;
            // Normalise effort to the previous sprint on the same grade. Raising
            // top speed must not quietly consume the larger stamina pool.
            const double refSpeed=9.7;
            const double refWork=Bound((rolling+aero*refSpeed*refSpeed+hill)*refSpeed/5.7,0.,1.);
            const double load=Bound(force*speed/5.7,0.,refWork);
            if(in.peloton107){
                // A hard effort costs even on a fast descent. Assisted cornering cannot
                // refill a whole interval just because the sprint key stayed held.
                const double relief=Bound(1.-.50*shelter,.50,1.);
                if(burst){
                    const double uphill=Bound(hill*.007,0.,.013);
                    const double rate=.0178+.0098*load+uphill+.005*Bound(force/4.,0.,1.);
                    reserve-=h*rate*relief*(in.mode==Mode::Leisure?.72:1.)/Table102(model99).Range;
                }else{
                    const double gain=in.trailingBrake107?.008:(drive?.018:.029);
                    reserve+=h*gain*(1.+.32*shelter);
                }
            }else if(burst)reserve-=h*(.020+.024*load)/(3.42*Table102(model99).Range)*(in.mode==Mode::Leisure?.45:1.)*(1.-.32*shelter);
            else reserve+=h*(drive?.020:.056);
            reserve=Bound(reserve,0.,1.);
            const double accel=in.brake?-Brake102(wet)-hill:force-resistance;
            // Do not creep off a stationary start or roll backwards.
            if(speed>.035||drive)speed=Bound(speed+h*accel,0.,28.5);
            else speed=0.;
            cadence=drive?speed*60./Development():0.;
            power=force*speed*80.;
            const double goal=drive?surge*Bound((speed-1.4)/2.8,0.,1.):0.;
            stand+=(goal-stand)*(1.-std::exp(-7.*h));
        }
        return speed;
    }
};
}