#include "ThamesStreetGlass104.h"
#include "ThamesWalker.h"
#include "ThamesEvents96.h"
#include "ThamesMetro.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Async/Async.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

namespace ThamesPocket
{
    struct FPressPixels104
    {
        int X=0,Y=0;
        TArray64<uint8> Pixels;
    };
    static FPressPixels104 ReadPress104(const FString& Path,int Id)
    {
        const FReal104* Entry=Scene104(Id);
        if(Id>=0&&!Entry)return {};
        const int64 Offset=Entry?Entry->Offset:0,Bytes=Entry?Entry->Bytes:ArtBytes104;
        TUniquePtr<IFileHandle> Stream(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*Path));
        if(!Stream||Bytes<1024||Bytes>5200000||Offset<0||Stream->Size()<Offset+Bytes||!Stream->Seek(Offset))return {};
        TArray64<uint8> Buffer;Buffer.SetNumUninitialized(Bytes);
        if(!Stream->Read(Buffer.GetData(),Bytes))return {};
        Stream.Reset();
        FImage Raw;
        if(!FImageUtils::DecompressImage(Buffer.GetData(),Bytes,Raw)||Raw.NumSlices!=1||
           Raw.SizeX<64||Raw.SizeY<64||Raw.SizeX>2048||Raw.SizeY>2048||(!Entry&&(Raw.SizeX!=1600||Raw.SizeY!=1600)))return {};
        FPressPixels104 Out;
        Out.X=Raw.SizeX;Out.Y=Raw.SizeY;
        if(Raw.Format==ERawImageFormat::BGRA8&&Raw.GammaSpace==EGammaSpace::sRGB)Out.Pixels=MoveTemp(Raw.RawData);
        else {FImage BGRA;Raw.CopyTo(BGRA,ERawImageFormat::BGRA8,EGammaSpace::sRGB);Out.Pixels=MoveTemp(BGRA.RawData);}
        if(Out.Pixels.Num()!=int64(Out.X)*Out.Y*4)return {};
        return Out;
    }
}

void AThamesWalker::PocketLog104(const TCHAR* Event)const
{
    if(!ThamesEvents96::Active())return;
    const auto& H=Pocket100;
    const auto& P=H.Local;
    THAMES_EVENT96(Display,TEXT("POCKET104 %s time=%.3f app=%d seen=%d focus=%d chosen=%d art=%d image=%d loaded=%d fav=%d capture=%d lines=%d delay=%d fov=%.2f pair=%d turns=%d score=%d record=%d undo=%d paused=%d"),
        Event,TestAge,int(H.App),P.Seen.Num(),P.Aim.Guide,P.Selected,PocketArt104?1:0,PocketStreetPhoto104?1:0,P.Loaded,UI.Stars.Num(),P.SavedScene,int(P.Lines),P.Delay,double(GoalFov),P.Pairs.Done,P.Pairs.Turns,P.Tiles.Score,
        P.Tiles.Record,int(P.Tiles.Undo),int(H.Suspend));
}

void AThamesWalker::PocketRelease104()
{
    auto& P=Pocket100.Local;
    ++P.Serial;P.Loaded=-1;P.Failed=false;PocketStreetPhoto104=nullptr;
}
void AThamesWalker::PocketAsset104(bool ArtOnly)
{
    namespace PH=ThamesPocket;
    auto& H=Pocket100;
    auto& P=H.Local;
    if(ArtOnly){
        if(PocketArt104||P.ArtBusy||P.ArtFailed)return;
        P.ArtBusy=true;
    }else{
        if(!H.Visible||(H.App!=PH::EApp::Archive&&H.App!=PH::EApp::Print)||!PH::Scene104(P.Selected))return;
        if(P.Loaded==P.Selected&&PocketStreetPhoto104)return;
        if(P.Reading)return; // The read in flight will fetch only the last requested image.
        P.Reading=true;P.Failed=false;P.Loaded=-1;PocketStreetPhoto104=nullptr;
    }
    const int Id=ArtOnly?-1:P.Selected;
    const int32 SerialAtRequest=P.Serial;
    FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("ImageWrapper"));
    FString Path=FPaths::ProjectContentDir()/TEXT("Atlas100/Press104.bin");
#if WITH_EDITOR
    Path=FPaths::ProjectDir()/TEXT("../build/City104/Postcards/Press104.bin");
#endif
    Path=FPaths::ConvertRelativePathToFull(Path);
    TWeakObjectPtr<AThamesWalker> Handle(this);
    Async(EAsyncExecution::ThreadPool,[Path,Id,Handle,SerialAtRequest]{
        auto Result=ThamesPocket::ReadPress104(Path,Id);
        AsyncTask(ENamedThreads::GameThread,[Id,Result=MoveTemp(Result),Handle,SerialAtRequest]()mutable{
            AThamesWalker* W=Handle.Get();
            if(!W||W->IsActorBeingDestroyed())return;
            auto& Q=W->Pocket100.Local;
            if(Id<0)Q.ArtBusy=false;
            else{
                Q.Reading=false;
                if(SerialAtRequest!=Q.Serial||Q.Selected!=Id){W->PocketAsset104();return;}
            }
            UTexture2D* Pic=Result.Pixels.IsEmpty()?nullptr:UTexture2D::CreateTransient(Result.X,Result.Y,PF_B8G8R8A8,NAME_None,Result.Pixels);
            if(Pic){Pic->SRGB=true;Pic->NeverStream=true;Pic->Filter=TF_Bilinear;Pic->UpdateResource();}
            if(Id<0){W->PocketArt104=Pic;Q.ArtFailed=Pic==nullptr;}
            else{W->PocketStreetPhoto104=Pic;Q.Failed=Pic==nullptr;Q.Loaded=Pic?Id:-1;}
            W->PocketLog104(!Pic?TEXT("read_failed"):Id<0?TEXT("icons"):TEXT("original"));
        });
    });
}
void AThamesWalker::PocketCollect104(bool Load)
{
    using namespace ThamesPocket;
    if(Ephemeral96()||!GConfig)return;
    auto& A=Pocket100.Local;
    if(Load){
        FString All;
        if(GConfig->GetString(Settings104,TEXT("Places"),All,GGameUserSettingsIni)){
            TArray<FString> List;
            All.Left(808).ParseIntoArray(List,TEXT(","),true);
            for(const auto& Token:List){
                int Id=INDEX_NONE;
                if(LexTryParseString(Id,*Token)&&Scene104(Id))A.Seen.AddUnique(Id);
            }
        }
        GConfig->GetInt(Settings104,TEXT("Tide"),A.Tiles.Record,GGameUserSettingsIni);
        GConfig->GetInt(Settings104,TEXT("Pairs"),A.Pairs.Record,GGameUserSettingsIni);
        GConfig->GetBool(Settings104,TEXT("Thirds"),A.Lines,GGameUserSettingsIni);
        A.Tiles.Record=FMath::Clamp(A.Tiles.Record,0,2000000000);
        if(A.Pairs.Record<6||A.Pairs.Record>100000)A.Pairs.Record=0;
    }else{
        const FString All=FString::JoinBy(A.Seen,TEXT(","),[](int Id){return FString::FromInt(Id);});
        GConfig->SetString(Settings104,TEXT("Places"),*All,GGameUserSettingsIni);
        GConfig->SetInt(Settings104,TEXT("Tide"),A.Tiles.Record,GGameUserSettingsIni);
        GConfig->SetInt(Settings104,TEXT("Pairs"),A.Pairs.Record,GGameUserSettingsIni);
        GConfig->SetBool(Settings104,TEXT("Thirds"),A.Lines,GGameUserSettingsIni);
    }
}

// Match physical sight lines against the catalogue. No pixels leave the game;
// IDs never come from the closest building alone. Walkway labels retain their map pins.
void AThamesWalker::PocketFocus104(float Delta,bool Immediate)
{
    namespace PH=ThamesPocket;
    auto& H=Pocket100;auto& A=H.Local;
    if(!H.Lens()||RidingMetro()||InRoom96()||bWaiting||bAtlas||Stay96.Open()){
        A.Aim={};A.Auto=0.;return;
    }
    if(!Immediate&&A.LastAim>0.&&(A.LastAim-=Delta)>0.)return;
    const double Focal=FMath::Clamp(double(Fov),20.,104.);
    const FVector ForwardAxis=Look.Vector();
    struct FPick{const PH::FReal104* Row;double Score;FVector Pos;FVector2D Angle;};
    TArray<FPick,TInlineAllocator<12>> Candidates;
    for(const auto& Site:PH::StreetPhotos104){
        FVector Mark=Site.Closest(CameraPosition)*.01;
        const FVector Origin=CameraPosition*.01;
        const double Flat=FVector::Dist2D(Origin,Mark);
        if(Flat>Site.Reach())continue;
        // Remain on the camera's level when the subject is a broad surface site.
        // An unpaid concourse can share EN with a street stop before boarding.
        const double LocalGrade=Site.Z-Site.Height;
        if(!Site.Span()&&Origin.Z+.42<LocalGrade&&Flat<Site.Width()+1.8)continue;
        if(Site.Span()&&Flat<6.8){
            const FVector Axis=FVector(Site.DN,Site.DE,0.).GetSafeNormal();
            const double Along=FVector::DotProduct(Axis,ForwardAxis);
            if(FMath::Abs(Along)<.79)continue;
            Mark=Site.Closest(CameraPosition+Axis*FMath::Sign(Along)*3800.)*.01;
        }
        const FVector Rel=Mark-Origin;
        const double Len=FMath::Max(.01,Rel.Size2D());
        if(Len<1.3||Rel.X*ForwardAxis.X+Rel.Y*ForwardAxis.Y<.25*Len*ForwardAxis.Size2D())continue;
        const auto Bearing=Rel.Rotation();
        const double Heading=FRotator::NormalizeAxis(Bearing.Yaw-Look.Yaw);
        const double YawSpread=FMath::RadiansToDegrees(FMath::Atan2(Site.Width()*.68,Len));
        const double Base=FMath::Min(2.,Site.Height*.53)-Origin.Z+Mark.Z-Site.Height;
        const double Top=Rel.Z+Site.Height*(Site.Span()?.48:.91);
        const double Lower=FMath::RadiansToDegrees(FMath::Atan2(Base,Len)),Upper=FMath::RadiansToDegrees(FMath::Atan2(Top,Len));
        const double PitchGap=FMath::Max(0.,FMath::Max(Lower-Look.Pitch,Look.Pitch-Upper));
        const double Pad=FMath::Clamp(Focal*.119,2.4,9.5);
        if(FMath::Abs(Heading)>Pad+FMath::Min(23.,YawSpread)||PitchGap>Pad*.92)continue;
        const double Edge=FMath::Max(0.,FMath::Abs(Heading)-YawSpread);
        const double Rank=Edge*1.7+PitchGap*1.75+FMath::Abs(Heading)*.59+FMath::Abs(Bearing.Pitch-Look.Pitch)*.16+
                          Len*.024+(Site.Span()?1.5:0.)+(Site.Id==A.Aim.Guide?-1.4:0.);
        const auto TestLook=FRotator(FMath::Clamp(Look.Pitch,Lower,Upper),Bearing.Yaw,0.);
        Mark.Z=Origin.Z+Len*FMath::Tan(FMath::DegreesToRadians(TestLook.Pitch));
        Candidates.Add({&Site,Rank,Mark*100.,FVector2D(Heading,TestLook.Pitch-Look.Pitch)});
    }
    Candidates.Sort([](const auto& L,const auto& R){return L.Score<R.Score;});
    PH::FView104 Best;
    for(int j=0;j<FMath::Min(4,Candidates.Num());++j){
        const auto& C=Candidates[j];
        const FVector Axis=(C.Pos-CameraPosition).GetSafeNormal();
        const double Distance=FVector::Distance(C.Pos,CameraPosition);
        const double Limit=FMath::Max(FMath::Min(250.,.46*Distance),Distance-(C.Row->Width()*111.+145.));
        FHitResult Blockage;
        const FVector Front=CameraPosition+Axis*22.;
        if(Limit>40.&&Ray(Front,CameraPosition+Axis*Limit,Blockage))continue;
        // The unstreamed survey includes the station roof, arcades and back walls
        // absent from visibility traces. Keep the near sample inside the free gap.
        if(!C.Row->Span()&&Limit>54.){
            FVector Surface,Normal;int32 Channel=0;
            if(Cast100(Front,CameraPosition+Axis*FMath::Min(425.,Limit),Surface,Normal,Channel,27,-1.))continue;
        }
        Best.Guide=C.Row->Id;Best.Distance=C.Row->From(CameraPosition);
        Best.Screen=C.Angle;Best.Inside=true;break;
    }
    if(Best.Guide!=A.Aim.Guide){
        A.Auto=0.;A.Count=H.Time;A.Aim=Best;
        if(Best.Guide>=0)PocketLog104(TEXT("focus"));
    }
    A.Aim=Best;A.LastAim=H.App==PH::EApp::Scan?.068:.135;
    if(A.Aim.Guide>=0)A.Auto=FMath::Clamp((H.Time-A.Count)/.57,0.,1.);
    else A.Auto=0.;
}
void AThamesWalker::PocketView104(APlayerController* PC,int Scene,int From)
{
    namespace PH=ThamesPocket;
    auto& H=Pocket100;auto& A=H.Local;
    if(!PH::Scene104(Scene)){
        H.Tell(TEXT("这个地点还没有收录可核实的实景照"));
        return;
    }
    if(From==1&&!A.Seen.Contains(Scene)){
        A.Seen.Add(Scene);H.Dirty=true;H.IdleSave=.63;
    }
    A.ReturnTo=From;A.Selected=Scene;A.Credits=false;A.Stamps=false;
    if(From==1&&H.Lens()){A.Pose=Look;A.ShotFov=GoalFov;}
    const FVector Here=MapPosition();
    A.Order.Reset();
    for(const auto& Row:PH::StreetPhotos104)A.Order.Add(Row.Id);
    A.Order.Sort([Here](int x,int y){return PH::Scene104(x)->From(Here)<PH::Scene104(y)->From(Here);});
    PhonePage100(PC,PH::EApp::Archive);
    PocketLog104(From==1?TEXT("scanned"):TEXT("atlas"));
}

void AThamesWalker::PocketExpose104()
{
    namespace PH=ThamesPocket;
    auto& H=Pocket100;
    if(!H.Lens()||bPendingShot||bWaiting)return;
    H.Local.DelayUntil=0.;
    PocketFocus104(0.f,true);
    H.Local.SavedScene=H.Local.Aim.Guide;
    const int SiteID=PocketLens100();
    FString Label;
    if(RidingMetro())
    {
        const int Index=Metro->Stop+(Metro->Run==FThamesMetro::ERun::Road?Metro->Direction:0);
        Label=FString(Metro->Hub?TEXT("区域线"):TEXT("维多利亚线"))+
            (Metro->Run==FThamesMetro::ERun::Road?TEXT("  →  "):TEXT("  ·  "))+PH::StopName(PH::StopID(Metro->Hub,Index));
    }
    else if(const auto* Site=PH::Scene104(H.Local.SavedScene))Label=Site->Name;
    else if(H.Cards.IsValidIndex(SiteID))Label=H.Cards[SiteID].ZH;
    else
    {
        int LocalPin=-1;double Dist=22000.;
        for(int Id:H.Stops){const double L=FVector::Dist2D(MapPosition(),Where(Id));if(L<Dist){LocalPin=Id;Dist=L;}}
        Label=LocalPin>=0?PlaceTitle(LocalPin)+TEXT("附近"):TEXT("伦敦");
    }
    H.PendingTag=Label+TEXT("     /     ")+SkyTitle();
    TakePhoto96();
    if(!bPendingShot){H.Local.SavedScene=-1;H.Tell(TEXT("相机正在处理上一张照片"));}
}
