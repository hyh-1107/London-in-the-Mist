#pragma once
#include <cmath>

// The player and the street population share a vertex animation texture.
// Only M_Avatar reads this clock. Distances are in centimetres.
namespace ThamesBody
{
    enum class EView { Hidden, First, Third };

    inline EView View(bool Third, double Boom, bool Hidden, bool EnableBody)
    {
        if(Hidden)return EView::Hidden;
        if(Third)return Boom>46. ? EView::Third : EView::Hidden;
        return EnableBody ? EView::First : EView::Hidden;
    }

    // The original winter coat faces local +Y after export. Keep the face and
    // scarf behind the eye even at the two extremes of the walking cycle.
    constexpr double EyeLead=30.5;
    constexpr double Period=14./12.; // 14 poses at the shader's 12 Hz
    constexpr double CycleCm=183.2*.727*.965; // promenade.py, with the actor's forward scale

    // Grounded impulse in centimetres. Direction is latched separately by the walker.
    struct FSlide
    {
        // Cut back to locomotion before the glide becomes slower than the approach.
        static constexpr double MaxSpeed=680.;
        double ExitSpeed=0.,Drag=0.;
        static constexpr double FlatGrade=.03, SustainedGrade=.06, ConfirmCm=35.;
        double Pace=0.,Grade=0.,DownhillCm=0.,Cooldown=0.,Blend=0.;
        bool Active=false;

        bool Start(double Speed)
        {
            if(Active||Cooldown>0.||Speed<125.)return false;
            Active=true;
            Grade=DownhillCm=0.;
            const double Entry=std::fmin(Speed,MaxSpeed/1.26);
            const double Run=std::fmax(0.,std::fmin(1.,(Entry-162.)/276.));
            Pace=Entry*1.26;
            ExitSpeed=Entry*1.01;
            // Keep enough friction to stop on unconfirmed grades even at minimum entry.
            Drag=std::fmax(90.,(Pace-ExitSpeed)/(.42+.44*Run));
            return true;
        }

        void Stop()
        {
            if(Active)Cooldown=.45;
            Active=false;
        }

        double Velocity() const { return Pace; }

        // A curb has a height change but a flat landing normal. Only accept
        // descent supported by both the travelled segment and its contact.
        void Ground(double Distance,double Drop,double AlongNormal,double NormalZ)
        {
            Grade=0.;
            if(Distance<.001||std::abs(NormalZ)<.591){DownhillCm=0.;return;}
            const double Slope=AlongNormal/NormalZ;
            if(Drop>0.&&Slope>0.)Grade=std::fmin(.45,std::fmin(Drop/Distance,Slope));
            if(Drop<0.&&Slope<0.)Grade=std::fmax(-.45,std::fmax(Drop/Distance,Slope));
            // Ignore surface noise. Confirmation is in travelled centimetres
            // rather than frames, and a flat or uphill sample clears it.
            if(std::abs(Grade)<=FlatGrade+1.e-7)Grade=0.;
            if(Grade<SustainedGrade-1.e-7)DownhillCm=0.;
            else DownhillCm=std::fmin(ConfirmCm,DownhillCm+Distance);
        }

        // On a sustained downhill grade, reduce friction to preserve momentum.
        // Integrate only to the speed boundary, including a capped tail at Vmax.
        double Move(double Dt)
        {
            if(!Active||Dt<=0.)return 0.;
            // Mild slopes can only soften deceleration. A short steep facet
            // cannot re-accelerate a slide without a continuous descent.
            const bool Sustained=DownhillCm>=ConfirmCm;
            if(Sustained)
            {
                // Accelerating down a long hill must not buy metres of flat coast.
                ExitSpeed=std::fmax(ExitSpeed,Pace-Drag*.55);
            }
            const double Effective=Sustained?Grade:std::fmin(Grade,SustainedGrade);
            const double Assist=Sustained?1.:.25*std::fmax(0.,(Effective-FlatGrade)/(SustainedGrade-FlatGrade));
            const double A=981.*Effective/(1.+Effective*Effective)-Drag*(1.-Assist);
            const double Limit=A>0.?MaxSpeed:ExitSpeed;
            const double Step=std::abs(A)<1.e-8?Dt:std::fmin(Dt,(Limit-Pace)/A);
            const double Before=Pace;
            Pace=std::fmin(MaxSpeed,std::fmax(ExitSpeed,Pace+A*Step));
            if(Pace<=ExitSpeed+1.e-7)Stop();
            return (Before+Pace)*.5*Step+(Active?(Dt-Step)*Pace:0.);
        }

        void UpdatePose(double Dt)
        {
            Cooldown=std::fmax(0.,Cooldown-Dt);
            Blend=Active ? std::fmin(1.,Blend+Dt/.16) : std::fmax(0.,Blend-Dt/.21);
        }

        double Amount() const { return Blend*Blend*(3.-2.*Blend); }
    };

    struct FGait
    {
        double Phase=Period*.25; // seconds consumed by Displace.hlsl
        float Weight=0.f;
        float Turn=0.f;
        float Run=0.f;
        float Slide=0.f,Grade=0.f;
        bool First=false;
        bool Contact=false;

        // Same baked atlas, separate run timing. Preserve contact poses at
        // every half turn. Only the render proxy gets a short flight phase.
        float PoseWeight() const { return Weight*(1.f+.13f*Run*(1.f-Slide)); }
        double LiftCm() const
        {
            if(Run==0.f)return 0.;
            const double H=std::sin(Phase/Period*6.283185307179586);
            return 2.8*Run*Weight*H*H*H*H*(1.-Slide);
        }

        void Advance(EView Mode, double Dt, double Speed, double Forward, double Side,
                     bool Airborne, double FloatPose, double Low=0.)
        {
            First=Mode==EView::First;
            Contact=false;
            Slide=float(Low);
            if(Mode==EView::Hidden)
            {
                Weight=Turn=Run=Slide=0.f;
                Phase=Period*.25;
                return;
            }
            if(!First)Turn=0.f;
            if(Airborne)return;
            if(Slide>0.f)
            {
                // Ease into the nearest extended stride, taking the shortest
                // path across the VAT seam. No contacts during the glide.
                const double Target=std::round(Phase*2./Period)*.5*Period;
                Phase+=(Target-Phase)*std::fmin(Dt*19.,1.);
                if(Phase>=Period)Phase-=Period;
                Weight+=float((1.-Weight)*std::fmin(Dt*14.,1.));
                Run=Turn=0.f;
                return;
            }

            const bool Moving=Speed>8.;
            const double Sign=First&&Forward<-.25 ? -1. : 1.;
            const double Target=Moving ? std::fmin(Speed/80.,1.) : 0.;
            const double Blend=1.-std::exp(-12.*Dt);
            Weight+=float((Target-Weight)*Blend);
            if(First)Turn+=float((Target*Sign*Side*18.-Turn)*Blend);

            // Blend from a walk to a run at 2.0–3.7 m/s using ground speed,
            // so holding Shift against a wall does not keep the feet running.
            const double U=std::fmin(1.,std::fmax(0.,(Speed-200.)/170.));
            Run+=float((U*U*(3.-2.*U)-Run)*Blend);
            if(Run<.001f&&U==0.)Run=0.f;
            if(!Moving)
            {
                if(Weight<.005f){Weight=Turn=Run=0.f;Phase=Period*.25;}
                return;
            }

            // Lengthen strides above a brisk walk, then bound contact frequency.
            const double Walk=First ? Speed/CycleCm : Speed/(127.*Period);
            const double Limit=1.47+.0018*std::fmax(0.,Speed-180.);
            const double Rate=std::fmin(Walk,std::fmin(Limit,2.05));
            const double Before=Phase/Period;
            const double After=Before+Sign*Dt*Rate*(1.-FloatPose*.945);
            Contact=std::floor(2.*After)!=std::floor(2.*Before);
            Phase=(After-std::floor(After))*Period;
        }
    };
}
