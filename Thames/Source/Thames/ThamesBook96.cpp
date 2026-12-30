#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesMetro.h"
#include "ThamesPress100.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Async/Async.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace ThamesBook96
{
    struct FPhotoSite
    {
        const TCHAR *Name,*En,*Story;
        FVector At;
        double Yaw,Radius;
        uint32 Hue;
    };
    // Ground locations, not automatically captured lenses. Looking in the right
    // direction from anywhere inside the region is enough, regardless of weather.
    const FPhotoSite Folio[]={
        {TEXT("回家的路"),TEXT("MILES STREET"),TEXT("站在街对面，拍下 iQ Vega 的门廊和金色窗屏。"),{-234514.,-17004.,429.},.35,1630.,0xD9A752},
        {TEXT("地铁入口"),TEXT("VAUXHALL STATION"),TEXT("从广场回望，把站名和通往地下的入口放进镜头。"),{-200305.7,-12500.8,502.},-67.,1280.,0xCD645B},
        {TEXT("末班之前"),TEXT("BUS STATION"),TEXT("沿站台向南拍下雨棚。想拍红巴士，可以等车靠站。"),{-203174.,-15217.3,499.},-178.,1200.,0xC06952},
        {TEXT("庭院来信"),TEXT("BRUNSWICK HOUSE"),TEXT("从街角向北拍下老宅的红砖、铁门和庭院灯。"),{-215218.8,-30486.5,502.},-5.8,1920.,0x9FA981},
        {TEXT("河岸花园"),TEXT("ST GEORGE WHARF"),TEXT("沿着码头走，把花池和层叠的阳台放进同一幅画。"),{-194621.7,-28592.5,508.},133.69,2220.,0x659E91},
        {TEXT("桥南的波光"),TEXT("WESTMINSTER BRIDGE"),TEXT("走到西敏桥南侧的栏杆旁，朝西南拍下议会大厦和倒影。"),{-35121.,4487.,993.},-151.,1450.,0x79A9C0},
        {TEXT("对岸的钟声"),TEXT("THE SOUTH BANK"),TEXT("从南岸望向西边，给西敏寺区留下一张横幅。"),{-24225.,9895.,515.},-94.,1800.,0x818DAC},
        {TEXT("云端的一扇窗"),TEXT("VEGA    /    26"),TEXT("坐电梯回到房间，朝窗外拍下伦敦的天际线。"),ThamesStay96::Window.P,22.,168.,0xB58078}
    };
    constexpr int32 Count=UE_ARRAY_COUNT(Folio);
    static const TCHAR* const Section=TEXT("Thames.FieldBook96");
    static FString Key(int32 Index){return FString::Printf(TEXT("Plate%02d"),Index+1);}
    static bool ValidName(const FString& Name)
    {return Name.Len()<128&&Name.StartsWith(TEXT("Thames_"))&&Name.EndsWith(TEXT(".png"))&&FPaths::GetCleanFilename(Name)==Name&&!Name.Contains(TEXT(".."))&&!Name.Contains(TEXT(":"));}
    static void Read(TArray<FString>& Album,const FString& Directory,bool bTest)
    {
        if(Album.Num()==Count)return;
        Album.SetNum(Count);
        if(!bTest)for(int32 i=0;i<Count;++i)
        {
            FString File;
            if(GConfig->GetString(Section,*Key(i),File,GGameUserSettingsIni)&&ValidName(File)&&IFileManager::Get().FileSize(*(Directory/File))>0)
                Album[i]=File;
        }
    }
    static bool InFrame(const FPhotoSite& Frame,const FVector& Eye,const FRotator& View,const FVector& Feet)
    {
        if(FMath::Abs(Eye.Z-Frame.At.Z-161.)>590.||FVector::DistSquared2D(Frame.At,Eye)>Frame.Radius*Frame.Radius||
           FMath::Abs(FRotator::NormalizeAxis(Frame.Yaw-View.Yaw))>57.)return false;
        if(&Frame==&Folio[5])
        {
            // The two bridge footways face different riverscapes. A view across
            // the carriageway from the north cannot count as the south parapet.
            return Feet.X< -34928.&&Feet.X> -35390.&&FMath::Abs(Feet.Z-Frame.At.Z)<95.&&
                FMath::Abs(FRotator::NormalizeAxis(Frame.Yaw-View.Yaw))<38.&&
                View.Pitch> -35.&&View.Pitch<21.;
        }
        if(&Frame!=&Folio[Count-1])return true;
        // The skyline belongs to the window, not the tea seat or the arrival mat.
        // Intersect the centre ray with the glazed opening between the two reveals.
        using namespace ThamesStay96;
        if(!Upstairs(Feet)||!Upstairs(Eye-FVector(0,0,161.))||
           FVector::DistSquared2D(Feet,Window.P)>FMath::Square(174.))return false;
        const FVector Plane=Room(1.191,.408,0.),Normal=Forward(Studio),Dir=View.Vector();
        const double Toward=Dir|Normal;
        if(Toward<.33)return false;
        const double Reach=((Plane-Eye)|Normal)/Toward;
        if(Reach<0.||Reach>286.)return false;
        const FVector Offset=Eye+Dir*Reach-Plane;
        return FMath::Abs(Offset|Right(Studio))<79.&&Offset.Z>66.&&Offset.Z<220.;
    }
    static const TCHAR* Bearing(double Yaw)
    {
        const int i=FMath::RoundToInt(FRotator::ClampAxis(Yaw)/45.)%8;
        static const TCHAR* const Marks[]={TEXT("北"),TEXT("东北"),TEXT("东"),TEXT("东南"),TEXT("南"),TEXT("西南"),TEXT("西"),TEXT("西北")};
        return Marks[i];
    }
    static void BearingDial96(FThamesInk& D,double X,double Y,double Radius,double Yaw,uint32 Colour)
    {
        const double R=FMath::DegreesToRadians(Yaw),S=FMath::Sin(R),C=FMath::Cos(R);
        D.Dot(X,Y,Radius,0x10262D,.94f);
        for(int i=0;i<12;++i)
        {
            const double T=UE_DOUBLE_PI*i/6.;
            D.Dot(X+Radius*.85*FMath::Cos(T),Y+Radius*.85*FMath::Sin(T),i%3?.85:1.75,0xF8F0D7,.49f);
        }
        D.Line(X-S*Radius*.47,Y+C*Radius*.47,X+S*Radius*.56,Y-C*Radius*.56,Colour,2.8f);
        for(int Sign:{-1,1})
            D.Line(X+Sign*C*Radius*.29+S*Radius*.16,Y+Sign*S*Radius*.29-C*Radius*.16,X+S*Radius*.56,Y-C*Radius*.56,Colour,2.8f);
    }
    struct FPreview
    {
        int32 W=0,H=0;
        TArray64<uint8> Pixels;
    };
    // Decode only the selected page off the game thread. Never synchronously
    // import a camera roll or retain all originals in graphics memory.
    static FPreview Decode(const FString& File)
    {
        FPreview Out;
        const auto Size=IFileManager::Get().FileSize(*File);
        if(Size<32||Size>64LL*1024*1024)return Out;
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<32)return Out;
        static const uint8 Png[]={137,80,78,71,13,10,26,10};
        if(FMemory::Memcmp(Bytes.GetData(),Png,8))return Out;
        auto Big=[&Bytes](int i)->uint32{return (uint32(Bytes[i])<<24)|(uint32(Bytes[i+1])<<16)|(uint32(Bytes[i+2])<<8)|Bytes[i+3];};
        const uint32 Width=Big(16),Height=Big(20);
        if(Width<8||Height<8||Width>8192||Height>8192||uint64(Width)*Height>36'000'000)return Out;
        FImage Raw;
        if(!FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Raw)||Raw.NumSlices!=1||Raw.SizeX!=int32(Width)||Raw.SizeY!=int32(Height))return Out;
        const float Scale=FMath::Min(1.f,FMath::Min(1440.f/Width,960.f/Height));
        Out.W=FMath::Max(1,FMath::RoundToInt(Width*Scale));
        Out.H=FMath::Max(1,FMath::RoundToInt(Height*Scale));
        FImage Thumb;
        Raw.ResizeTo(Thumb,Out.W,Out.H,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        Out.Pixels=MoveTemp(Thumb.RawData);
        for(int64 i=3;i<Out.Pixels.Num();i+=4)Out.Pixels[i]=255;
        return Out;
    }
}
FString AThamesWalker::AlbumFolder96()const
{
    return ((bPanelTest||bRehearsal)&&!Options.bTestProfile?RecordPath:FPaths::ProjectSavedDir())/TEXT("Photographs");
}
void AThamesWalker::BookShot96()
{
    using namespace ThamesBook96;
    Exposure96=INDEX_NONE;
    if(Stay96.Mirror()||Stay96.Panel==ThamesStay96::EPanel::Clock||UI.bTitle||bAtlas||RidingMetro())return;
    if(Watching96>=0&&Watching96<Count&&InFrame(Folio[Watching96],CameraPosition,Look,Feet))
        Exposure96=Watching96;
    else for(int32 i=0;i<Count;++i)if(InFrame(Folio[i],CameraPosition,Look,Feet)){Exposure96=i;break;}
}
void AThamesWalker::BookSaved96(bool bSaved)
{
    using namespace ThamesBook96;
    if(!bSaved||Exposure96<0||Exposure96>=Count){Exposure96=INDEX_NONE;return;}
    const int32 Page=Exposure96;Exposure96=INDEX_NONE;
    const FString File=FPaths::GetCleanFilename(LastPhoto);
    if(!ValidName(File))return;
    Read(Album96,AlbumFolder96(),Ephemeral96());
    const bool bFirstPhoto=Album96[Page].IsEmpty();
    Album96[Page]=File;
    if(!Ephemeral96())
    {
        GConfig->SetString(Section,*Key(Page),*File,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    if(Watching96==Page)Watching96=INDEX_NONE;
    int32 Have=0;for(const auto& Card:Album96)Have+=!Card.IsEmpty();
    Desk96=Page;
    if(Stay96.Panel==ThamesStay96::EPanel::Book&&Stay96.Choice==Page)BookPreview96();
    Notify(FString::Printf(TEXT("%s    /    %s   %d  /  %d     P  查看"),bFirstPhoto?TEXT("收录"):TEXT("更新"),Folio[Page].Name,Have,Count),3.4f);
    THAMES_EVENT96(Display,TEXT("THAMES_BOOK96 collected=%d have=%d"),Page+1,Have);
}
void AThamesWalker::OpenBook96()
{
    using namespace ThamesBook96;
    Read(Album96,AlbumFolder96(),Ephemeral96());
    if(Options.bTestProfile)
    {
        int Loaded=0;
        for(const FString& Path:Album96)if(!Path.IsEmpty())++Loaded;
        THAMES_EVENT96(Display,TEXT("THAMES_PROFILE96 album=%d coat=%d"),Loaded,Options.Coat96);
    }
    BeginStay96(ThamesStay96::EPanel::Book);
    Stay96.Choice=Watching96>=0?Watching96:FMath::Clamp(Desk96,0,Count-1);
    bEnlarged96=false;BookPreview96();
}
void AThamesWalker::BookPreview96()
{
    using namespace ThamesBook96;
    const int32 Index=Stay96.Choice;
    const int32 Sequence=++PageSequence96;
    if(PagePhoto96&&Album96.IsValidIndex(Index)&&SelectedPrint96==Album96[Index])return;
    PagePhoto96=nullptr;bDecoding96=false;SelectedPrint96.Reset();
    if(!Album96.IsValidIndex(Index)||Album96[Index].IsEmpty())return;
    const FString File=AlbumFolder96()/Album96[Index];
    SelectedPrint96=Album96[Index];bDecoding96=true;
    // Coalesce rapid page changes. Keep at most one full-size decode in flight
    // even when the player scrolls through the book with a fast wheel.
    if(bReading96)return;
    bReading96=true;
    FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("ImageWrapper"));
    TWeakObjectPtr<AThamesWalker> OwnerWalker(this);
    Async(EAsyncExecution::ThreadPool,[OwnerWalker,Sequence,File]()
    {
        FPreview Result=Decode(File);
        AsyncTask(ENamedThreads::GameThread,[OwnerWalker,Sequence,Result=MoveTemp(Result)]()
        {
            auto* Walker=OwnerWalker.Get();
            if(!Walker||!Walker->bReading96)return;
            Walker->bReading96=false;
            if(Walker->PageSequence96!=Sequence)
            {
                if(Walker->bDecoding96&&Walker->Stay96.Panel==ThamesStay96::EPanel::Book)Walker->BookPreview96();
                else Walker->bDecoding96=false;
                return;
            }
            Walker->bDecoding96=false;
            if(Result.Pixels.Num()!=int64(Result.W)*Result.H*4||Result.Pixels.IsEmpty())return;
            UTexture2D* Texture=UTexture2D::CreateTransient(Result.W,Result.H,PF_B8G8R8A8,NAME_None,Result.Pixels);
            if(!Texture)return;
            Texture->SRGB=true;Texture->NeverStream=true;Texture->UpdateResource();
            Walker->PagePhoto96=Texture;
            THAMES_EVENT96(Display,TEXT("THAMES_BOOK96 preview=%dx%d index=%d"),Result.W,Result.H,Walker->Stay96.Choice+1);
        });
    });
}
void AThamesWalker::BookCommit96()
{
    using namespace ThamesBook96;
    const int32 Ch=Stay96.Choice;
    const bool Off=Watching96==Ch;
    Watching96=Off?INDEX_NONE:Ch;
    EndStay96(true);
    bLegends=true;
    Notify(Off?TEXT("已收起取景指引"):FString::Printf(TEXT("%s    /    %s"),Folio[Ch].Name,Folio[Ch].Story),3.3f);
}
void AThamesWalker::BookKeys96(APlayerController* PC,FKey Intent)
{
    using namespace ThamesBook96;
    auto Key=[PC,Intent](FKey K){return K==Intent||PC->WasInputKeyJustPressed(K);};
    if(Key(EKeys::P)){EndStay96(false);return;}
    if(Key(EKeys::R)&&PagePhoto96){bEnlarged96=!bEnlarged96;return;}
    if(Key(EKeys::E)||Key(EKeys::Enter)||Key(EKeys::SpaceBar))
    {
        if(bEnlarged96){bEnlarged96=false;return;}
        BookCommit96();return;
    }
    if(Key(EKeys::G))
    {
        const int32 Page=Stay96.Choice;
        const bool Door=Page==Count-1;
        const auto F=Folio[Page];
        EndStay96(true);bLegends=true;Watching96=Page;
        if(Door)HomeTransfer96(ThamesStay96::Street,TEXT("按 E 进入公寓，乘电梯到 26 层"));
        else
        {
            static constexpr double Pitch[]={8.,-2.,-2.,8.,7.,-6.,0.,-4.};
            static_assert(UE_ARRAY_COUNT(Pitch)==Count);
            HomeTransfer96({F.At,F.Yaw},F.Name,Pitch[Page]);
        }
        return;
    }
    int Step=int(Key(EKeys::D)||Key(EKeys::Down)||Key(EKeys::Right)||Key(EKeys::MouseScrollDown))-
             int(Key(EKeys::A)||Key(EKeys::Up)||Key(EKeys::Left)||Key(EKeys::MouseScrollUp));
    if(Step)
    {
        Stay96.Choice=(Stay96.Choice+Step+Count)%Count;
        if(Album96[Stay96.Choice].IsEmpty())bEnlarged96=false;
        BookPreview96();
    }
}
bool AThamesWalker::BookPin96(FVector& P) const
{
    using namespace ThamesBook96;
    if(Pocket100.RailGoal>=0&&Pocket100.RailGoal<2&&Metro){P=Metro->Hubs[Pocket100.RailGoal].Gate.Place(0.,-2.15,0.);return true;}
    if(Watching96<0||Watching96>=Count)return false;
    P=Folio[Watching96].At;
    if(Watching96==Count-1&&!InRoom96())
        P=ThamesStay96::Lobby(Feet)?ThamesStay96::Lift.P:ThamesStay96::Street.P;
    return true;
}
void AThamesWalker::DrawCompass96(FThamesInk& D)const
{
    using namespace ThamesBook96;
    FVector Target;
    if(!BookPin96(Target)||RidingMetro()||Riding()||bWaiting||bAtlas||bHelp||Stay96.Open())return;
    if(Pocket100.RailGoal>=0&&Pocket100.RailGoal<2&&Metro)
    {
        const auto& Gate=Metro->Hubs[Pocket100.RailGoal].Gate;
        const double Range=FVector::Dist2D(Feet,Target);
        const double Aim=Range<154.?Gate.A:(Target-Feet).Rotation().Yaw;
        const double Mid=D.X*.5;
        const FVector Rel=Gate.Project(Feet);
        const bool Ready=Metro->Ready&&FMath::Abs(Rel.Z)<.30&&FMath::Abs(Rel.X)<2.61&&Rel.Y<-.15&&Rel.Y>-3.36&&
            FMath::Abs(FRotator::NormalizeAxis(Look.Yaw-Gate.A))<104.;
        D.Round(Mid-205,35,410,61,28,0x10242B,.94f);
        BearingDial96(D,Mid-170,65,24,Aim-Look.Yaw,0x91CCD8);
        D.Print(ThamesPocket::StopName(4*Pocket100.RailGoal),Mid-132,65,19,0xF5F1E5,0,true,false,156.);
        const FString Note=Ready?TEXT("E   进站"):Range<850.&&FMath::Abs(Rel.Z)>37.?TEXT("寻找入口楼梯"):
            Range<154.?TEXT("朝向闸机"):FString::Printf(TEXT("闸机   %.0f m"),.01*Range);
        D.Print(Note,Mid+176,65,18,0xFFCC58,2,true,false,152.);
        return;
    }
    const FPhotoSite& F=Folio[Watching96];
    const bool bGate=Watching96==Count-1&&!InRoom96();
    const double Distance=FVector::Dist2D(Feet,Target);
    const bool bClose=!bGate&&Distance<=F.Radius;
    const bool Good=InFrame(F,CameraPosition,Look,Feet);
    const double Heading=bClose?F.Yaw:(Target-Feet).Rotation().Yaw;
    const FString Advice=Good?TEXT("F7   拍照"):bGate&&Distance<241.?(ThamesStay96::Lobby(Feet)?TEXT("E   乘电梯"):TEXT("E   进大堂")):
        bClose&&Watching96==Count-1&&FindPlace96()==ThamesStay96::EPlace::Lookout?TEXT("E   窗边看景"):
        bClose?FString::Printf(TEXT("朝%s取景"),Bearing(F.Yaw)):FString::Printf(TEXT("%.0f m"),Distance*.01);
    const double X=D.X*.5;
    D.Round(X-193,35,386,61,28,0x10242B,.89f);
    BearingDial96(D,X-157,65,24,Heading-Look.Yaw,Good?0x7DD6BC:0xEDBF79);
    D.Print(F.Name,X-118,65,19,0xF5F1E5,0,true,false,166.f);
    D.Print(Advice,X+160,65,19,Good?0x8BEAC6:0xEDBF79,2,true,false,128.f);
}
void AThamesWalker::DrawBook96(FThamesInk& D)
{
    using namespace ThamesBook96;
    const int32 I=Stay96.Choice;
    const auto& Frame=Folio[I];
    constexpr uint32 Paper=0xFCF6E7,Ink=0x0E2230,Dark=0x091A27,Muted=0x526162,Brass=0xFFCC58,Sea=0x116D6D;
    namespace Page=ThamesUI;
    const double X=D.X*.5,Y=D.Y*.5;
    auto Photo=[&](double L,double T,double W,double H)
    {
        auto* Texture=PagePhoto96.Get();
        if(!Texture)return;
        double A=double(Texture->GetSizeX())/FMath::Max(1,Texture->GetSizeY());
        const double w=FMath::Min(H*A,W),h=w/A;
        D.Sheet.DrawTexture(Texture,(L+.5*(W-w))*D.S,(T+.5*(H-h))*D.S,w*D.S,h*D.S,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    };
    if(bEnlarged96&&PagePhoto96)
    {
        D.Box(0,0,D.X,D.Y,Dark,.98f);
        Photo(44.,28.,D.X-88.,D.Y-113.);
        D.Print(Frame.Name,56,D.Y-43.,24,Paper,0,true);
        D.Print(TEXT("A  D   翻页          R   收起          P   合上手记"),D.X-56,D.Y-43.,18,Brass,2);
        D.Hit(Page::EnlargePage,0,0,D.X,D.Y);
        D.Hit(Page::PageLast,0,0,D.X*.16,D.Y-85);
        D.Hit(Page::PageNext,D.X*.84,0,D.X*.16,D.Y-85);
        D.Hit(Page::ClosePage,D.X-192,D.Y-83,179,79);
        for(int K:{-1,1}){
            const double A=K<0?66:D.X-66;
            D.Dot(A,Y,22,Dark,.85);
            for(int J:{-1,1})D.Line(A-K*4,Y+J*9,A+K*4,Y,Paper,2.);
        }
        return;
    }
    D.Box(0,0,D.X,D.Y,Dark,.67f);
    const double L=X-603,T=Y-351;
    // Half-bound notebook with stitched gutter, completed plates and a folded corner.
    D.Box(L+406,T+9,808,702,0x030D14,.45f);
    D.Box(L,T,1206,702,Paper);
    D.Box(L,T,416,702,Ink);
    D.Box(L+416,T,7,702,0xECE4D3);
    for(int J=0;J<16;J++)D.Box(L+411,T+23+J*43,2,19,0x71938E,.47);
    D.Box(L+43,T+50,32,2,Brass);
    D.Print(TEXT("伦敦漫游    /    沿河取景"),L+89,T+51,15.5,0x96B9B5,0,true);
    D.Print(TEXT("摄影手记"),L+42,T+103,35,Paper,0,true);
    int32 Saved=0;for(const FString& Path:Album96)Saved+=!Path.IsEmpty();
    D.Print(FString::Printf(TEXT("%02d    /    %02d"),Saved,Count),L+368,T+103,20,Brass,2,true);
    for(int32 k=0;k<Count;++k)
    {
        double Row=T+177+k*55;
        const bool Sel=k==I;
        D.Hit(Page::SheetAt+k,L+26,Row-27,362,54);
        if(Sel||D.Hot(Page::SheetAt+k))D.Box(L+26,Row-24,362,48,Sel?Paper:0x193B49);
        if(Sel)D.Box(L+26,Row-24,4,48,Brass);
        D.Print(FString::Printf(TEXT("%02d"),k+1),L+44,Row,16,Sel?Sea:Brass,0,true);
        D.Print(Folio[k].Name,L+96,Row,20,Sel?Ink:0xD9E3DE,0,Sel);
        if(!Album96[k].IsEmpty())
        {
            D.Dot(L+360,Row,10,Sel?Sea:0x6CB99E);
            D.Line(L+355,Row,L+359,Row+4,Paper,2);
            D.Line(L+359,Row+4,L+366,Row-4,Paper,2);
        }
        else if(k==Watching96)D.Dot(L+360,Row,6,Sel?Sea:Brass);
    }
    D.Line(L+46,T+611,L+366,T+611,0x6C827E,1,.51f);
    D.Print(TEXT("A  D   翻页"),L+45,T+655,17,0xD9E3DE);
    D.Print(TEXT("P   合上手记"),L+366,T+655,17,D.Hot(Page::ClosePage)?Brass:0xD9E3DE,2);
    D.Hit(Page::PageLast,L+38,T+624,35,55);D.Hit(Page::PageNext,L+73,T+624,87,55);
    D.Hit(Page::ClosePage,L+207,T+624,181,55);
    const double Q=L+468;
    D.Print(Frame.En,Q,T+57,18,Sea,0,true);
    D.Print(FString::Printf(TEXT("第  %02d  页"),I+1),L+1154,T+57,16,Muted,2,true);
    D.Box(Q,T+97,686,387,0xDCD9C9);
    if(PagePhoto96)
    {
        D.Box(Q,T+97,686,387,Dark);
        Photo(Q,T+97,686,387);D.Hit(Page::EnlargePage,Q,T+97,686,387);
    }
    else
    {
        // Unexposed frame with a north-up viewfinder and bearing.
        D.Box(Q,T+97,686,387,0xE8E4D8);
        auto Location96=ThamesPress100::Nearby(Frame.At);
        ThamesPress100::Thames(D,Q+42,T+142,602,&Location96,.35f,true);
        D.Box(Q+154,T+330,378,97,0xE8E4D8);
        D.Print(TEXT("N"),Q+40,T+135,16,Muted,1,true);
        D.Line(Q+40,T+153,Q+40,T+181,Muted,2);
        for(int Sign:{-1,1})D.Line(Q+40,T+153,Q+40+7*Sign,T+164,Muted,1.5f);
        BearingDial96(D,Q+343,T+234,68.,Frame.Yaw,Frame.Hue);
        D.Print(bDecoding96?TEXT("正在冲印"):(!SelectedPrint96.IsEmpty()?TEXT("未找到原图"):FString::Printf(TEXT("朝%s取景"),Bearing(Frame.Yaw))),Q+343,T+351,25,Ink,1,true);
        D.Print(FString::Printf(TEXT("F7   记录这一刻        /        取景半径 %.0f 米"),Frame.Radius*.01),Q+343,T+399,18,Muted,1);
        for(int x:{0,1})for(int y:{0,1})
        {
            const double A=Q+26+x*634,B=T+119+y*343;
            D.Line(A,B,A+(x?-24:24),B,Sea,2);
            D.Line(A,B,A,B+(y?-24:24),Sea,2);
        }
    }
    D.Print(Frame.Name,Q,T+531,30,Ink,0,true);
    D.Print(Frame.Story,Q,T+581,19,Muted,0,false,false,686);
    D.Line(Q,T+612,L+1154,T+612,Muted,1,.37f);
    D.Print(Watching96==I?TEXT("E   取消指引"):TEXT("E   步行指引"),Q,T+655,18,Sea,0,true);
    D.Print(I==Count-1?TEXT("G   到公寓楼下"):TEXT("G   前往机位"),Q+181,T+655,18,Ink);
    if(PagePhoto96)D.Print(TEXT("R   查看大图"),Q+375,T+655,18,Ink);
    D.Print(TEXT("Esc   返回"),L+1154,T+655,18,Muted,2);
    auto Underline=[&](int Op,double Start,double Span){
        D.Hit(Op,Q+Start,T+627,Span,54);
        if(D.Hot(Op))D.Box(Q+Start,T+674,Span,2,Sea);
    };
    Underline(Page::GuidePage,0,149);Underline(Page::GoPage,181,163);
    if(PagePhoto96)Underline(Page::EnlargePage,375,129);Underline(Page::ClosePage,584,101);
}

#include "ThamesPocketRoll100.inl"
