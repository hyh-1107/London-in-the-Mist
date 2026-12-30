// Included after ThamesBook96. Camera, phone and the paper book own a single set
// of photographs. No copy of the original or hidden access to other albums.
#include "ThamesLocalGuide.h"
#include "ThamesMetro.h"
namespace ThamesPocket
{
    static const TCHAR* const RecordSection=TEXT("Thames.RiverPost100");
    static const TCHAR* const NotesSection=TEXT("Thames.Captions100");
}
void AThamesWalker::PocketBook100()
{
    using namespace ThamesBook96;
    Read(Album96,AlbumFolder96(),Ephemeral96());
    auto& B=Pocket100;
    B.Cards.Reset(Count);
    for(int k=0;k<Count;++k)
    {
        const auto& F=Folio[k];
        B.Cards.Add(ThamesPocket::FCard{F.Name,F.En,F.Story,Album96[k],F.At,!Album96[k].IsEmpty()});
    }
}
int AThamesWalker::PocketLens100()const
{
    using namespace ThamesBook96;
    if(RidingMetro()||bAtlas||UI.bTitle||Stay96.Mirror())return -1;
    if(Watching96>=0&&Watching96<Count&&InFrame(Folio[Watching96],CameraPosition,Look,Feet))return Watching96;
    for(int i=0;i<Count;++i)if(InFrame(Folio[i],CameraPosition,Look,Feet))return i;
    return -1;
}
void AThamesWalker::PocketRead100()
{
    auto& B=Pocket100;
    LoadJournal();
    PocketBook100();
    if(!B.Loaded)
    {
        B.Loaded=true;PocketCollect104(true);
        if(!Ephemeral96())
        {
            int32 Chapter=0,Moves=0,Score=0;
            GConfig->GetInt(ThamesPocket::RecordSection,TEXT("Envelope"),Chapter,GGameUserSettingsIni);
            GConfig->GetInt(ThamesPocket::RecordSection,TEXT("Trip"),Moves,GGameUserSettingsIni);
            GConfig->GetInt(ThamesPocket::RecordSection,TEXT("Stamps"),Score,GGameUserSettingsIni);
            if(!B.Run.Read(Chapter,Moves,Score))B.Run={};
        }
        B.Site=FMath::Clamp(Watching96>=0?Watching96:Desk96,0,ThamesBook96::Count-1);
    }
    B.To=B.Run.Next(B.Run.Here(),1);
    PocketStreet100();
    PocketParse100();
}
void AThamesWalker::PocketSave100()
{
    auto& B=Pocket100;
    if(!B.Loaded||!B.Dirty)return;
    B.Dirty=false;
    if(Ephemeral96())return;
    PocketCollect104(false);
    GConfig->SetInt(ThamesPocket::RecordSection,TEXT("Envelope"),B.Run.Number,GGameUserSettingsIni);
    GConfig->SetInt(ThamesPocket::RecordSection,TEXT("Trip"),B.Run.Save(),GGameUserSettingsIni);
    GConfig->SetInt(ThamesPocket::RecordSection,TEXT("Stamps"),B.Run.Completed,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    PocketState100(TEXT("persist"));
}
void AThamesWalker::PocketStreet100(int To)
{
    auto& B=Pocket100;
    const FVector Here=MapPosition();
    const int32 N=ThamesLocalGuide::Total(Life.Shops.Num(),UI.bReach);
    B.Stops.Reset();
    for(int i=0;i<N;++i)if(!B.StarOnly||UI.Stars.Contains(i))B.Stops.Add(i);
    B.Stops.Sort([this,Here](int x,int y){
        return FVector::DistSquared2D(Here,Where(x))<FVector::DistSquared2D(Here,Where(y));});
    B.Place=FMath::Max(0,B.Stops.IndexOfByKey(To));
}
void AThamesWalker::PocketPin100(int Item)
{
    if(Item<0||Item>=ThamesLocalGuide::Total(Life.Shops.Num(),UI.bReach))return;
    auto& B=Pocket100;
    if(UI.Stars.Remove(Item))
    {
        B.Tell(TEXT("已从地图收藏中移除"));
        if(B.StarOnly)
        {
            B.Stops.Remove(Item);
            B.Place=FMath::Max(0,FMath::Min(B.Place,B.Stops.Num()-1));
        }
    }
    else
    {
        UI.Stars.AddUnique(Item);B.Tell(TEXT("已同步到地图收藏"));
    }
    StoreJournal();PocketState100(TEXT("pin"));
}
void AThamesWalker::PocketParse100()
{
    auto& B=Pocket100;
    if(B.Listing){B.Rescan=true;return;}
    B.Listing=true;B.Rescan=false;
    const FString Folder=AlbumFolder96();
    TWeakObjectPtr<AThamesWalker> Weak(this);
    Async(EAsyncExecution::ThreadPool,[Weak,Folder](){
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files,*(Folder/TEXT("Thames_*.png")),true,false);
        Files.RemoveAll([](const FString& V){return !ThamesBook96::ValidName(V);});
        Files.Sort([](const FString& A,const FString& C){return A>C;});
        AsyncTask(ENamedThreads::GameThread,[Weak,Files=MoveTemp(Files)]()mutable{
            auto* W=Weak.Get();if(!W)return;
            auto& H=W->Pocket100;
            H.Listing=false;
            if(H.Rescan){W->PocketParse100();return;}
            H.Reel=MoveTemp(Files);
            H.Item=FMath::Max(0,H.Reel.IndexOfByKey(H.InGallery));
            if(H.Visible)W->PocketPreview100();
        });
    });
}
void AThamesWalker::PocketPreview100()
{
    using namespace ThamesBook96;
    using EA=ThamesPocket::EApp;
    auto& B=Pocket100;
    FString KeyFile;
    if(B.Visible)
    {
        if(B.App==EA::Story&&B.Cards.IsValidIndex(B.Site))KeyFile=B.Cards[B.Site].Print;
        if((B.App==EA::Album||B.App==EA::Full)&&B.Reel.IsValidIndex(B.Item))KeyFile=B.InGallery=B.Reel[B.Item];
    }
    if(KeyFile==B.SeenFile&&(PocketPhoto100||B.Decode))return;
    ++B.Serial;B.SeenFile=KeyFile;PocketPhoto100=nullptr;B.Preview=false;
    if(!ValidName(KeyFile))return;
    if(!B.Local.Exif.Contains(KeyFile)&&!Ephemeral96()){
        int Recorded=INDEX_NONE;
        if(GConfig->GetInt(TEXT("Thames.Matched104"),*KeyFile,Recorded,GGameUserSettingsIni))B.Local.Exif.Add(KeyFile,Recorded);
    }
    if(!B.Notes.Contains(KeyFile)&&!Ephemeral96())
    {
        FString Text;
        if(GConfig->GetString(ThamesPocket::NotesSection,*KeyFile,Text,GGameUserSettingsIni))
            B.Notes.Add(KeyFile,Text.Left(110));
    }
    // Never exceed one pending decode across page/album changes.
    if(B.Decode)return;
    B.Decode=true;
    const int32 Ticket=B.Serial;
    FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("ImageWrapper"));
    const FString File=AlbumFolder96()/KeyFile;
    TWeakObjectPtr<AThamesWalker> Weak(this);
    Async(EAsyncExecution::ThreadPool,[Weak,Ticket,File](){
        FPreview Result=Decode(File);
        AsyncTask(ENamedThreads::GameThread,[Weak,Ticket,Result=MoveTemp(Result)](){
            auto* W=Weak.Get();if(!W)return;
            auto& H=W->Pocket100;
            H.Decode=false;
            if(!H.Visible)return;
            if(H.Serial!=Ticket){W->PocketPreview100();return;}
            if(Result.Pixels.Num()!=int64(Result.W)*Result.H*4||Result.Pixels.IsEmpty())return;
            auto* T=UTexture2D::CreateTransient(Result.W,Result.H,PF_B8G8R8A8,NAME_None,Result.Pixels);
            if(!T)return;
            T->SRGB=true;T->NeverStream=true;T->UpdateResource();
            W->PocketPhoto100=T;H.Preview=true;
            W->PocketState100(TEXT("print"));
        });
    });
}
void AThamesWalker::PocketHit100(bool bSaved,int ID)
{
    auto& B=Pocket100;
    if(!B.Pending)return;
    B.Pending=false;
    const FString KeyFile=FPaths::GetCleanFilename(LastPhoto);
    if(!bSaved||!ThamesBook96::ValidName(KeyFile))
    {
        B.Tell(TEXT("没有存下照片，请检查空间"));return;
    }
    B.Pulse=.19;
    PocketBook100();
    B.PhotoStamp=ID;
    if(B.Cards.IsValidIndex(ID))
    {
        B.Site=ID;
        B.Tell(FString(TEXT("手记已收录    /    "))+B.Cards[ID].ZH,2.7);
    }
    else B.Tell(TEXT("照片已保存    /    A  查看"));
    B.InGallery=KeyFile;
    if(B.Local.SavedScene>=0){
        B.Local.Exif.Add(KeyFile,B.Local.SavedScene);
        if(!Ephemeral96()){
            GConfig->SetInt(TEXT("Thames.Matched104"),*KeyFile,B.Local.SavedScene,GGameUserSettingsIni);
            B.Dirty=true;B.IdleSave=.42;
        }
        PocketLog104(TEXT("linked"));
    }
    B.Local.SavedScene=-1;
    if(!B.PendingTag.IsEmpty())
    {
        B.Notes.Add(KeyFile,B.PendingTag);
        if(!Ephemeral96())
        {
            GConfig->SetString(ThamesPocket::NotesSection,*KeyFile,*B.PendingTag,GGameUserSettingsIni);
            B.Dirty=true;B.IdleSave=.42;
        }
    }
    B.Reel.Remove(KeyFile);B.Reel.Insert(KeyFile,0);B.Item=0;
    if(B.Listing)B.Rescan=true;
    PocketPreview100();
    PocketState100(TEXT("shutter"));
}
