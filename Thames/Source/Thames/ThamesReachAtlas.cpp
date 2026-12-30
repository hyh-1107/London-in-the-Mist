#include "ThamesReachAtlas.h"
#include "ThamesBanks.h"
#include "ThamesInk.h"
#include "ThamesData.h"
#include "Async/Async.h"
#include "Misc/Crc.h"
#include "Misc/Compression.h"
#include "Misc/ScopeLock.h"
#include "UObject/StrongObjectPtr.h"

namespace ThamesArtwork
{
    UTexture2D* Texture(TArray<uint8>& Bytes,int W,int H,bool Linear);
}
namespace ThamesStreetPages
{
    struct FRecord
    {
        uint32 Key=0,W=0,H=0,N=0,Check=0,Seek=0;
        bool Sane(int64 FileSize,int64 MinOffset)const
        {
            const uint32 Side=Key>=20000?680:712;
            const bool Valid=Key==0?(W==2560&&H==1664):(Key>=10000&&Key<30000&&W==Side&&H==Side);
            return Valid&&N>0&&N<=W*H*4+8192&&Seek>=MinOffset&&int64(Seek)+N<=FileSize;
        }
    };
    // No UObject access from the worker pool. Workers retain just the file
    // reader until the last bounded request completes, even during level travel.
    struct FSource
    {
        TUniquePtr<FArchive> Reader;
        FCriticalSection Lock;
        TArray<uint8> Fetch(const FRecord& R)
        {
            TArray<uint8> Packed,Out;
            Packed.SetNumUninitialized(R.N);
            {
                FScopeLock Guard(&Lock);
                Reader->Seek(R.Seek);Reader->Serialize(Packed.GetData(),R.N);
                if(Reader->IsError())return {};
            }
            Out.SetNumUninitialized(R.W*R.H*4);
            if(!FCompression::UncompressMemory(NAME_Zlib,Out.GetData(),Out.Num(),Packed.GetData(),R.N)||
                FCrc::MemCrc32(Out.GetData(),Out.Num())!=R.Check)return {};
            return Out;
        }
    };
    struct FTile
    {
        TStrongObjectPtr<UTexture2D> Image;
        uint64 Use=0;
        int32 Key=0;
    };
    struct FInFlight
    {
        int32 Key;
        TFuture<TArray<uint8>> Future;
    };
}
class FThamesAtlasPages
{
    using FRecord=ThamesStreetPages::FRecord;
    using FSource=ThamesStreetPages::FSource;
    using FTile=ThamesStreetPages::FTile;
    TSharedPtr<FSource,ESPMode::ThreadSafe> Source=MakeShared<FSource,ESPMode::ThreadSafe>();
    TMap<int32,FRecord> Book;
    TSet<int32> Bad;
    TArray<FTile> Slots;
    TArray<ThamesStreetPages::FInFlight> Queue;
    uint64 LastFrame=MAX_uint64;
    int32 Gutter=4;
public:
    int32 Cached()const{return Slots.Num();}
    int32 Pending()const{return Queue.Num();}
    int32 Failed()const{return Bad.Num();}
    UTexture2D* Open()
    {
        const auto Path=FThamesSurvey::Asset(TEXT("Banks79.bytes"));
        Source->Reader.Reset(IFileManager::Get().CreateFileReader(*Path));
        if(!Source->Reader||Source->Reader->TotalSize()<48)return nullptr;
        FArchive& Ar=*Source->Reader;
        uint32 Magic=0,Version=0,Count=0,Pad=0;uint8 Digest[32];
        Ar<<Magic<<Version<<Count<<Pad;Ar.Serialize(Digest,32);
        if(Ar.IsError()||Magic!=0x39374254||Version!=1||Count<1||Count>4096||Pad!=4||
            !BytesToHex(Digest,32).Equals(ThamesBanks::Digest(),ESearchCase::IgnoreCase))return nullptr;
        Gutter=int32(Pad);
        int64 Next=48+24*Count;
        for(uint32 I=0;I<Count;++I)
        {
            FRecord R;Ar<<R.Key<<R.W<<R.H<<R.N<<R.Check<<R.Seek;
            if(Ar.IsError()||!R.Sane(Ar.TotalSize(),Next)||R.Seek!=Next||Book.Contains(int32(R.Key)))return nullptr;
            Book.Add(int32(R.Key),R);Next+=R.N;
        }
        const FRecord* Overview=Book.Find(0);
        if(!Overview||Next!=Ar.TotalSize())return nullptr;
        auto Bytes=Source->Fetch(*Overview);
        return ThamesArtwork::Texture(Bytes,Overview->W,Overview->H,false);
    }
    // Reuse texture allocations so scrolling cannot accumulate discarded
    // transient textures between garbage collections.
    void Tick()
    {
        if(LastFrame==GFrameCounter)return;
        LastFrame=GFrameCounter;
        for(int32 I=0;I<Queue.Num();++I)
        {
            if(!Queue[I].Future.IsReady())continue;
            const int32 Key=Queue[I].Key;
            auto Pixels=Queue[I].Future.Get();
            Queue.RemoveAtSwap(I);
            const FRecord& R=Book.FindChecked(Key);
            if(!Pixels.Num()){Bad.Add(Key);break;}
            FTile* Victim=nullptr;int Num=0;
            for(auto& T:Slots)if((T.Key>=20000)==(Key>=20000))
            {
                ++Num;if(!Victim||Victim->Use>T.Use)Victim=&T;
            }
            if(Num<(Key>=20000?16:12))
            {
                auto* Img=ThamesArtwork::Texture(Pixels,R.W,R.H,false);
                if(!Img){Bad.Add(Key);break;}
                Victim=&Slots.AddDefaulted_GetRef();
                Victim->Image.Reset(Img);
            }
            else
            {
                auto* Region=new FUpdateTextureRegion2D(0,0,0,0,R.W,R.H);
                auto* Buffer=new TArray<uint8>(MoveTemp(Pixels));
                Victim->Image->UpdateTextureRegions(0,1,Region,R.W*4,4,Buffer->GetData(),
                    [Buffer,Region](uint8*,const FUpdateTextureRegion2D*){delete Buffer;delete Region;});
            }
            Victim->Key=Key;Victim->Use=GFrameCounter;break;
        }
    }
    UTexture2D* Get(int32 Key)
    {
        for(auto& T:Slots)if(T.Key==Key){T.Use=GFrameCounter;return T.Image.Get();}
        const FRecord* R=Book.Find(Key);
        if(!R||Queue.Num()>=2||Bad.Contains(Key))return nullptr;
        for(const auto& Job:Queue)if(Job.Key==Key)return nullptr;
        Queue.Add(ThamesStreetPages::FInFlight{Key,Async(EAsyncExecution::ThreadPool,[Handle=Source,Record=*R](){return Handle->Fetch(Record);})});
        return nullptr;
    }
    void Draw(FThamesInk& D,UTexture2D* Base,FVector2D Left,FVector2D Size,FVector2D Top,FVector2D Area)
    {
        Tick();
        // The historical journal uses .75 plan units per metre and E=-700,
        // N=446 as zero. The new atlas extends west/north to E=-4352, N=2816.
        const FVector2D A=(Top+FVector2D(2739.,1777.5))/.75,Span=Area/.75;
        if(Span.X<=0||Span.Y<=0)return;
        const FVector2D B=A+Span;
        auto Paint=[&](UTexture2D* T,FVector2D P,FVector2D Extent,int Pad)
        {
            if(!T)return;
            const FVector2D Lo(FMath::Max(A.X,P.X),FMath::Max(A.Y,P.Y));
            const FVector2D Hi(FMath::Min(B.X,P.X+Extent.X),FMath::Min(B.Y,P.Y+Extent.Y));
            if(Hi.X<=Lo.X||Hi.Y<=Lo.Y)return;
            const FVector2D Padding(double(Pad)/T->GetSizeX(),double(Pad)/T->GetSizeY());
            const auto UVSize=FVector2D(1.,1.)-Padding*2.;
            const auto UV=Padding+(Lo-P)/Extent*UVSize;
            const auto Range=(Hi-Lo)/Extent*UVSize;
            const auto X=(Left+(Lo-A)/Span*Size)*D.S;
            const auto Y=(Hi-Lo)/Span*Size*D.S;
            D.Sheet.DrawTexture(T,X.X,X.Y,Y.X,Y.Y,UV.X,UV.Y,Range.X,Range.Y,FLinearColor::White,BLEND_Opaque);
        };
        D.Box(Left.X,Left.Y,Size.X,Size.Y,0xF4F5F6);
        Paint(Base,{0.,0.},{10240.,6656.},0);
        const double Density=Size.X/Span.X;
        for(int Layer=1;Layer<=2;++Layer)
        {
            const int SizeM=Layer==1?1024:256;
            if(Density<(Layer==1?.46:1.43))continue;
            const int X0=FMath::Max(0,FMath::FloorToInt(A.X/SizeM)),X1=FMath::Min(10240/SizeM-1,FMath::FloorToInt(B.X/SizeM));
            const int Y0=FMath::Max(0,FMath::FloorToInt(A.Y/SizeM)),Y1=FMath::Min(6655/SizeM,FMath::FloorToInt(B.Y/SizeM));
            if((X1-X0+1)*(Y1-Y0+1)>(Layer==1?11:15))continue;
            const int CX=FMath::FloorToInt((A.X+B.X)*.5/SizeM),CY=FMath::FloorToInt((A.Y+B.Y)*.5/SizeM);
            for(int Dist=0;Dist<10;++Dist)for(int J=Y0;J<=Y1;++J)for(int I=X0;I<=X1;++I)
            {
                if(FMath::Max(FMath::Abs(I-CX),FMath::Abs(J-CY))!=Dist)continue;
                Paint(Get(Layer*10000+J*100+I),FVector2D(I*SizeM,J*SizeM),FVector2D(SizeM,SizeM),Gutter);
            }
        }
    }
};
UTexture2D* FThamesReachAtlas::Open()
{
    Pages=MakeShared<FThamesAtlasPages>();return Pages->Open();
}
void FThamesReachAtlas::Draw(FThamesInk& D,UTexture2D* Base,FVector2D Left,FVector2D Size,FVector2D Top,FVector2D Area)
{
    if(Pages&&Base)Pages->Draw(D,Base,Left,Size,Top,Area);
}
int32 FThamesReachAtlas::Cached()const{return Pages?Pages->Cached():0;}
int32 FThamesReachAtlas::Pending()const{return Pages?Pages->Pending():0;}
int32 FThamesReachAtlas::Failed()const{return Pages?Pages->Failed():0;}

