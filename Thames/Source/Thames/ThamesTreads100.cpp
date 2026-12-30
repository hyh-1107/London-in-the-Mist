#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesBanks.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// Centimetres. Probe the line of travel at tread-scale spacing. A 0.3 m high
// wall over one interval is different from a 0.3 m rise over a wheelbase.
bool AThamesWalker::Treads100(const FVector& Origin,const FVector& Forward,FTread100& Wheels,bool Both) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_Treads100);
    constexpr double Wheel=34.,MaxRiser=22.65;
    constexpr double Station[]={-66.,-45.,-27.,-12.,0.,13.,27.,43.,60.,75.,87.};
    constexpr int Num=UE_ARRAY_COUNT(Station);
    double Track[Num]={},Visual[Num]={};
    double MaxHeight=0.,MaxStep=0.;
    FVector Axle[Num];
    const bool Back=FVector::DotProduct(Forward,FRotator(0.,Life.Rig.Bike.Heading,0.).Vector())<0.;
    // 13 probes or fewer only on the rough branch. The ordinary street
    // path remains a pair of traces and a capsule sweep.
    const auto Stop=[&](int32 At,int32 I=-1){
        if(bBatch){
            static const bool bDebug=FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit"));
            if(bDebug)THAMES_EVENT96(Display,TEXT("N101 tread reject=%d slot=%d at=%.3f,%.3f,%.3f dir=%.2f,%.2f"),At,I,Origin.X,Origin.Y,Origin.Z,Forward.X,Forward.Y);
        }
        return false;
    };
    for(int I=0;I<Num;++I)
    {
        const FVector P=Origin+Forward*Station[I];
        if(UI.bReach&&!ThamesBanks::Contains(P))return Stop(__LINE__,I);
        const double Range=24.+FMath::Abs(Station[I])*.72;
        // A landing has a 3 mm inset at each edge. An infinitesimal
        // vertical query can fall exactly between it and the first tread.
        // On a miss require solid bearing on BOTH sides of a 13 mm strip.
        // Retain both the single-riser limit and the body sweep. Never
        // bridge open air or replace a positive hit against a steep face.
        const FVector Height(0,0,Range);
        FHitResult T;
        if(Ray(P+Height,P-Height,T)){
            if(FMath::Abs(T.ImpactNormal.Z)<.64)return Stop(__LINE__,I);
            Track[I]=T.ImpactPoint.Z;
        }else{
            const FVector HalfPatch=Forward*.65;
            FHitResult A,B;
            if(!Ray(P-HalfPatch+Height,P-HalfPatch-Height,A)||
               !Ray(P+HalfPatch+Height,P+HalfPatch-Height,B)||
               A.ImpactNormal.Z<.64||B.ImpactNormal.Z<.64||
               FMath::Abs(A.ImpactPoint.Z-B.ImpactPoint.Z)>MaxRiser)return Stop(__LINE__,I);
            // Pick a measured face, not an invented average. At the
            // rider centre, respect the face already selected by Step().
            Track[I]=I==4&&FMath::Abs(B.ImpactPoint.Z-Origin.Z)<FMath::Abs(A.ImpactPoint.Z-Origin.Z)
                ?B.ImpactPoint.Z:A.ImpactPoint.Z;
        }
        Visual[I]=Track[I];
        if(I==4&&FMath::Abs(Track[I]-Origin.Z)>3.)return Stop(__LINE__,I);
        if(I){
            const double Rise=FMath::Abs(Track[I]-Track[I-1]);
            if(Rise>MaxRiser){
                // A 21 cm support interval can span the approach lip and part of
                // the ramp. Test the actual discontinuity, never raise the limit.
                if(Rise>MaxRiser+.76*(Station[I]-Station[I-1]))return Stop(__LINE__,I);
                double Previous=Track[I-1];
                for(int J=1;J<=8;++J){
                    double Z=Track[I];
                    if(J<8){
                        FHitResult MidHit;
                        const FVector Mid=Origin+Forward*FMath::Lerp(Station[I-1],Station[I],J/8.);
                        if(!Ray(Mid+FVector(0,0,85),Mid-FVector(0,0,85),MidHit)||FMath::Abs(MidHit.ImpactNormal.Z)<.64)return Stop(__LINE__,I);
                        Z=MidHit.ImpactPoint.Z;
                    }
                    if(FMath::Abs(Previous-Z)>MaxRiser)return Stop(__LINE__);
                    Previous=Z;
                }
            }
            MaxStep=FMath::Max(MaxStep,Rise);
        }
        MaxHeight=FMath::Max(MaxHeight,FMath::Abs(Track[I]-Origin.Z));
        Axle[I]=FVector(P.X,P.Y,Track[I]);
    }
    if(MaxHeight<2.8)return Stop(__LINE__);
    if(FMath::Abs(Track[8]-Track[1])>71.5){
        // A 105 cm wheelbase straddles five nosings for a few mm on a
        // 26 cm flight. Bound the grade over the complete footprint, and
        // accept only a regular succession of separately supported treads.
        // Walls, isolated lips and reverse steps still fail.
        const double Dir=Track[8]>Track[1]?1.:-1.;
        const double Full=(Track[Num-1]-Track[0])*Dir;
        if(Full>.68*(Station[Num-1]-Station[0]))return Stop(__LINE__);
        double Lo=MaxRiser,Hi=0.;
        int32 Count=0;
        for(int I=1;I<Num;++I){
            const double Dz=Dir*(Track[I]-Track[I-1]);
            if(FMath::Abs(Dz)<1.25)continue;
            if(Dz<10.||Dz>19.)return Stop(__LINE__,I);
            Lo=FMath::Min(Lo,Dz);Hi=FMath::Max(Hi,Dz);++Count;
        }
        if(Count<5||Hi-Lo>2.5)return Stop(__LINE__);
    }
    // Bell, top tube and rider follow the grade rather than the tangent of
    // the pavement before the first step. The narrow centre and rails still block.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Thames_TreadBody),true,this);
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(13.f,51.f);
    constexpr int Stops[]={0,2,4,6,8,10};
    for(int J=Both?1:3;J<int(UE_ARRAY_COUNT(Stops));++J){
        FHitResult H;
        const FVector A=Axle[Stops[J-1]]+FVector(0,0,76.5),E=Axle[Stops[J]]+FVector(0,0,76.5);
        if(GetWorld()->SweepSingleByChannel(H,A,E,FQuat::Identity,ECC_Visibility,Shape,Params))return Stop(__LINE__);
        if(Life.DoorBlocks(A-FVector(0,0,76.5),E-FVector(0,0,76.5)))return Stop(__LINE__);
    }
    // Read the visible nosing (the walking collider may be an accessibility
    // incline). A separate wall, railing or ceiling is never a free step.
    if(Deck100){
        for(int I=0;I<Num;++I){
            FVector Q,N;int32 Kind=0;
            if(Cast100(Axle[I]+FVector(0,0,16.),Axle[I]-FVector(0,0,12.),Q,N,Kind,30,.66))
                Visual[I]=Q.Z;
        }
    }
    const auto Hub=[&](int At){
        double Z=Visual[At];
        for(int J=0;J<Num;++J){
            const double X=FMath::Abs(Station[J]-Station[At]);
            if(X<Wheel)Z=FMath::Max(Z,Visual[J]-Wheel+FMath::Sqrt(Wheel*Wheel-X*X));
        }
        return Z;
    };
    const double Rear=Hub(1),Front=Hub(8);
    const double Angle=FMath::Atan2(Front-Rear,105.);
    Wheels.Grade=FMath::RadiansToDegrees(Angle);
    Wheels.Front=Back?Rear:Front;Wheels.Rear=Back?Front:Rear;
    Wheels.Rise=FMath::Clamp((Rear*60.+Front*45.)/105.-Origin.Z+Wheel*(1.-FMath::Cos(Angle)),-15.,18.);
    Wheels.Shock=FMath::Clamp(FMath::Max(MaxStep*.049,FMath::Abs(Wheels.Grade)*.043),0.,1.);
    Wheels.bSteps=true;return true;
}
void AThamesWalker::Tilt100(const FTread100& W,const FVector& Next,double Grade,double Dt,bool Back)
{
    auto& B=Life.Rig.Bike;
    const double HeightChange=Next.Z-Feet.Z;
    const double Axis=Back?-Grade:Grade;
    if(W.bSteps){
        B.PitchTime100=.14;
        double Bump=FMath::Max(FMath::Abs(B.Front100-W.Front),FMath::Abs(B.Rear100-W.Rear));
        if(!B.Front100||Bump>40.)Bump=0.;
        B.Tap100=FMath::Clamp(B.Tap100+FMath::Max(0.,Bump-2.8)*.069,-.9,1.85);
        B.Front100=W.Front;B.Rear100=W.Rear;
        B.Rattle100=FMath::Max(B.Rattle100,W.Shock);
    }
    // The front hub reaches a stair first. Preserve world-space suspension
    // travel across a riser so the bicycle and the attached skeleton agree.
    const bool Rough=W.bSteps||B.PitchTime100>0.;
    if(Rough)B.Offset100=FMath::Clamp(B.Offset100-HeightChange,-22.,22.);
    B.PitchTime100=FMath::Max(0.,B.PitchTime100-Dt);
    B.Rattle100*=FMath::Exp(-Dt*14.);
    B.Tap100*=FMath::Exp(-Dt*26.);
    const double K=1.-FMath::Exp(-Dt*(Rough?52.:24.));
    B.Offset100+=(W.Rise+.85*B.Tap100-B.Offset100)*K;
    B.Grade+=(Axis-B.Grade)*(1.-FMath::Exp(-(Rough?48.:15.)*Dt));
    if(!Rough){B.Front100=B.Rear100=0.;if(FMath::Abs(B.Offset100)<.005)B.Offset100=0.;}
}
void AThamesWalker::BikeTap100(double Dt)const
{
    if(!bBatch)return;
    static const bool LogIt=FParse::Param(FCommandLine::Get(),TEXT("THTread100"));
    if(!LogIt)return;
    const auto& B=Life.Rig.Bike;
    THAMES_EVENT96(Display,TEXT("T100 t=%.4f d=%.4f x=%.3f y=%.3f z=%.3f front=%.2f rear=%.2f off=%.3f pitch=%.3f shake=%.3f speed=%.2f hit=%d"),
        double(CueAge),Dt,Feet.X,Feet.Y,Feet.Z,B.Front100,B.Rear100,B.Offset100,B.Grade,B.Tap100,B.Speed-B.Reverse99,Blocked);
}
