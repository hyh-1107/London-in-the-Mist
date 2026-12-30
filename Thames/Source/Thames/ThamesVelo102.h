#pragma once
#include "ThamesInk.h"

// A single monochrome plate for numerals, signage, map pins and light bloom.
// Tinting a cropped glyph has no cost proportional to the rest of the display.
namespace ThamesVelo102
{
    constexpr uint32 Porcelain=0xFFFDF8,Carbon=0x111216,Smoke=0xCECED0;
    constexpr uint32 Signal=0xFF674A,Sun=0xFFCB75,Blue=0x93C6FF,Acid=0xCCEF70;
    inline void Stamp(FThamesInk& D,int N,double X,double Y,double W,double H,
                      uint32 C,float Opacity=1.f,bool Mirror=false,double Angle=0.,int Cells=1)
    {
        UTexture2D* A=D.U.Velo102.Get();
        if(!A||Opacity<.002f||W<=0.||H<=0.)return;
        const double L=(N%16)*128.+.58,T=(N/16)*128.+.58;
        const double Span=128.*Cells-1.16;
        D.Sheet.DrawTexture(A,(X-W*.5)*D.S,(Y-H*.5)*D.S,W*D.S,H*D.S,
            (L+(Mirror?Span:0.))/2048.,T/1024.,(Mirror?-Span:Span)/2048.,Span/1024.,
            D.Hue(C,Opacity),BLEND_Translucent,1.f,false,float(Angle),FVector2D(.5,.5));
    }
    inline void Shade(FThamesInk& D,double X,double Y,double W,double H,float A=.65f,uint32 Tint=0x08080D)
    { Stamp(D,52,X,Y,W,H,Tint,A,false,0.,2); }
    inline void Cap(FThamesInk& D,const FString& What,double L,double T,double H,uint32 Tone=Porcelain,
                   int Where=0,bool Bold=false,double Max=0.,float Alpha=1.f)
    {
        if(What.IsEmpty()||Alpha<=.005f)return;
        D.Print(What,L+.52,T+1.2,H,0x050507,Where,Bold,false,Max,.66f*Alpha);
        D.Print(What,L,T,H,Tone,Where,Bold,false,Max,Alpha);
    }
    inline int Plate(TCHAR C){
        if(C>='0'&&C<='9')return C-'0';
        return C=='R'?10:C=='.'?11:C==':'?12:C=='/'?13:C=='-'?14:C=='+'?15:-1;
    }
    inline double Type(FThamesInk& D,const FString& What,double X,double Y,double H,
                       uint32 Tone=Porcelain,int Anchor=0,float Alpha=1.f,bool Shadow=true,double Condense=1.)
    {
        auto Pitch=[&](TCHAR J){const int Code=Plate(J);return H*Condense*
                (Code<0?.30:Code==11||Code==12?.362:Code==13?.625:.801);};
        double Len=0.;
        for(auto J:What)Len+=Pitch(J);
        const double Origin=X-Len*Anchor*.5;
        for(int Pass=Shadow?1:0;Pass>=0;--Pass){
            double L=Origin;
            for(auto J:What){
                const int N=Plate(J);
                if(N>=0)Stamp(D,N,L+Pitch(J)*.5,Y+Pass*FMath::Max(1.,H*.032),1.13*H*Condense,H*1.13,
                    Pass?0x08080A:Tone,Pass?.60f*Alpha:Alpha);
                L+=Pitch(J);
            }
        }
        return Len;
    }
    inline void Stroke(FThamesInk& D,double AX,double AY,double BX,double BY,uint32 Tone,float Wide,float Alpha)
    {
        const double X=BX-AX,Y=BY-AY;
        const double Length=FMath::Sqrt(X*X+Y*Y);
        if(Length<.1||Alpha<.004f)return;
        if(!D.Masks){D.Line(AX,AY,BX,BY,Tone,Wide,Alpha);return;}
        D.Sheet.DrawTexture(D.Masks,AX*D.S,(AY-.5*Wide)*D.S,Length*D.S,Wide*D.S,.24f,.24f,.01f,.01f,
            D.Hue(Tone,Alpha),BLEND_Translucent,1.f,false,float(FMath::RadiansToDegrees(FMath::Atan2(Y,X))),FVector2D(0,.5));
    }
    inline void Rule(FThamesInk& D,double A,double B,double C,double H=1.,float Alpha=.24f)
    {D.Box(A,B,C,H,Porcelain,Alpha);}
    inline void Ribbon(FThamesInk& D,double X,double Y,const FString& Key,const FString& Label,bool Focus=false,bool Hot=false)
    {
        const uint32 Accent=Hot||Focus?Sun:Porcelain;
        Cap(D,Key,X,Y,16,Accent,0,true);
        Cap(D,Label,X+FMath::Max(26.,10.*Key.Len()+15.),Y,17,Hot||Focus?Porcelain:Smoke,0,Focus||Hot);
    }
    inline void Arrow(FThamesInk& D,double X,double Y,double R,double Turn,uint32 Tone,float A=1.f)
    {
        const double Angle=FMath::Abs(Turn);
        const int N=Angle<14.?20:Angle<53.?16:Angle<108.?17:Angle<139.?18:19;
        Stamp(D,N,X+1.,Y+2.,R,R,Carbon,A*.76f,Turn<0.);
        Stamp(D,N,X,Y,R,R,Tone,A,Turn<0.);
    }
    inline void Badge(FThamesInk& D,ThamesCircuit96::EGift98 K,double X,double Y,double R,uint32 Tone,float A=1.f){
        const int N=int(K);
        if(N<1||N>12)return;
        Stamp(D,31+N,X+.6,Y+1.4,R,R,Carbon,.68f*A);
        Stamp(D,31+N,X,Y,R,R,Tone,A);
    }
}
