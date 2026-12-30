#pragma once
#include "ThamesInk.h"
#include "ThamesBend100.h"

namespace ThamesPress100
{
    inline constexpr uint32 Navy=0x0E2230,Deep=0x091A27,Harbour=0x163544,Parchment=0xFCF6E7,
        Milk=0xFAFAF3,Line=0x42626C,Oat=0xC4D2CF,Cold=0x96B9B5,Water=0x82C7BC,
        Gold=0xFFCC58,Coral=0xFF856B,DarkText=0x243944,Teal=0x116D6D;
    inline constexpr int32 PauseOrder[]={ThamesUI::Resume,ThamesUI::City,ThamesUI::PauseEnv100,ThamesUI::Controls,ThamesUI::Photo,ThamesUI::Home,ThamesUI::Exit};
    struct FVenue
    {
        FString Name,Tag;
        double Nearest=1e8;
        int32 Bridge=INDEX_NONE;
        bool Standing=false;
        FVector2D Map{0,0};
    };
    FVenue Nearby(FVector P);
    void Thames(FThamesInk& D,double L,double T,double Wide,const FVenue* Place=nullptr,float Fade=1.f,bool Pale=false);
    void Pictogram(FThamesInk& D,double X,double Y,int Kind,double K,uint32 Ink);
    // Tabular numerals. Same cell width even on platforms where the system face has proportional figures.
    inline void Figures(FThamesInk& D,const FString& Value,double X,double Y,float Height,uint32 Ink,bool Strong=true,int Align=0)
    {
        auto Adv=[&](TCHAR C){return (C=='.'||C==':')?.316*Height:.598*Height;};
        double Width=0;for(TCHAR C:Value)Width+=Adv(C);
        X-=Align*.5*Width;
        for(TCHAR C:Value){const double W=Adv(C);D.Print(FString::Chr(C),X+.5*W,Y,Height,Ink,1,Strong);X+=W;}
    }
    inline void Mark(FThamesInk& D,double X,double Y,double Size,uint32 Ink,float Alpha=1.f)
    {
        D.Line(X-Size*.52,Y-Size,X+Size*.52,Y,Ink,2,Alpha);
        D.Line(X+Size*.52,Y,X-Size*.52,Y+Size,Ink,2,Alpha);
    }
    inline void Thread(FThamesInk& D,double X,double Y,double Length,uint32 Ink,float Fade=1.f)
    {
        D.Box(X,Y,Length,1,Ink,Fade);
        D.Box(X,Y-2.5,1.1,6,Ink,Fade);
        D.Box(X+Length-1,Y-2.5,1.1,6,Ink,Fade);
    }
    inline void Foot(FThamesInk& D,double X,double Y,const TCHAR* K,const TCHAR* Text)
    {
        const double W=FMath::Max(24.,FCString::Strlen(K)*8.4+13.);
        D.Box(X,Y-12,W,24,Harbour);D.Box(X,Y+11,W,1,Cold,.7f);
        D.Print(K,X+W*.5,Y,14.4f,Milk,1,true);D.Print(Text,X+W+10,Y,15.7f,Oat);
    }
    inline double Curve(double Value){return FMath::SmoothStep(0.,1.,FMath::Clamp(Value,0.,1.));}
    inline void Echo(FThamesInk& D,int Index,double X,double Y,double Step,double K=1.)
    {
        auto& V=D.U;
        if(Index!=V.Slide100){
            const double Blend=V.bReduced100?1.:Curve((V.Time-V.Banner100)/.105);
            V.Travel100=FMath::Lerp(V.Travel100,double(V.Slide100),Blend);
            V.Slide100=Index;V.Banner100=V.Time;
        }
        const double Pos=FMath::Lerp(V.Travel100,double(Index),V.bReduced100?1.:Curve((V.Time-V.Banner100)/.105));
        const double T=Y+Pos*Step;
        D.Box(X-3*K,T-12*K,3*K,24*K,Gold);
        D.Box(X,T-.8*K,13*K,1.6*K,Gold);
    }
}
