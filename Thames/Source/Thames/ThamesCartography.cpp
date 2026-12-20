#include "ThamesInk.h"
#include "ThamesKensington.h"
#include "ThamesAtlas.h"
#include "ThamesLocalGuide.h"
#include "ThamesStreets.h"
#include "CanvasTypes.h"
#include "Engine/Texture2D.h"

namespace ThamesCartography
{
    constexpr uint32 River=0x297785,Nature=0x367656,Ink=0x213037,Gray=0x53626B,White=0xFFFFFF,
        Purple=0x8B55C0,Blue=0x1464CC,Teal=0x007B86,Faint=0xE7EDF0,Mist=0xE1F2F6;
    constexpr uint32 Marker[]={Gray,0xA768E3,0xF57824,0x477DAC,0xB16A40,Teal,Gray};
    constexpr uint32 Letter[]={Gray,0x70449E,0x9B4A13,0x305D90,0x853B18,Teal,Gray};
    struct FCaption {double E,N;const TCHAR* Text;float Size;uint32 Tone;double Min,Max;};
    const FCaption Names[]={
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
        D.Dot(P.X,P.Y,R+1.65,White);D.Dot(P.X,P.Y,R,0x1B78EB);
    }
}

void AThamesHUD::DrawLondon(AThamesWalker& P,FThamesInk& D,bool Mini)
{
    using namespace ThamesCartography;
    using namespace ThamesUI;
    auto& V=P.UI;
    const bool PlayerWest=P.Kensington&&FThamesKensington::West(P.Feet);
    const bool West=Mini?PlayerWest:P.bWestPage;
    const float W=D.X,H=D.Y;
    const int Starts=ThamesPlan::Count,Total=P.PlaceCount();
    auto OnPage=[&](int32 ID){return P.ValidPlace(ID)&&((ID>=ThamesLocalGuide::GalleryCount)==West);};
    auto Project=[&](FVector A){return ThamesPlan::Screen(A,West);};
    const FVector2D Player=Project(P.Feet);
    auto Chart=[&](FVector2D Left,FVector2D Size,FVector2D Top,FVector2D Area)
    {
        if(West)
        {
            const FVector2D UV=(Top-FVector2D(45,0))/ThamesPlan::WestSize;
            const FVector2D Span=Area/ThamesPlan::WestSize;
            DrawTexture(P.WestChart.Get(),Left.X*D.S,Left.Y*D.S,Size.X*D.S,Size.Y*D.S,
                UV.X,UV.Y,Span.X,Span.Y,FLinearColor::White,BLEND_Opaque);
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
        if(!West&&(Player.X<-144||Player.Y<0||Player.X>1068||Player.Y>813))return;
        const FVector2D Size(245,154),Origin(33,H-202),Centre=Origin+Size*.5;
        const double Magnification=West?1.98*.75/ThamesPlan::WestScale:1.98;
        D.Paper(Origin.X-3,Origin.Y-3,Size.X+6,Size.Y+29,6);
        Chart(Origin,Size,Player-Size*.5/Magnification,Size/Magnification);
        for(int J=0;J<Total;++J)
        {
            if(!OnPage(J))continue;
            auto Q=(Project(P.Where(J))-Player)*Magnification;
            if(FMath::Abs(Q.X)>Size.X*.5-8||FMath::Abs(Q.Y)>Size.Y*.5-8)continue;
            const auto K=Centre+Q;
            D.Dot(K.X,K.Y,6,White);D.Dot(K.X,K.Y,4.5,Marker[P.KindOfPlace(J)]);
        }
        Dot(D,Centre,P.Look.Yaw,7.4f);
        D.Print(TEXT("N"),Origin.X+230,Origin.Y+14,13,Gray,1,true,true);
        D.Print(TEXT("M   地图"),Origin.X+7,Origin.Y+165,12.5,Ink,0,true);
        D.Print(TEXT("© OpenStreetMap"),Origin.X+239,Origin.Y+165,10.5,Gray,2);
        return;
    }
    V.Bounds();
    Chart({0,0},V.Size,V.Grid({0,0}),V.Size/(V.Scale*V.Zoom));
    if(V.bNight)
    {
        // An optional route overlay includes the original paths but never constrains free movement.
        for(const auto& Path:P.Survey.Routes)
        {
            if(Path.Steps.IsEmpty()||FThamesKensington::West(Path.Steps[0].Feet)!=West)continue;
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
    const bool Card=!V.bCollapsed&&OnPage(V.Selected);
    auto Block=[&](double L,double T,double Wide,double High){Busy.Emplace(FVector2D(L,T),FVector2D(L+Wide,T+High));};
    Block(0,0,82,H);Block(80,0,W-80,78);
    if(!V.bCollapsed)Block(89,79,455,Card?578:715);
    Block(W-80,H-237,82,239);Block(82,H-122,128,122);
    const FVector2D Here=PlayerWest==West?V.Point(Player):FVector2D(-9999,-9999);
    Block(Here.X-10,Here.Y-10,20,20);
    auto Place=[&](int32 ID,bool Force)
    {
        if(!OnPage(ID))return;
        const int Type=P.KindOfPlace(ID);
        const int J=ID-Starts;
        if(!West&&!Force&&J>=0&&V.Category==0&&V.Query.IsEmpty()&&V.Zoom<1.85&&J!=9&&J!=15&&J!=18&&J!=14&&ID!=32&&ID!=33)return;
        if(!Force&&ID==7&&V.Zoom>=1.85&&V.Category==0&&V.Query.IsEmpty())return;
        auto Pt=V.Point(Project(P.Where(ID)));
        if(Pt.X<74||Pt.X>W-6||Pt.Y<7||Pt.Y>H-21)return;
        double X=Pt.X,Y=Pt.Y;
        const double R=Force?17.4:V.Zoom>2.21?13:11.65;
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
        const uint32 Hue=Force?0xD63426:Marker[Type];
        const uint32 Tone=Force?0x95311F:Letter[Type];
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
            else D.Icon(Type,X,Y,R*.81,White);
        }
        D.Hit(Pin+ID,X-16,Y-16,32,Force?48:32);
        FString Label=P.PlaceTitle(ID);
        const auto* Local=P.GuideEntry(ID);
        FString Sub=Local&&Label!=Local->English?FString(Local->English):J<0?FString(ThamesPlan::Stops[ID].English):FString();
        float A=FMath::Min(189.,FMath::Max(Label.Len()*(J>=0&&!Local?10.:17.1),Sub.Len()*7.61)+9.);
        if(Label.Contains(TEXT("铺"))||Label.Contains(TEXT("店")))A=FMath::Max(A,154.f);
        float Height=Sub.IsEmpty()?23:38;
        const FVector2D Sides[]={{X+R+6,Y-Height*.5},{X-A-R-6,Y-Height*.5},{X-A*.5,Y+R+9},{X-A*.5,Y-R-Height-7}};
        for(int C=0;C<4;C++)
        {
            const FVector2D L=Sides[(C+((Wheel||Tower)?2:0))%4];
            if(L.X<82||L.Y<82||L.X+A>W-4||L.Y+Height>H-14)continue;
            if(!Reserve(L.X,L.Y,A,Height))continue;
            D.Print(Label,L.X+.5*A,L.Y+11.5,Force?17.7:15.5,Tone,1,true,true,A-3);
            if(!Sub.IsEmpty())D.Print(Sub,L.X+.5*A,L.Y+29,12.8f,Tone,1,false,true,A-4);
            D.Hit(Pin+ID,L.X,L.Y,A,Height);break;
        }
    };
    if(V.Selected>=0)Place(V.Selected,true);
    for(int ID:V.Search)if(ID!=V.Selected&&ID>=0&&ID<Total)Place(ID,false);
    // When filtering, retain a few neighbouring premises to help the player orient.
    if(V.Selected>=0&&V.Zoom>=4.1&&(!V.Query.IsEmpty()||V.Category!=0))
    {
        for(int ID=0;ID<Total;++ID)
        {
            if(!OnPage(ID)||ID==V.Selected||V.Search.Contains(ID))continue;
            const auto At=V.Point(Project(P.Where(ID)));
            if(At.X<100||At.X>W-20||At.Y<94||At.Y>H-36)continue;
            if(!Reserve(At.X-9,At.Y-9,18,18))continue;
            const int Type=P.KindOfPlace(ID);
            D.Dot(At.X,At.Y,8.3,White);D.Dot(At.X,At.Y,6.97,Marker[Type],.84f);
            D.Icon(Type,At.X,At.Y,5.15,White);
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
    if(!West&&V.Zoom>=1.17&&V.Category==0&&V.Query.IsEmpty())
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
    if(D.Canvas.Canvas&&V.Zoom>=1.8)
    {
        struct FUsedRoad {const TCHAR* Word;FVector2D At;};
        TArray<FUsedRoad,TInlineAllocator<48>> UsedRoads;
        const int32 RoadCount=West?P.Kensington->Streets.Num():UE_ARRAY_COUNT(ThamesStreets::Labels);
        for(int32 I=0;I<RoadCount;++I)
        {
            ThamesStreets::FLabel Street;
            if(West)
            {
                const auto& S=P.Kensington->Streets[I];
                Street={*S.Name,S.X,S.Y,S.Bearing,S.Kind,S.At};
            }
            else Street=ThamesStreets::Labels[I];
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
    if(!West)for(auto& Name:Names)
    {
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
    if(Here.X>74&&Here.X<W&&Here.Y>5&&Here.Y<H)Dot(D,Here,P.Look.Yaw,9.1f);

    // Left rail, search box and category chips on top of an uninterrupted street map.
    D.Box(0,0,80,H,0xF4FAFC);D.Box(79,0,1,H,0xD5E0E5);
    auto Rail=[&](int A,int Symbol,float Y0,const TCHAR* Title,bool On)
    {
        if(D.Hot(A)||On)D.Round(13,Y0-19,54,36,18,On?0xC3EBEF:0xDDEBED);
        D.Icon(Symbol,39,Y0,13,On?Teal:Gray);
        if(Title)D.Print(Title,39,Y0+30,13.25,On?Teal:Gray,1);
        D.Hit(A,3,Y0-25,74,Title?69:52);
    };
    Rail(Expand,15,40,nullptr,!V.bCollapsed);
    Rail(Saved,5,119,TEXT("已保存"),V.Category==5);
    Rail(Recent,6,205,TEXT("最近"),V.Category==6);
    Rail(All,14,291,TEXT("全景"),false);
    Rail(MapExit,12,H-75,TEXT("返回"),false);
    D.Paper(98,16,437,54,27);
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
        D.Paper(Chip,23,Size,39,19.5,On?0xCBF0F4:D.Hot(Code)?Mist:White);
        D.Icon(G==0?14:G,Chip+22,42.5,10.6,On?Teal:Ink);
        D.Print(Captions[G],Chip+40,42.5f,15.7f,On?Teal:Ink);
        D.Hit(Code,Chip,23,Size,39);
        Chip+=Size+11;
    }
    if(P.Kensington)
    {
        D.Paper(W-354,18,196,47,23,D.Hot(WestPage)?0x125A66:Teal);
        D.Print(West?TEXT("河岸地图"):TEXT("肯辛顿地图"),W-256,41.5,16,White,1,true);
        D.Hit(WestPage,W-354,18,196,47);
    }
    D.Round(W-138,17,113,49,25,D.Hot(MapExit)?0x0B438E:Blue);
    D.Print(V.bFromSetup?TEXT("返回设置"):V.bTitle?TEXT("返回首页"):TEXT("返回漫游"),W-81.5,41.5,16,White,1,true);
    D.Hit(MapExit,W-138,17,113,49);
    if(!V.bCollapsed)
    {
        const double Left=98,Width=437;
        if(Card)
        {
            int ID=V.Selected,Type=P.KindOfPlace(ID),J=ID-Starts;
            const bool IsShop=P.Life.Shops.IsValidIndex(J);
            const auto* Extra=P.GuideEntry(ID);
            const bool HasPage=Extra?*Extra->Site!=0:IsShop&&!P.Life.Shops[J].Website.IsEmpty();
            const FString Name=P.PlaceTitle(ID);
            FString CategoryName=Extra?FString(Extra->English):IsShop?P.Life.Shops[J].Category:FString(ThamesPlan::Stops[ID].English);
            FString Address=Extra?FString(Extra->Address):IsShop?P.Life.Shops[J].Address:TEXT("Westminster   /   South Bank, London");
            FString Summary=Extra?FString(Extra->Note):IsShop?P.Life.Shops[J].Description:FString(Notes[ID]);
            FString Area=Extra?FString(Extra->Category):IsShop?P.Life.Shops[J].Area:TEXT("伦敦 · 景点与公共空间");
            D.Paper(Left,84,Width,562,18);
            auto SmallButton=[&](int Code,int Icon,double X,double Y)
            {
                D.Dot(X,Y,17.5,D.Hot(Code)?Mist:White);
                D.Icon(Icon,X,Y,11.9,Gray);D.Hit(Code,X-20,Y-20,40,40);
            };
            if(!West&&P.GuidePictures&&ID<(P.GuidePictures->GetSizeY()/288)*4)
                DrawTexture(P.GuidePictures,Left*D.S,96*D.S,Width*D.S,188*D.S,(ID%4)*.25,((ID/4)*288.+15.)/P.GuidePictures->GetSizeY(),.25,221.18/P.GuidePictures->GetSizeY(),FLinearColor::White,BLEND_Opaque);
            else
            {
                D.Round(Left,84,Width,200,14,0xE9F3F6);
                Chart({Left,94},{Width,190},Project(P.Where(ID))-FVector2D(Width,190)/6.,FVector2D(Width,190)/3.);
                D.Dot(Left+218.5,187,27,Marker[Type]);D.Icon(Type,Left+218.5,187,17,White);
            }
            SmallButton(ThamesUI::Return,12,Left+28,116);
            SmallButton(Collapse,8,Left+405,116);
            D.Print(Name,Left+23,322,26,Ink,0,true,false,391);
            D.Print(CategoryName,Left+24,360,16,Letter[Type],0,false,false,270);
            D.Print(Metres(P.Feet,P.Where(ID)),Left+410,360,15.5,Gray,2);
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
                const auto* More=P.GuideEntry(ID);
                const FString Desc=More?FString(More->English)+TEXT("   ·   ")+More->Category:ID<Starts?FString(ThamesPlan::Stops[ID].English):P.Life.Shops[ID-Starts].Category+TEXT("   ·   ")+P.Life.Shops[ID-Starts].Area;
                if(D.Hot(List+ID))D.Round(Left+7,Y0,Width-14,76,9,0xF1F7FA);
                else D.Line(Left+18,Y0,Left+412,Y0,Faint);
                D.Dot(Left+34,Y0+37,15.5,Marker[G]);D.Icon(G,Left+34,Y0+37,11.57,White);
                D.Print(P.PlaceTitle(ID),Left+65,Y0+25,18.3f,Ink,0,true,false,253.f);
                D.Print(Metres(P.Feet,P.Where(ID)),Left+408,Y0+26,14.7f,Gray,2);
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
    D.Paper(W-65,H-216,43,43,21);
    D.Icon(7,W-43.5,H-194.5,13,D.Hot(Locate)?Blue:Gray);D.Hit(Locate,W-65,H-216,43,43);
    D.Paper(W-65,H-159,43,91,17);
    D.Icon(9,W-43.5,H-137,12,D.Hot(ZoomIn)?Blue:Ink);
    D.Icon(10,W-43.5,H-91,12,D.Hot(ZoomOut)?Blue:Ink);
    D.Line(W-55,H-114,W-31,H-114,Faint,1);
    D.Hit(ZoomIn,W-65,H-159,43,45);
    D.Hit(ZoomOut,W-65,H-114,43,45);
    D.Paper(105,H-117,92,87,13,V.bNight?Mist:White);
    D.Icon(22,151,H-85,16,V.bNight?Blue:Gray);
    D.Print(V.bNight?TEXT("隐藏路线"):TEXT("导览路线"),151,H-54,14,Gray,1);
    D.Hit(BaseMap,105,H-117,92,87);
    D.Print(TEXT("雾岸伦敦    /    LONDON IN THE MIST"),W*.5+25,H-34,15,Ink,1,true,true);
    D.Box(W-559,H-23,560,24,White,.84f);
    D.Print(TEXT("© OpenStreetMap contributors   ·   Environment Agency"),W-543,H-12,11.5,Gray);
    const double Base=V.Zoom*V.Scale*(West?ThamesPlan::WestScale:.75);
    const int ScaleM=Base<1.7?100:Base<3.4?50:Base<7.8?20:10;
    const double Length=Base*ScaleM;
    D.Print(FString::Printf(TEXT("%d 米"),ScaleM),W-37-Length,H-12,11.8f,Gray,2);
    D.Line(W-23-Length,H-10,W-23,H-10,Gray,1.2f);
    D.Line(W-23-Length,H-14,W-23-Length,H-8,Gray,1.2f);
    D.Line(W-23,H-14,W-23,H-8,Gray,1.2f);
}
