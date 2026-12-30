#include "ThamesPress100.h"
#include "ThamesReachAtlas.h"
#include "ThamesBanks.h"
#include "ThamesReachMark.h"
#include "ThamesAtlas.h"
#include "ThamesLocalGuide.h"
#include "ThamesStreets.h"
#include "CanvasTypes.h"
#include "Engine/Texture2D.h"

namespace ThamesCartography
{
    static constexpr ThamesStreets::FLabel ReachRoads[]={
#include "ThamesReachNames.inl"
    };
    constexpr uint32 River=0x297785,Nature=0x367656,Ink=0x213037,Gray=0x53626B,White=0xFFFFFF,
        Purple=0x8B55C0,Blue=0x165875,Teal=0x05635C,Faint=0xE7EDF0,Mist=0xE1F2F6;
    constexpr uint32 Marker[]={Gray,0x875A90,0xCE682D,0x407898,0x8F5A34,Teal,Gray};
    constexpr uint32 Letter[]={Gray,0x70449E,0x9B4A13,0x305D90,0x853B18,Teal,Gray};
    struct FCaption {double E,N;const TCHAR* Text;float Size;uint32 Tone;double Min,Max;};
    const FCaption Names[]={
        {-1200,1293,TEXT("苏  霍"),18,Gray,0.,1.05},{-153,1476,TEXT("布卢姆茨伯里"),17,Gray,0.,1.12},
        {1347,1546,TEXT("伦敦金融城"),19,Gray,0.,1.25},{2681,1150,TEXT("城  东"),18,Gray,0.,1.},
        {354,-353,TEXT("滑 铁 卢"),18,Gray,0.,.85},{1216,-477,TEXT("南 华 克"),19,Gray,0.,1.2},
        {-1382,-1271,TEXT("皮姆利科"),19,Gray,0.,1.25},{206,-1210,TEXT("兰 贝 斯"),19,Gray,0.,1.25},
        {244,-2402,TEXT("沃克斯豪尔"),18,Gray,0.,1.05},{-1328,-2061,TEXT("Nine Elms"),16,Gray,.46,1.6},
        {-1887,483,TEXT("梅  费  尔"),18,Gray,0.,1.25},{-2138,-2548,TEXT("巴特西公园"),16,Nature,0.,1.8},
        {1046,650,TEXT("泰 晤 士 河"),16,River,0.,1.8},{-768,-2118,TEXT("River Thames"),16,River,0.,2.1},
        {-788,-218,TEXT("圣詹姆斯公园"),19,Nature,1,2.7},{-728,300,TEXT("St James’s"),21,Gray,1,2.2},
        {-611,332,TEXT("The Mall"),15,Gray,1,4.3},{-363,298,TEXT("Whitehall"),15,Gray,1,5.9},
        {-486,-134,TEXT("白厅"),22,Gray,1,1.8},{-216,-47,TEXT("白厅花园"),16,Nature,1,4.4},
        {162,31,TEXT("Jubilee Gardens"),16,Nature,1,6.1},{430,-1,TEXT("Waterloo"),23,Gray,1,3.4},
        {574,237,TEXT("南岸"),24,Gray,1,2.5},{291,-19,TEXT("Shell Centre"),14,Gray,1.2,4.4},
        {-46,-105,TEXT("泰 晤 士 河"),19,River,1,5.2},{30,188,TEXT("River Thames"),16,River,1,4.1},
        {-701,-404,TEXT("Westminster"),22,Gray,1,2.5},{-379,-376,TEXT("议会广场"),15,Nature,1.25,12.},
        {-241,-558,TEXT("威斯敏斯特宫"),17,Gray,1,4.8},{-107,348,TEXT("Embankment"),16,Ink,1,9.},
        {288,-534,TEXT("圣托马斯医院"),18,0xC74255,1,6.},
        {-216,-323,TEXT("Bridge Street"),15,Gray,1.34,15.},
        
        {-338,-255,TEXT("Parliament Street"),15,Gray,2.5,15.},{-406,-190,TEXT("King Charles St"),15,Gray,2.,11.},
        {-322,-51,TEXT("Whitehall"),15,Gray,2.1,15.},{-166,-165,TEXT("Victoria Embankment"),14,Gray,2.,10.5},
        {117,-175,TEXT("The Queen’s Walk"),14,Gray,2.5,15.},{204,222,TEXT("Southbank Centre"),15,Gray,2.2,12.},
        {235,281,TEXT("Festival Terrace"),15,Gray,2.7,15.},{191,-279,TEXT("County Hall"),16,Gray,1.65,7.5},
        {201,-344,TEXT("Westminster Bridge Rd"),15,Gray,1,10.},{-546,-416,TEXT("Broad Sanctuary"),14,Gray,2.1,13.},
        {-382,-512,TEXT("Westminster Abbey"),16,Gray,1.8,11.},{-86,270,TEXT("Hungerford Bridge"),14,Gray,1.6,11.},
        {476,-208,TEXT("York Rd"),15,Gray,1,8.},{568,136,TEXT("Waterloo Bridge"),14,Gray,1,5.},
        {-370,403,TEXT("Trafalgar Square"),17,Gray,1.,6.},{-286,-314,TEXT("Bridge Street"),15,Gray,6.,17.}
    };
    constexpr const TCHAR* Notes[]={
        TEXT("横跨泰晤士河的金禧步行桥，可远眺伦敦眼。"),
        TEXT("南岸河畔的音乐厅，露台连接书店和餐馆。"),
        TEXT("从步道走到站台，可乘上缓慢转动的观景轮。"),
        TEXT("沿石砌河岸向南走，可到水族馆和桥头。"),
        TEXT("连接南岸与议会区的绿色拱桥。"),
        TEXT("伊丽莎白塔与威斯敏斯特宫东侧的观景点。"),
        TEXT("西敏寺外的步道，可沿教堂外墙和广场漫步。"),
        TEXT("从议会街向南可到达酒吧、议会商店与广场。"),
        TEXT("从议会街步入石砌拱廊与历史建筑之间。"),
        TEXT("穿过拱门，向西眺望铺满砂砾的阅兵场。"),
        TEXT("维多利亚堤岸旁的系泊餐船。"),
        TEXT("维多利亚堤岸的阶梯观景台。沿坡道下行，可隔河眺望伦敦眼。")
    };
    FString Metres(const FVector& A,const FVector& B)
    {
        const double N=FVector::Dist2D(A,B)/100.;
        if(N>999.9)return FString::Printf(TEXT("%.1f 公里"),N/1000.);
        return FString::Printf(TEXT("%d 米"),FMath::RoundToInt(N));
    }
    void Dot(FThamesInk& D,const FVector2D& P,float Yaw,float R)
    {
        auto A=FMath::DegreesToRadians(Yaw);
        FVector2D V(sin(A),-cos(A)),U(-V.Y,V.X);
        for(int I=0;I<=22;++I)
        {
            const double K=(I-11)/11.;
            auto T=P+(V+U*(.62*K))*R*3.3;
            D.Line(P.X,P.Y,T.X,T.Y,Blue,R*.24f,.18f);
        }
        D.Dot(P.X,P.Y,R+3,0x193545,.17f);
        D.Dot(P.X,P.Y,R+1.65,White);D.Dot(P.X,P.Y,R,0x095F8D);
    }
}
void AThamesHUD::DrawLondon(AThamesWalker& P,FThamesInk& D,bool Mini)
{
    using namespace ThamesCartography;
    using namespace ThamesUI;
    auto& V=P.UI;
    const float W=D.X,H=D.Y;
    const int Starts=ThamesPlan::Count,Total=ThamesLocalGuide::Total(P.Life.Shops.Num(),V.bReach);
    auto Project=[&](FVector A){return ThamesPlan::Screen(A);};
    const FVector MarkerPosition=P.MapPosition();
    const FVector2D Player=Project(MarkerPosition);
    FVector PhotoGoal;
    const bool bPhoto=P.BookPin96(PhotoGoal);
    auto CameraPin=[&D](FVector2D Q,double Radius)
    {
        D.Dot(Q.X,Q.Y,Radius+2,0xFFFFFF);
        D.Dot(Q.X,Q.Y,Radius,0x295962);
        D.Round(Q.X-.62*Radius,Q.Y-.34*Radius,1.24*Radius,.83*Radius,.15*Radius,0xFAE6BF);
        D.Box(Q.X-.36*Radius,Q.Y-.53*Radius,.45*Radius,.32*Radius,0xFAE6BF);
        D.Dot(Q.X,Q.Y+.03*Radius,.292*Radius,0x295962);
    };
    auto Chart=[&](FVector2D Left,FVector2D Size,FVector2D Top,FVector2D Area)
    {
        if(V.bReach)
        {
            if(P.ReachAtlas&&P.HighStreet)P.ReachAtlas->Draw(D,P.HighStreet.Get(),Left,Size,Top,Area);
            else
            {
                D.Box(Left.X,Left.Y,Size.X,Size.Y,0xEEF3F4);
                D.Print(TEXT("地图资源暂不可用"),Left.X+Size.X*.5,Left.Y+Size.Y*.5,15,Gray,1);
            }
            return;
        }
        UTexture2D* Map=P.HighStreet?P.HighStreet.Get():P.Plan.Get();
        const auto UV=P.HighStreet?(Top+FVector2D(270,45))/FVector2D(1440,900):Top/FVector2D(900,810);
        const auto Span=P.HighStreet?Area/FVector2D(1440,900):Area/FVector2D(900,810);
        if(Map)DrawTexture(Map,Left.X*D.S,Left.Y*D.S,Size.X*D.S,Size.Y*D.S,UV.X,UV.Y,Span.X,Span.Y,
            FLinearColor::White,BLEND_Opaque);
        else D.Box(Left.X,Left.Y,Size.X,Size.Y,0xE9EDE9);
    };
    if(Mini)
    {
        if(!V.bReach&&(Player.X<-144||Player.Y<0||Player.X>1068||Player.Y>813))return;
        const FVector2D Size(245,154),Origin(33,H-202),Centre=Origin+Size*.5;
        constexpr double Magnification=1.98;
        D.Box(Origin.X-3,Origin.Y-3,Size.X+6,Size.Y+31,ThamesPress100::Deep,.95f);
        D.Box(Origin.X-3,Origin.Y-3,41,2.5,ThamesPress100::Gold);
        Chart(Origin,Size,Player-Size*.5/Magnification,Size/Magnification);
        for(int J=0;J<Total;++J)
        {
            auto Q=(Project(P.Where(J))-Player)*Magnification;
            if(FMath::Abs(Q.X)>Size.X*.5-8||FMath::Abs(Q.Y)>Size.Y*.5-8)continue;
            const auto K=Centre+Q;
            D.Dot(K.X,K.Y,6,White);D.Dot(K.X,K.Y,4.5,ThamesReachMark::Tint(J,Marker[P.KindOfPlace(J)]));
        }
        if(P.Ride96.Active())P.CourseMap96(D,Centre,Magnification,true);
        if(bPhoto)
        {
            FVector2D Q=(Project(PhotoGoal)-Player)*Magnification;
            const double Clamp=FMath::Max(1.,FMath::Max(FMath::Abs(Q.X)/100.,FMath::Abs(Q.Y)/60.));
            Q/=Clamp;
            if(Q.SizeSquared()>22.*22.)CameraPin(Centre+Q,10.);
        }
        Dot(D,Centre,P.MapHeading(),7.4f);
        D.Print(TEXT("N"),Origin.X+230,Origin.Y+14,13,Gray,1,true,true);
        D.Print(P.Ride96.Active()?TEXT("I   地图"):P.RidingMetro()?TEXT("M   城市地图"):TEXT("M   地图"),Origin.X+7,Origin.Y+166,12.5,ThamesPress100::Parchment,0,true);
        if(V.bReach&&!P.RidingMetro()&&ThamesBanks::EdgeDistanceCM(MarkerPosition)<1050.)
        {
            D.Paper(Origin.X-3,Origin.Y-38,Size.X+6,29,9);
            D.Dot(Origin.X+11,Origin.Y-23,4,0x148770);
            D.Print(TEXT("接近漫游边界  ·  可沿绿线继续"),Origin.X+24,Origin.Y-23,13,0x20574C);
        }
        D.Print(TEXT("© OpenStreetMap contributors"),Origin.X+239,Origin.Y+166,10.5,ThamesPress100::Oat,2);
        return;
    }
    V.Bounds();
    // Keep the cursor transform exact as soon as the player drags or zooms.
    const double Open=V.bReduced100||V.bPointerDown||V.bFitReach||V.Selected>=0||V.bTyping||
        !FMath::IsNearlyEqual(V.Zoom,V.MapZoom100,.0001)?1.:ThamesPress100::Curve(1.-V.MapFade100/.284);
    TGuardValue<double> ZoomGuard(V.Zoom,V.Zoom*(1.+.24*(1.-Open)));
    const auto Site100=ThamesPress100::Nearby(MarkerPosition);
    Chart({0,0},V.Size,V.Grid({0,0}),V.Size/(V.Scale*V.Zoom));
    if(V.bReach)
    {
        const auto Edge=ThamesBanks::PhotoOutline();
        const auto ToScreen=[&](FVector2D N){return V.Point(Project(FVector(N,0.)));};
        double Along=0.;
        FVector2D A=ToScreen(Edge[0]);
        for(int I=1;I<Edge.Num();++I)
        {
            const auto B=ToScreen(Edge[I]),Delta=B-A;
            const double Length=Delta.Size();
            if(Length>.001&&FMath::Max(A.X,B.X)>78&&FMath::Min(A.X,B.X)<W&&FMath::Max(A.Y,B.Y)>0&&FMath::Min(A.Y,B.Y)<H)
            {
                const auto U=Delta/Length;
                for(double T=-Along;T<Length;T+=12.)
                {
                    if(T+6.5<=0.)continue;
                    const auto Start=A+U*FMath::Max(T,0.),End=A+U*FMath::Min(T+6.5,Length);
                    D.Line(Start.X,Start.Y,End.X,End.Y,0x8B7962,1.33f,.74f);
                }
            }
            Along=FMath::Fmod(Along+Length,12.);A=B;
        }
    }
    if(V.bNight)
    {
        // An optional route overlay includes the original paths but never constrains free movement.
        for(const auto& Path:P.Survey.Routes)
        {
            for(int J=34;J<Path.Steps.Num();J+=34)
            {
                auto A=V.Point(Project(Path.Steps[J-34].Feet)),B=V.Point(Project(Path.Steps[J].Feet));
                if(FMath::Max(A.X,B.X)<64||FMath::Min(A.X,B.X)>W||FMath::Min(A.Y,B.Y)>H||FMath::Max(A.Y,B.Y)<0)continue;
                D.Line(A.X,A.Y,B.X,B.Y,0x0274D2,3.1f,.79f);
            }
        }
    }
    TArray<FBox2D> Busy;
    auto Reserve=[&](double X,double Y,double SX,double SY)
    {
        FBox2D B(FVector2D(X,Y),FVector2D(X+SX,Y+SY));
        for(const auto& J:Busy)if(J.Intersect(B))return false;
        Busy.Add(B);return true;
    };
    const bool Card=!V.bCollapsed&&V.Selected>=0&&V.Selected<Total;
    auto Block=[&](double L,double T,double Wide,double High){Busy.Emplace(FVector2D(L,T),FVector2D(L+Wide,T+High));};
    Block(0,0,82,H);Block(80,0,W-80,78);
    if(!V.bCollapsed)Block(89,79,455,Card?578:715);
    Block(W-80,H-237,82,239);Block(82,H-122,128,122);
    if(V.bReach&&V.bCollapsed){Block(88,H-219,365,208);Block(0,H-47,W,47);}
    const FVector2D Here=V.Point(Player);
    Block(Here.X-20,Here.Y-23,40,46);
    const bool OnSite100=V.bCollapsed&&V.bReach&&!V.bFitReach&&Here.X>190&&Here.X<W-183&&Here.Y>160&&Here.Y<H-109;
    if(OnSite100)Block(Here.X-96,Here.Y-73,192,48);
    // All maps, lists and detail cards read the same visit flags. No writes to existing saves.
    constexpr int32 FirstStamp98=ThamesLocalGuide::ImprintsBegin98;
    constexpr int32 Stamps98=ThamesLocalGuide::ImprintsCount98;
    static_assert(Stamps98<=32);
    auto HasStamp98=[&](int32 PlaceID)
    {
        const int32 Index=PlaceID-FirstStamp98;
        return Index>=0&&Index<Stamps98&&(P.WalkMarks98&(1u<<Index))!=0;
    };
    auto Stamp98=[&](double CX,double CY)
    {
        D.Dot(CX,CY,7.4,White);
        D.Dot(CX,CY,6.2,0x126751);
        D.Line(CX-3.55,CY,CX-1.29,CY+2.38,White,1.75f);
        D.Line(CX-1.29,CY+2.38,CX+3.53,CY-2.88,White,1.75f);
    };
    auto Place=[&](int32 ID,bool Force)
    {
        const int Type=P.KindOfPlace(ID);
        const int J=ID-Starts;
        const bool Regional=ID>=ThamesLocalGuide::GalleryCount;
        const bool Wide=V.bReach&&V.Zoom<.54&&V.Category==0&&V.Query.IsEmpty();
        if(!Force&&Wide&&ID!=2&&ID!=5&&(!Regional||ID>81))return;
        if(!Force&&!Regional&&J>=0&&V.Category==0&&V.Query.IsEmpty()&&V.Zoom<1.85&&J!=9&&J!=15&&J!=18&&J!=14&&ID!=32&&ID!=33)return;
        if(!Force&&ID==7&&V.Zoom>=1.85&&V.Category==0&&V.Query.IsEmpty())return;
        auto Pt=V.Point(Project(P.Where(ID)));
        if(Pt.X<74||Pt.X>W-6||Pt.Y<7||Pt.Y>H-21)return;
        double X=Pt.X,Y=Pt.Y;
        const double R=Force?17.4:Wide?10.1:V.Zoom>2.21?13:11.65;
        if(!Reserve(X-R-2,Y-R-2,R*2+4,R*2+4)&&!Force)
        {
            // The nearest doorway can lie under the player's arrow. Offset its label, never the destination.
            if(J<0||V.Zoom<1.65||(Pt-Here).Size()>48.)return;
            const FVector2D Leaders[]={{39,-29},{-39,29},{-43,-26},{46,28},{0,55}};
            bool Space=false;
            for(const auto& Off:Leaders)
            {
                const auto B=Here+Off;
                if(B.X<100||B.Y<92||B.X>W-22||B.Y>H-35)continue;
                if(!Reserve(B.X-R-2,B.Y-R-2,R*2+4,R*2+4))continue;
                X=B.X;Y=B.Y;Space=true;break;
            }
            if(!Space)return;
            D.Line(Pt.X,Pt.Y,X,Y,White,3.1f,.95f);
            D.Line(Pt.X,Pt.Y,X,Y,Letter[Type],1.3f,.83f);
        }
        const uint32 Hue=Force?0xD63426:ThamesReachMark::Tint(ID,Marker[Type]);
        const uint32 Tone=Force?0x95311F:ThamesReachMark::Tint(ID,Letter[Type]);
        bool Wheel=ID==2,Tower=ID==5;
        if(Force)
        {
            D.Line(X,Y-19,X,Y,Hue,3.8f);
            for(int H0=0;H0<22;H0++)
            {
                double Width=H0*.53;
                D.Line(X-Width,Y-H0,X+Width,Y-H0,Hue,1.47f);
            }
            Y-=31;
        }
        if((Wheel||Tower)&&!Force)
        {
            const int C=0x637682;
            if(Wheel)
            {
                D.Dot(X,Y,18,White,.92f);D.Dot(X,Y,16,C);D.Dot(X,Y,14,White);
                for(int K=0;K<12;++K)
                {
                    float A=K*PI/6;D.Dot(X+15.71*cos(A),Y+15.71*sin(A),2.12,C);
                }
                D.Line(X,Y,X-6,Y+17,C,2);D.Line(X,Y,X+6,Y+17,C,2);D.Dot(X,Y,2.3,C);
            }
            else
            {
                D.Round(X-7,Y-15,14,34,2,White);
                D.Box(X-4.5f,Y-13,9,30,C);D.Dot(X,Y-7,3.2f,White);D.Line(X,Y-13,X,Y-24,C,1.7f);
                D.Line(X-4,Y-13,X,Y-21,C,2);D.Line(X+4,Y-13,X,Y-21,C,2);
                D.Box(X-6,Y+13,12,4,C);
            }
        }
        else
        {
            D.Dot(X,Y+1,R+2.6f,0x152C3C,.17f);
            D.Dot(X,Y,R+1.76,White);
            D.Dot(X,Y,R,Hue);
            if(Force)D.Dot(X,Y,6.5,0x93291C);
            else ThamesReachMark::Icon(D,ID,Type,X,Y,R);
        }
        if(HasStamp98(ID)&&!Mini&&(Force||V.Zoom>=1.8))Stamp98(X+R*.83,Y+R*.73);
        D.Hit(Pin+ID,X-16,Y-16,32,Force?48:32);
        FString Label=P.PlaceTitle(ID);
        if(Wide&&ID==5)Label=TEXT("大本钟");
        const auto* Local=ThamesLocalGuide::Find(ID);
        FString Sub=Local&&Label!=Local->English?FString(Local->English):J<0?FString(ThamesPlan::Stops[ID].English):FString();
        if(Wide&&!Force)Sub.Reset();
        float A=FMath::Min(189.,FMath::Max(Label.Len()*(J>=0&&!Local?10.:17.1),Sub.Len()*7.61)+9.);
        if(Wide&&ID==73)A=71.f;
        if(Label.Contains(TEXT("铺"))||Label.Contains(TEXT("店")))A=FMath::Max(A,154.f);
        float Height=Sub.IsEmpty()?23:38;
        const FVector2D Sides[]={{X+R+6,Y-Height*.5},{X-A-R-6,Y-Height*.5},{X-A*.5,Y+R+9},{X-A*.5,Y-R-Height-7}};
        for(int C=0;C<4;C++)
        {
            const FVector2D L=Sides[(C+(Wide&&Wheel?0:Wide&&Tower?1:(Wheel||Tower)?2:0))%4];
            if(L.X<82||L.Y<82||L.X+A>W-4||L.Y+Height>H-14)continue;
            if(!Reserve(L.X,L.Y,A,Height))continue;
            D.Print(Label,L.X+.5*A,L.Y+11.5,Force?17.7:15.5,Tone,1,true,true,A-3);
            if(!Sub.IsEmpty())D.Print(Sub,L.X+.5*A,L.Y+29,12.8f,Tone,1,false,true,A-4);
            D.Hit(Pin+ID,L.X,L.Y,A,Height);break;
        }
    };
    if(V.Selected>=0)Place(V.Selected,true);
    const bool OverviewPins=V.bReach&&V.Zoom<.54&&V.Category==0&&V.Query.IsEmpty();
    if(OverviewPins)for(int ID:{5,2})if(ID!=V.Selected)Place(ID,false);
    if(Card&&V.bReach&&(V.Selected>=ThamesLocalGuide::GalleryCount||V.Selected==2||V.Selected==5))
    {
        const auto* Local=ThamesLocalGuide::Find(V.Selected);
        const auto Stop=V.Point(Project(Local?Local->Feet():P.StandingPlace(V.Selected)));
        const auto Landmark=V.Point(Project(P.Where(V.Selected)));
        if((Stop-Landmark).Size()>34.&&Stop.X>558&&Stop.X<W-30&&Stop.Y>109&&Stop.Y<H-60)
        {
            D.Dot(Stop.X,Stop.Y,9.,White);
            D.Dot(Stop.X,Stop.Y,6.75,0x248361);
            D.Dot(Stop.X,Stop.Y,2.55,White);
            Block(Stop.X-9,Stop.Y-9,18,18);
            if(Stop.X+93<W&&Reserve(Stop.X+11,Stop.Y-12,83,24))
                D.Print(TEXT("步行落点"),Stop.X+15,Stop.Y,14,0x17593C,0,true,true);
        }
    }
    for(int ID:V.Search)if(ID!=V.Selected&&ID>=0&&ID<Total&&!(OverviewPins&&(ID==2||ID==5)))Place(ID,false);
    // When filtering, retain a few neighbouring premises to help the player orient.
    if(V.Selected>=0&&V.Zoom>=4.1&&(!V.Query.IsEmpty()||V.Category!=0))
    {
        for(int ID=0;ID<Total;++ID)
        {
            if(ID==V.Selected||V.Search.Contains(ID))continue;
            const auto At=V.Point(Project(P.Where(ID)));
            if(At.X<100||At.X>W-20||At.Y<94||At.Y>H-36)continue;
            if(!Reserve(At.X-9,At.Y-9,18,18))continue;
            const int Type=P.KindOfPlace(ID);
            D.Dot(At.X,At.Y,8.3,White);D.Dot(At.X,At.Y,6.97,ThamesReachMark::Tint(ID,Marker[Type]),.9f);
            ThamesReachMark::Icon(D,ID,Type,At.X,At.Y,6.4);
            D.Hit(Pin+ID,At.X-10,At.Y-10,20,20);
            const FString Label=P.PlaceTitle(ID);
            float Wide=0.f;for(auto C:Label)Wide+=C>127?13.6f:7.71f;
            Wide=FMath::Min(Wide+8.f,172.f);
            for(int Side:{1,-1})
            {
                const double X=At.X+(Side==1?11:-11-Wide);
                if(X<83||X+Wide>W-9||!Reserve(X,At.Y-10,Wide,20))continue;
                D.Print(Label,X+.5*Wide,At.Y,13.42f,Letter[Type],1,false,true,Wide-4.f,.84f);
                D.Hit(Pin+ID,X,At.Y-10,Wide,20);break;
            }
        }
    }
    // Passenger stops have surveyed coordinates in the same east/north frame as the street plan.
    // They are printed features, separate from destinations where the player can safely arrive.
    if(V.Zoom>=1.17&&V.Category==0&&V.Query.IsEmpty())
    {
        struct StopKey{float East,North;int32 Kind;const TCHAR* Caption;};
        static const StopKey Signs[]={
            {-255,-287,0,TEXT("Westminster")},{49,-46,1,TEXT("London Eye Pier")},{-132,-241,1,TEXT("Westminster Pier")},
            {-184,-256,2,TEXT("K")},{121,-347,2,TEXT("D")},{-365,22,2,nullptr},{127,-332,2,nullptr},
            {-382,-421,2,TEXT("P")},{-581,-567,2,TEXT("X")},{-276,-320,2,TEXT("H")},{-336,-19,2,nullptr},
            {-341,29,2,nullptr},{-362,9,2,nullptr},{-325,-165,2,TEXT("F")},{-352,-238,2,TEXT("A")},
            {-354,-267,2,TEXT("C")},{-328,-269,2,TEXT("G")},{-437,-367,2,TEXT("Q")},{-536,-505,2,nullptr}
        };
        for(auto& Sign:Signs)
        {
            const int K=Sign.Kind;
            if(K==2&&V.Zoom<3.7)continue;
            auto Q=V.Point(Project(FVector(Sign.North*100.,Sign.East*100.,0)));
            double X=Q.X,Y=Q.Y;
            if(X<93||Y<83||X>W-9||Y>H-29||!Reserve(X-11,Y-11,22,22))continue;
            if(K==0)
            {
                D.Dot(X,Y,11.3,White);D.Dot(X,Y,9.5,0xD73D40);D.Dot(X,Y,5.7,White);
                D.Round(X-11,Y-2.4,22,4.8,1,0x294D97);
            }
            else if(K==1)
            {
                D.Round(X-10,Y-10,20,20,5,White);D.Round(X-9,Y-9,18,18,4,0x3184BA);
                D.Round(X-2,Y-5,4,4,1,White);D.Box(X-5,Y-2,10,1.6,White);
                D.Line(X-5,Y+.2f,X,Y+2.7f,White,2.2f);D.Line(X+5,Y+.2f,X,Y+2.7f,White,2.2f);
                D.Line(X-4,Y+5,X+4,Y+5,White,1.1f);
            }
            else
            {
                D.Round(X-7,Y-7,14,14,3,White);D.Round(X-6,Y-6,12,12,2,0x597E9A);
                D.Round(X-3.5,Y-4,7,4.3,1,White);
                D.Dot(X-2.3,Y+2.8,1,White);D.Dot(X+2.3,Y+2.8,1,White);
            }
            if(!Sign.Caption||(K==2&&V.Zoom<5.6))continue;
            double L=K==2?10:14,A=K==2?14:FCString::Strlen(Sign.Caption)*7.23;
            if(X+L+A<W&&Reserve(X+L,Y-10,A,20))D.Print(Sign.Caption,X+L,Y,K==2?12.:14.,0x406F93,0,false,true,A);
        }
    }
    // Road names follow the local tangent of the OSM line, with a screen-space
    // exclusion area for the pin itself and the open cards. The centre of a
    // clipped label must remain on the pavement at every zoom and DPI scale.
    if(D.Canvas.Canvas&&V.Zoom>=(V.bReach?1.:1.8))
    {
        struct FUsedRoad {const TCHAR* Word;FVector2D At;};
        TArray<FUsedRoad,TInlineAllocator<48>> UsedRoads;
        const TConstArrayView<ThamesStreets::FLabel> Roads=V.bReach?
            TConstArrayView<ThamesStreets::FLabel>(ReachRoads):TConstArrayView<ThamesStreets::FLabel>(ThamesStreets::Labels);
        for(const auto& Street:Roads)
        {
            if(V.Zoom<Street.At)continue;
            const FVector2D At=V.Point(Project(FVector(Street.Y*100.,Street.X*100.,0.)));
            if(At.X<85||At.Y<83||At.X>W-16||At.Y>H-29)continue;
            const float Size=Street.Kind==1?14.5f:Street.Kind==2?13.45f:12.71f;
            const double TextSpan=FCString::Strlen(Street.Name)*Size*.577+17.;
            bool Already=false;
            for(const auto& Label:UsedRoads)
                if(FCString::Strcmp(Street.Name,Label.Word)==0 && (Label.At-At).SizeSquared()<FMath::Square(FMath::Max(TextSpan*1.49,362.)))
                {Already=true;break;}
            if(Already)continue;
            const double A=FMath::DegreesToRadians(Street.Bearing),C=FMath::Abs(FMath::Cos(A)),S=FMath::Abs(FMath::Sin(A));
            const double SX=TextSpan*C+18.*S,SY=TextSpan*S+18.*C;
            if(At.X-SX*.5<85||At.X+SX*.5>W-8||At.Y-SY*.5<81||At.Y+SY*.5>H-14)continue;
            if(!Reserve(At.X-SX*.5,At.Y-SY*.5,SX,SY))continue;
            UsedRoads.Add(FUsedRoad{Street.Name,At});
            const FMatrix Pose=FRotationMatrix(FRotator(0.,Street.Bearing,0.))*FTranslationMatrix(FVector(At.X*D.S,At.Y*D.S,0.));
            D.Canvas.Canvas->PushRelativeTransform(Pose);
            D.Print(Street.Name,0.,0.,Size,Street.Kind==3?0x5C747C:0x4B606B,1,false,true,static_cast<float>(TextSpan-8.));
            D.Canvas.Canvas->PopTransform();
        }
    }
    for(auto& Name:Names)
    {
        if(!V.bReach&&Name.Min<1.)continue;
        if(V.Zoom<Name.Min||V.Zoom>Name.Max)continue;
        if(V.Zoom>=2.9&&((Name.Tone==Gray||Name.Tone==Ink)&&FCString::Strlen(Name.Text)>6))
        {
            bool IsRoad=false;
            for(const auto& Street:ThamesStreets::Labels)if(FCString::Stricmp(Name.Text,Street.Name)==0){IsRoad=true;break;}
            if(IsRoad)continue;
        }
        auto At=V.Point(Project(FVector(Name.N*100,Name.E*100,0)));
        float Width=0.f;for(const TCHAR* Ch=Name.Text;*Ch;++Ch)Width+=Name.Size*(*Ch>127?1.04f:.62f);
        if(At.X<76+Width*.5||At.X>W-Width*.5||At.Y<16||At.Y>H-17)continue;
        if(!Reserve(At.X-Width*.5,At.Y-11,Width,22))continue;
        D.Print(Name.Text,At.X,At.Y,Name.Size,Name.Tone,1,false,true);
    }
    if(P.Ride96.Active())P.CourseMap96(D,FVector2D::ZeroVector,1.,false);
    if(bPhoto)
    {
        const auto Q=V.Point(Project(PhotoGoal));
        if(Q.X>102.&&Q.X<W-29.&&Q.Y>95.&&Q.Y<H-47.)
        {
            D.Print(TEXT("摄影点"),Q.X,Q.Y-29.,16,0x1F5859,1,true,true);
            if((Q-Here).SizeSquared()>22.*22.)CameraPin(Q,14.);
        }
    }
    if(OnSite100)
    {
        const double L=Here.X-89,T=Here.Y-68;
        D.Box(L,T,178,33,ThamesPress100::Navy,.96f);
        D.Box(L+8,T+11,3,11,ThamesPress100::Gold);
        D.Print(Site100.Name,Here.X+2,T+16,16.8f,ThamesPress100::Parchment,1,true,false,159);
        D.Line(Here.X,T+32,Here.X,Here.Y-17,ThamesPress100::Navy,1.5f);
    }
    if(Here.X>74&&Here.X<W&&Here.Y>5&&Here.Y<H)Dot(D,Here,P.MapHeading(),9.6f);
    // Shared enamel fascia, not a second map surface. Positions remain identical to the text entry overlay.
    D.Box(0,0,80,H,ThamesPress100::Navy);
    D.Box(80,0,W-80,82,ThamesPress100::Parchment,.98f);D.Box(80,81,W-80,1,0xA5B9B7);
    auto Rail=[&](int A,int Symbol,float Y0,const TCHAR* Title,bool On)
    {
        const bool Active=D.Hot(A)||On;
        if(Active)D.Box(0,Y0-22,3,Title?64:44,ThamesPress100::Gold);
        D.Icon(Symbol,39,Y0,14.3,Active?ThamesPress100::Gold:ThamesPress100::Oat);
        if(Title)D.Print(Title,39,Y0+30,14.2,Active?ThamesPress100::Gold:ThamesPress100::Parchment,1);
        D.Hit(A,3,Y0-25,74,Title?69:52);
    };
    Rail(Expand,15,40,nullptr,!V.bCollapsed);
    Rail(Saved,5,119,TEXT("已保存"),V.Category==5);
    Rail(Recent,6,205,TEXT("最近"),V.Category==6);
    Rail(All,14,291,TEXT("全景"),V.bFitReach);
    Rail(MapExit,12,H-75,TEXT("返回"),false);
    D.Box(98,16,437,54,White);D.Box(98,68,437,2,V.bTyping?Teal:0xA7BAB8);
    if(!V.bTyping)
    {
        FString Text=V.Query;
        if(Text.IsEmpty()&&Card)Text=P.PlaceTitle(V.Selected);
        if(Text.IsEmpty()&&V.Category==5)Text=TEXT("已保存的地点");
        if(Text.IsEmpty()&&V.Category==6)Text=TEXT("最近查看");
        D.Print(Text.IsEmpty()?TEXT("搜索伦敦地图"):Text,125,43,17.3f,Text.IsEmpty()?Gray:Ink,0,false,false,292);
    }
    D.Hit(ThamesUI::Find,99,16,325,54);
    int ClearOrFind=(!V.Query.IsEmpty()||Card||V.Category)?ThamesUI::Clear:ThamesUI::Find;
    D.Icon(ClearOrFind==ThamesUI::Clear?8:0,448,43,13,Gray);
    D.Hit(ClearOrFind,424,18,48,51);
    D.Line(476,30,476,56,Faint);
    D.Icon(17,505,43,16.5,Teal);D.Hit(Locate,478,18,55,51);
    const TCHAR* Captions[]={TEXT("全部地点"),TEXT("景点"),TEXT("餐厅"),TEXT("购物"),TEXT("咖啡与甜点")};
    float Chip=568.f;
    const int FilterOrder[]={2,4,1,3,0};
    for(int G:FilterOrder)
    {
        const float Size=G==0?118:G==4?145:90;
        if(Chip+Size>W-156)continue;
        int Code=ThamesUI::Category+G;bool On=G==V.Category&&G!=0;
        if(On||D.Hot(Code)){D.Box(Chip,19,Size,45,On?0xD8E7E1:Mist);D.Box(Chip,62,Size,2,Teal);}
        D.Icon(G==0?14:G,Chip+22,42.5,10.6,On?Teal:Ink);
        D.Print(Captions[G],Chip+40,42.5f,15.7f,On?Teal:Ink);
        D.Hit(Code,Chip,23,Size,39);
        Chip+=Size+11;
    }
    D.Box(W-151,17,128,49,D.Hot(MapExit)?Teal:ThamesPress100::Navy);
    D.Print(V.bFromSetup?TEXT("返回菜单"):V.bTitle?TEXT("返回首页"):TEXT("返回漫游"),W-87,41.5,16,ThamesPress100::Milk,1,true);
    D.Hit(MapExit,W-151,17,128,49);
    if(!V.bCollapsed)
    {
        const double Left=98,Width=437;
        if(Card)
        {
            int ID=V.Selected,Type=P.KindOfPlace(ID),J=ID-Starts;
            const bool IsShop=ID<ThamesLocalGuide::First&&P.Life.Shops.IsValidIndex(J);
            const auto* Extra=ThamesLocalGuide::Find(ID);
            const bool HasPage=Extra?*Extra->Site!=0:IsShop&&!P.Life.Shops[J].Website.IsEmpty();
            const FString Name=P.PlaceTitle(ID);
            FString CategoryName=Extra?FString(Extra->English):IsShop?P.Life.Shops[J].Category:FString(ThamesPlan::Stops[ID].English);
            if(V.bReach&&ID==73)CategoryName=TEXT("沃克斯豪尔   ·   Vauxhall");
            FString Address=Extra?FString(Extra->Address):IsShop?P.Life.Shops[J].Address:TEXT("Westminster   /   South Bank, London");
            FString Summary=Extra?FString(Extra->Note):IsShop?P.Life.Shops[J].Description:FString(Notes[ID]);
            FString Area=Extra?FString(Extra->Category):IsShop?P.Life.Shops[J].Area:TEXT("伦敦 · 景点与公共空间");
            D.Paper(Left,84,Width,562,2,0xFFFCF4);
            auto SmallButton=[&](int Code,int Icon,double X,double Y)
            {
                D.Dot(X,Y,17.5,D.Hot(Code)?Mist:White);
                D.Icon(Icon,X,Y,11.9,Gray);D.Hit(Code,X-20,Y-20,40,40);
            };
            if(P.GuidePictures&&ID<(P.GuidePictures->GetSizeY()/288)*4)
                DrawTexture(P.GuidePictures,Left*D.S,96*D.S,Width*D.S,188*D.S,(ID%4)*.25,((ID/4)*288.+15.)/P.GuidePictures->GetSizeY(),.25,221.18/P.GuidePictures->GetSizeY(),FLinearColor::White,BLEND_Opaque);
            else
            {
                D.Round(Left,84,Width,200,14,0xE9F3F6);
                Chart({Left,94},{Width,190},Project(P.Where(ID))-FVector2D(Width,190)/6.,FVector2D(Width,190)/3.);
                D.Dot(Left+218.5,187,27,ThamesReachMark::Tint(ID,Marker[Type]));
                ThamesReachMark::Icon(D,ID,Type,Left+218.5,187,21.);
            }
            SmallButton(ThamesUI::Return,12,Left+28,116);
            SmallButton(Collapse,8,Left+405,116);
            if(ID>=FirstStamp98&&ID<FirstStamp98+Stamps98)
            {
                Summary.ReplaceInline(TEXT("到标记旁按 E 收集本次漫游纪念章。"),TEXT("到标记旁按 E 盖章，印记会自动保存。"));
                int32 Got=0;
                for(int32 J98=0;J98<Stamps98;++J98)if(HasStamp98(FirstStamp98+J98))++Got;
                const bool bDone98=HasStamp98(ID);
                const double X98=Left+22,Y98=252.;
                D.Round(X98,Y98-16,208,32,15,bDone98?0x125F50:0x14354B,.975f);
                D.Print(FString::Printf(TEXT("%s    ·    漫游印记  %02d / %02d"),bDone98?TEXT("已收集"):TEXT("未收集"),Got,Stamps98),X98+104,Y98,14.5f,White,1,true);
            }
            D.Print(Name,Left+23,322,26,Ink,0,true,false,391);
            D.Print(CategoryName,Left+24,360,16,Letter[Type],0,false,false,270);
            D.Print(Metres(MarkerPosition,P.Where(ID)),Left+410,360,15.5,Gray,2);
            D.Print(Area,Left+24,390,16,Gray);
            D.Line(Left+23,413,Left+412,413,Faint,1.1f);
            int TotalButtons=HasPage?4:3;
            for(int I=0;I<TotalButtons;++I)
            {
                bool Star=V.Stars.Contains(ID);
                int Codes[]={Go,Save,OpenMap,OpenWeb};
                const TCHAR* Labels[]={TEXT("前往"),Star?TEXT("已保存"):TEXT("保存"),TEXT("Google 地图"),HasPage?(Extra?TEXT("官方网站"):*P.Life.Shops[J].Verified):TEXT("")};
                int Types[]={17,Star?21:5,14,13};
                double Xpos=Left+11+(I+.5)*(Width-22)/TotalButtons;
                bool Lit=I==0||(I==1&&Star);
                D.Dot(Xpos,453,22,Lit?Teal:D.Hot(Codes[I])?0xCFEFF2:Mist);
                D.Icon(Types[I],Xpos,453,13.4,Lit?White:Teal);
                D.Print(Labels[I],Xpos,493,14.45f,Teal,1,false,false,98.f);
                D.Hit(Codes[I],Xpos-45,426,90,80);
            }
            D.Line(Left+23,519,Left+412,519,Faint,1);
            D.Icon(7,Left+29,547,10,Teal);D.Print(Address,Left+53,547,15.7f,Ink,0,false,false,354.f);
            // Keep directions at the same type size as other details. Prefer a
            // sentence or a phrase boundary in the two lines below the address.
            int32 Cut=0;
            if(Summary.Len()>24)
            {
                int32 Cost=MAX_int32;
                for(int32 K=FMath::Max(5,Summary.Len()/2-6);K<FMath::Min(Summary.Len()-3,Summary.Len()/2+8);++K)
                {
                    const bool Pause=FString(TEXT("。，；、！： ")).Contains(Summary.Mid(K-1,1));
                    const int32 Weight=FMath::Abs(2*K-Summary.Len())+(Pause?0:15);
                    if(Weight<Cost){Cost=Weight;Cut=K;}
                }
            }
            if(Cut>0)
            {
                D.Print(Summary.Left(Cut),Left+22,578,15.6f,Gray,0,false,false,393.f);
                D.Print(Summary.Mid(Cut),Left+22,602,15.6f,Gray,0,false,false,393.f);
                if(IsShop)D.Print(TEXT("营业和出入条件请以现场为准"),Left+22,627,13,Gray);
            }
            else
            {
                D.Print(Summary,Left+22,582,15.6f,Gray,0,false,false,393.f);
                D.Print(IsShop?TEXT("营业和出入条件请以现场为准"):TEXT("抵达后可以自由步行"),Left+22,616,14,Gray);
            }
        }
        else
        {
            int Count=V.Search.Num(),Shown=FMath::Clamp(Count-V.Start,0,7);
            int Rows=FMath::Max(Shown,1);
            D.Paper(Left,84,Width,137+Rows*77,17);
            FString Label=V.Category==5?TEXT("已保存"):V.Category==6?TEXT("最近查看"):V.Category?FString(Captions[V.Category]):TEXT("附近地点");
            D.Print(Label,Left+23,117,20,Ink,0,true);
            D.Print(FString::Printf(TEXT("%d 个地点"),Count),Left+360,117,14.8f,Gray,2);
            D.Icon(8,Left+403,117,12,Gray);D.Hit(Collapse,Left+378,95,50,44);
            if(!Count)
                D.Print(V.Category==5?TEXT("在地点详情里选择保存"):V.Category==6?TEXT("还没有浏览记录"):TEXT("没有找到，试试地标、街名或店名"),Left+24,193,16,Gray);
            for(int K=0;K<Shown;K++)
            {
                int ID=V.Search[V.Start+K];int G=P.KindOfPlace(ID);
                float Y0=149+77*K;
                const auto* More=ThamesLocalGuide::Find(ID);
                const FString Desc=More?FString(More->English)+TEXT("   ·   ")+More->Category:ID<Starts?FString(ThamesPlan::Stops[ID].English):P.Life.Shops[ID-Starts].Category+TEXT("   ·   ")+P.Life.Shops[ID-Starts].Area;
                if(D.Hot(List+ID))D.Round(Left+7,Y0,Width-14,76,9,0xF1F7FA);
                else D.Line(Left+18,Y0,Left+412,Y0,Faint);
                D.Dot(Left+34,Y0+37,15.5,ThamesReachMark::Tint(ID,Marker[G]));
                ThamesReachMark::Icon(D,ID,G,Left+34,Y0+37,14.28);
                if(HasStamp98(ID))Stamp98(Left+46,Y0+48);
                D.Print(P.PlaceTitle(ID),Left+65,Y0+25,18.3f,Ink,0,true,false,253.f);
                D.Print(Metres(MarkerPosition,P.Where(ID)),Left+408,Y0+26,14.7f,Gray,2);
                D.Print(Desc,Left+65,Y0+53,14.3f,Gray,0,false,false,342);
                D.Hit(List+ID,Left+7,Y0,Width-14,76);
            }
            const float Y0=182+77*Rows;
            D.Print(Count?FString::Printf(TEXT("%d – %d   /   %d"),V.Start+1,V.Start+Shown,Count):FString(),Left+24,Y0,15,Gray);
            for(int I=0;I<2;I++)
            {
                int Code=I?NextList:PrevList;
                bool Live=I?V.Start+Shown<Count:V.Start>0;
                D.Icon(I?11:12,Left+335+I*54,Y0,11.7,Live?Teal:0xC2CCCC);
                if(Live)D.Hit(Code,Left+311+I*54,Y0-22,47,44);
            }
        }
    }
    D.Paper(W-65,H-216,43,43,2);
    D.Icon(7,W-43.5,H-194.5,13,D.Hot(Locate)?Blue:Gray);D.Hit(Locate,W-65,H-216,43,43);
    D.Paper(W-65,H-159,43,91,2);
    D.Icon(9,W-43.5,H-137,12,D.Hot(ZoomIn)?Blue:Ink);
    D.Icon(10,W-43.5,H-91,12,D.Hot(ZoomOut)?Blue:Ink);
    D.Line(W-55,H-114,W-31,H-114,Faint,1);
    D.Hit(ZoomIn,W-65,H-159,43,45);
    D.Hit(ZoomOut,W-65,H-114,43,45);
    D.Paper(101,H-117,100,87,2,V.bNight?Mist:White);
    D.Icon(22,151,H-85,16,V.bNight?Blue:Gray);
    D.Print(V.bNight?TEXT("隐藏路线"):TEXT("导览路线"),151,H-54,14,Gray,1);
    D.Hit(BaseMap,105,H-117,92,87);
    if(V.bReach&&V.bCollapsed)
    {
        const double X=101,Y=H-208;
        D.Box(X,Y,338,81,ThamesPress100::Navy,.969f);
        D.Box(X,Y,4,81,ThamesPress100::Gold);
        D.Print(V.bFitReach?FString(TEXT("伦敦漫游")):Site100.Name,X+21,Y+23,19,ThamesPress100::Milk,0,true,false,299);
        D.Print(V.bFitReach?FString(TEXT("步行  7.33 km²      摄影  12.90 km²")):Site100.Tag,X+21,Y+56,15.6,ThamesPress100::Cold,0,false,false,292);
        if(!V.bFitReach&&Site100.Nearest<450&&!Site100.Standing&&Site100.Bridge>=0){
            D.Print(FString::Printf(TEXT("近 %s"),ThamesBend100::Crossings[Site100.Bridge].ZH),X+320,Y+24,13,ThamesPress100::Water,2,false,false,124);}
    }
    if(Open<1.)D.Box(0,0,W,H,ThamesPress100::Navy,float(.42*(1.-Open)));
    D.Box(W-559,H-23,560,24,White,.9f);
    D.Print(TEXT("© OpenStreetMap contributors   ·   Environment Agency"),W-543,H-12,11.5,Gray);
    const double Base=V.Zoom*V.Scale*.75;
    const int ScaleM=Base<.32?500:Base<.82?200:Base<1.7?100:Base<3.4?50:Base<7.8?20:10;
    const double Length=Base*ScaleM;
    D.Print(FString::Printf(TEXT("%d 米"),ScaleM),W-37-Length,H-12,11.8f,Gray,2);
    D.Line(W-23-Length,H-10,W-23,H-10,Gray,1.2f);
    D.Line(W-23-Length,H-14,W-23-Length,H-8,Gray,1.2f);
    D.Line(W-23,H-14,W-23,H-8,Gray,1.2f);
}
