#pragma once
#include "CoreMinimal.h"

// Cover art shared by the pre-world Slate surface and the in-world transfer.
// This is an actual, HUD-free game capture. Read via physical storage so the
// cover does not wait for the map or content streaming to start.
namespace ThamesQuay105 {
    constexpr int W=2560,H=1600;
    bool Read(TArray<uint8>& BGRA);
    // Compose inside the same title-safe rectangle at every aspect ratio.
    constexpr float L=105.f, TitleY=149.f, Mark=1.04f, NoteY=300.f, Base=903.f;
    constexpr uint32 Brass=0xF4C78C, Parch=0xFFF8E9, Rail=0xD4C9B9;
    // A small station clock. Only the sweeper is animated, never a simulated %.
    template<class Fn> void Dial(float X,float Y,double Seconds,Fn&& line){
        auto Polar=[&](float Angle,float Length){
            return FVector2f(X+Length*FMath::Sin(Angle),Y-Length*FMath::Cos(Angle));
        };
        FVector2f prev=Polar(0,16);
        for(int j=1;j<=40;++j){
            auto pt=Polar(j*UE_TWO_PI/40.f,16);
            line(prev,pt,.88f,Brass);
            prev=pt;
        }
        for(int j=0;j<12;++j){
            const float r=j*UE_TWO_PI/12.f;
            line(Polar(r,13.f),Polar(r,j%3==0?9.8f:11.6f),j%3==0?1.5f:1.f,Rail);
        }
        const FVector2f origin(X,Y);
        line(origin,Polar(-1.01f,7.f),1.9f,Parch);
        line(origin,Polar(.94f,9.f),1.4f,Parch);
        const float sweep=float(FMath::Fmod(Seconds,8.))*UE_TWO_PI/8.f;
        line(Polar(sweep,-3.f),Polar(sweep,13.f),1.22f,0xF49375);
    }
}
