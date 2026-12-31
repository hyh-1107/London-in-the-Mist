#pragma once
#include "ThamesVelo102.h"
#include "ThamesPace99.h"

namespace ThamesDash99
{
// The advance and the baseline stay constant between gear changes. The numeral
// material belongs to the cycle computer, not to the angular race clock.
inline void Numerals(FThamesInk& D,const FString& Text,double X,double Y,double Em,uint32 Tint,bool Centred=false)
{
    const double Cell=Em*(100./93.);
    const double Step=Em*.606;
    const double First=X+(Centred?(.5-.5*Text.Len())*Step:.3083*Em);
    for(int P=1;P>=0;--P){
        double Mid=First;
        for(TCHAR Ch:Text){
            const int Glyph=Ch=='R'?122:112+(Ch-'0');
            if(Glyph>=112&&Glyph<=122)ThamesVelo102::Stamp(D,Glyph,Mid+.38*P,Y+1.9*P,Cell,Cell,
                P?0x08080A:Tint,P?.63f:1.f);
            Mid+=Step;
        }
    }
}

inline void Draw(FThamesInk& D,const FThamesCycle& Bike,const ThamesCircuit96::FCircuit& Race,bool Air)
{
    using namespace ThamesVelo102;
    using namespace ThamesCircuit96;
    const auto& Drive=Bike.Drive;
    const bool On=Race.InMotion(),Reverse=Bike.Reverse99>0.;
    const auto Led=LondonRide::Gauge99(Drive.gear,Bike.Speed*.01,Drive.cadence,Bike.bPedal,Air,Drive.GearScale99());
    const bool Up=Led.shift==1&&!Reverse,Down=Led.shift==-1&&!Reverse&&Bike.Speed>80.;
    const bool Clean=Drive.clean99>0.&&!Reverse;
    const int V=FMath::Clamp(FMath::RoundToInt((Bike.Speed+Bike.Reverse99)*.036),0,999);
    const double X=D.X-335.,Y=D.Y-203.;
    const auto& Kit=Race.Fx;
    EGift98 Current=EGift98::Strip;
    const double Left=On?Kit.Duration99(Current):0.;
    const bool Full=On&&Kit.Pocket!=EGift98::Strip;
    const bool Wing=On&&Kit.Soaring;
    const bool Icon=Full||Left>.0||Wing;
    Shade(D,X+155.,Y+78.,668.,Icon?435.:348.,.72f);
    Shade(D,X+137.,Y+75.,485.,308.,.36f);
    if(On&&!Icon&&Race.Format!=0&&Race.Phase==ThamesCircuit96::EPhase::Run){
        const bool Kicking=Race.Kick107>0.,Armed=Kit.ReleaseTime>0.;
        const double Wake=FMath::Clamp(Kicking?Race.Kick107/2.05:Armed?1.:Kit.DraftTime/1.35,0.,1.);
        if(Wake>.01||Race.Shelter>.06){
            const double Row=Y-36.;
            const uint32 Hue=Kicking?Sun:Armed?Porcelain:0x80DAFF;
            Shade(D,X+139.,Row,477.,99.,.49f);
            for(int I=-1;I<=1;++I){
                Stroke(D,X+2.,Row+I*7.,X+12.,Row+I*4.,Hue,1.9f,.86f);
                Stroke(D,X+12.,Row+I*4.,X+26.,Row+I*4.,Hue,1.9f,.93f);
            }
            Cap(D,Kicking?TEXT("超车"):Armed?TEXT("就绪"):TEXT("尾流"),X+37.,Row,16.,Hue,0,true);
            for(int I=0;I<12;++I){
                const double Start=X+89.+I*10.;
                Stroke(D,Start,Row+3.,Start+5.,Row-3.,Hue,3.1f,I<Wake*12.?1.f:.27f);
            }
            Cap(D,Kicking?FString::Printf(TEXT("%.1fs"),Race.Kick107):Armed?FString(TEXT("Shift")):FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Wake*100.)),X+281.,Row,16.,Hue,2,true);
        }
    }
    if(Icon){
        const auto K=Full?Kit.Pocket:Wing?EGift98::Wing:Current;
        const double Row=Y-35.;
        const double Pulse=!D.U.bReduced100&&Kit.Pop99>0.?FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(Kit.Pop99,0.,1.)):0.;
        const uint32 Light=K==EGift98::Grip?0xFFBD53:GiftHue99(K);
        const bool Two=Full&&Kit.Extra99!=EGift98::Strip;
        Shade(D,X+137.,Row,551.,152.,.51f);
        if(K==EGift98::Grip){
            Stamp(D,125,X+18.,Row+1.2,28.,28.,Carbon,.83f);
            Stamp(D,125,X+18.,Row,28.+Pulse*4.,28.+Pulse*4.,Light);
        }else Badge(D,K,X+18.,Row,29.+Pulse*4.,Light);
        Cap(D,Gift98(K),X+43.,Row,19.2,Porcelain,0,true,Two?119.:154.);
        if(Two)Badge(D,Kit.Extra99,X+190.,Row,23.,GiftHue99(Kit.Extra99));
        if(Full||Wing){
            Cap(D,Full?TEXT("X"):TEXT("S"),X+228.,Row,17.7,Sun,1,true);
            Cap(D,Full?TEXT("使用"):TEXT("收翼"),X+281.,Row,16.8,Porcelain,2);
        }else Cap(D,FString::Printf(TEXT("%.1f s"),Left),X+281.,Row,17.2,Light,2,true);
        if(Full&&(Left>.0||Wing)){
            Shade(D,X+147.,Row-30.,404.,75.,.36f);
            const FString State=Wing?TEXT("河风飞翼     S   收翼"):FString::Printf(TEXT("%s     %.1f s"),Gift98(Current),Left);
            Cap(D,State,X+281.,Row-30.,15.8,GiftHue99(Wing?EGift98::Wing:Current),2,true,235.);
        }
    }
    // 84 rpm lights ten vanes. Peak amber and vermilion coincide with
    // a real shift request. Do not animate the strip at constant cadence.
    static constexpr uint32 Ink[15]={
        0x89DCE4,0x9EE3DF,0xACEAD4,0xBEECC9,0xD2F0C4,
        0xE5F2C9,0xF2F3CC,0xFFF1B1,0xFFE08E,0xFFCD65,
        0xFFB855,0xFF9F4D,0xFF8653,0xFF694B,0xFF5346
    };
    const int Lit=Reverse?0:FMath::Clamp(FMath::RoundToInt((Led.rpm-37.)/4.8),0,15);
    for(int i=0;i<15;++i){
        const double X0=X+12.15+18.62*i;
        Stamp(D,123,X0,Y+7.5,18.9,7.7,Carbon,.46f);
        Stamp(D,123,X0,Y+7.,18.3,6.1,i<Lit?Ink[i]:Porcelain,i<Lit?1.f:.30f);
    }
    const bool Wide=V>=100;
    Numerals(D,FString::Printf(TEXT("%02d"),V),X-2.,Y+65.,Wide?73.:93.,Porcelain);
    const double Unit=X+(Wide?161.:148.);
    Stamp(D,126,Unit,Y+88.,Wide?48.:54.,62.,Carbon,.83f);
    Stamp(D,126,Unit,Y+87.,Wide?48.:54.,62.,Porcelain);
    Stroke(D,X+204.,Y+33.,X+186.,Y+103.,Porcelain,1.23f,.54f);
    Numerals(D,Reverse?FString(TEXT("R")):FString::FromInt(Drive.gear),X+236.,Y+65.,62.,Porcelain,true);
    if(!Reverse)Cap(D,TEXT("/8"),X+269.,Y+78.,15.4,0xE0DFDF,1,true);
    Cap(D,FString::Printf(TEXT("%d  rpm"),Reverse?0:FMath::RoundToInt(Led.rpm)),X+1.,Y+121.,16.7,0xE0DFDF,0,true);
    const TCHAR* Style=Race.Style==LondonRide::Mode::Manual?TEXT("专业"):Race.Style==LondonRide::Mode::Leisure?TEXT("休闲"):TEXT("运动");
    const FString Label=Clean?TEXT("精准升挡"):Reverse?TEXT("倒车"):Up?TEXT("E   ↑  升挡"):Down?TEXT("Q   ↓  降挡"):
        Air?TEXT("空中"):Bike.bBrake?TEXT("制动"):Bike.Flash>0.?Bike.TrickName99():Style;
    Cap(D,Label,X+277.,Y+121.,16.5,Clean?Acid:Up?Sun:Down?0xFFAC87:0xE0DFDF,2,Clean||Up||Down,157.);
    const double Reserve=FMath::Clamp(Drive.reserve,0.,1.);
    const uint32 Bar=Drive.spent||Reserve<.15?Signal:Reserve<.25?Sun:Porcelain;
    Stamp(D,124,X+9.,Y+156.,18.,18.,Carbon,.7f);
    Stamp(D,124,X+9.,Y+155.,18.,18.,Bar);
    Stroke(D,X+31,Y+154.65,X+219.,Y+154.65,Carbon,4.7f,.52f);
    Stroke(D,X+31,Y+154.,X+219.,Y+154.,Porcelain,2.6f,.32f);
    Stroke(D,X+31,Y+154.,X+31.+188.*Reserve,Y+154.,Bar,3.5f,1.f);
    Cap(D,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(100.*Reserve)),X+282.,Y+155.,16.,Bar,2,true);
}
}
