#include "ThamesInk.h"
#include "ThamesHatch100.h"
#include "ThamesQuay105.h"
#include "ThamesEvents96.h"
#include "ThamesReachAtlas.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Compression.h"
#include "Misc/Paths.h"
#include "ThamesData.h"

namespace ThamesArtwork
{
    UTexture2D* Texture(TArray<uint8>& Bytes,int W,int H,bool Linear)
    {
        if(Bytes.Num()!=W*H*4)return nullptr;
        UTexture2D* T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Bytes.GetData(),Bytes.Num()));
        if(!T)return nullptr;
        T->SRGB=!Linear;T->NeverStream=true;T->Filter=TF_Bilinear;
        T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
        T->UpdateResource();return T;
    }
    UTexture2D* Load(const FString& Name,int W,int H)
    {
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*FThamesSurvey::Asset(Name)))return nullptr;
        return Texture(Data,W,H,false);
    }
}
void AThamesWalker::ReadInk()
{
    if(InkMasks)return;
    constexpr int Width=256;
    TArray<uint8> Raw;
    Raw.Init(255,Width*Width*4);
    for(int J=0;J<Width;J++)for(int I=0;I<Width;I++)
    {
        double A=0.;
        if(I<128)
        {
            const double Radius=FMath::Sqrt(FMath::Square(I-63.5)+FMath::Square(J-63.5));
            A=FMath::Clamp((64.-Radius)*.43,0.,1.);
        }
        else if(J<128)A=1.-FMath::SmoothStep(.04,.99,(I-128)/127.);
        else A=1.-FMath::SmoothStep(.03,.99,(J-128)/127.);
        Raw[(J*Width+I)*4+3]=uint8(A*255+.5);
    }
    InkMasks=ThamesArtwork::Texture(Raw,Width,Width,true);
    {
        static constexpr char Copper[]=
#include "ThamesPrint102.inl"
        ;
        TArray<uint8> Deflated,Channel;
        Channel.SetNumUninitialized(2048*1024);
        if(FBase64::Decode(FString(ANSI_TO_TCHAR(Copper)),Deflated)&&
           FCompression::UncompressMemory(NAME_Zlib,Channel.GetData(),Channel.Num(),Deflated.GetData(),Deflated.Num())){
            Raw.Init(255,Channel.Num()*4);
            for(int32 I=0;I<Channel.Num();++I)Raw[4*I+3]=Channel[I];
            RacePaper102=ThamesArtwork::Texture(Raw,2048,1024,true);
            UI.Velo102=RacePaper102.Get();
        }
    }
    if(ThamesQuay105::Read(Raw))Quay105=ThamesArtwork::Texture(Raw,ThamesQuay105::W,ThamesQuay105::H,false);
    THAMES_EVENT96(Display,TEXT("QUAY105 ready=%d"),Quay105?1:0);
    Raw.Reset();
    if(ThamesCut100::Typeset(Raw))
        Logotype=ThamesArtwork::Texture(Raw,ThamesCut100::Width,ThamesCut100::Height,false);
    else Logotype=ThamesArtwork::Load(TEXT("London.bgra"),2048,416);
    SkyPlates=ThamesArtwork::Load(TEXT("LondonSky.bgra"),2048,3072);
}
void AThamesWalker::PrepareAtlas()
{
    ReadInk();
    if(!HighStreet)
    {
        if(UI.bReach)
        {
            ReachAtlas=MakeShared<FThamesReachAtlas>();
            HighStreet=ReachAtlas->Open();
            if(!HighStreet)
            {
                UE_LOG(LogTemp,Error,TEXT("THAMES reach atlas does not match the active travel boundary"));
                ReachAtlas.Reset();
            }
        }
        else HighStreet=ThamesArtwork::Load(TEXT("HighStreet.bgra"),5120,3200);
        UE_LOG(LogTemp,Display,TEXT("THAMES_GUIDE shops=%d chart=%d mark=%d"),Life.Shops.Num(),HighStreet?1:0,Logotype?1:0);
    }
    if(!HighStreet&&!Plan)Plan=ThamesArtwork::Load(TEXT("Plan.bgra"),1920,1728);
    if(!GuidePictures&&IFileManager::Get().FileExists(*FThamesSurvey::Asset(TEXT("Gallery.bgra"))))
    {
        const int64 Bytes=IFileManager::Get().FileSize(*FThamesSurvey::Asset(TEXT("Gallery.bgra")));
        constexpr int64 RowBytes=2048*288*4;
        const int64 Rows=Bytes/RowBytes;
        const int32 PageHeight=Rows>=8&&Rows<=24&&Bytes%RowBytes==0?int32(Rows*288):2304;
        GuidePictures=ThamesArtwork::Load(TEXT("Gallery.bgra"),2048,PageHeight);
    }
    LoadJournal();
}

void FThamesInk::Icon(int32 Type,double L,double T,double R,uint32 C)
{
    // Centred line symbols. Each stroke lies inside a 24-unit square.
    auto P=[&](double X0,double Y0,double X1,double Y1,float W=1.82f){
        Line(L+R*X0/12,T+R*Y0/12,L+R*X1/12,T+R*Y1/12,C,W*R/12.f);};
    auto Circle=[&](double A,double B,double V,float W=1.72f){
        for(int J=0;J<24;J++)
        {
            double U0=PI*J/12.,V0=PI*(J+1)/12.;
            P(A+V*FMath::Cos(U0),B+V*FMath::Sin(U0),A+V*FMath::Cos(V0),B+V*FMath::Sin(V0),W);
        }
    };
    switch(Type)
    {
        case 0: // magnifier
            Circle(-2,-2,6.65,2);P(3,3,9,9,2.5f);break;
        case 1: // civic portico
            P(-10,-4,0,-10);P(0,-10,10,-4);P(-10,-4,10,-4);
            for(int J=-6;J<=6;J+=6)P(J,-2,J,6,2.65f);
            P(-10,8,10,8,2.5f);break;
        case 2: // fork
            P(-5,9,-5,-2,2.3f);for(int K=-8;K<=-2;K+=3)P(K,-9,K,-2,1.72f);
            P(-8,-2,-2,-2);P(6,-9,6,9,2.18f);P(6,-9,3,-5);P(3,-5,3,1,2.45f);P(3,1,6,1);break;
        case 3: // bag
            P(-8,-4,8,-4);P(-8,-4,-9,8);P(8,-4,9,8);P(-9,8,9,8);
            P(-4,-1,-4,-7);P(-4,-7,-2,-9);P(-2,-9,2,-9);P(2,-9,4,-7);P(4,-7,4,-1);break;
        case 4: // coffee
            P(-9,-4,5,-4);P(-9,-4,-8,4);P(-8,4,-6,6);P(-6,6,2,6);P(2,6,5,3);P(5,3,5,-4);
            P(5,-3,9,-3);P(9,-3,9,1);P(9,1,5,2);P(-10,9,8,9);
            P(-5,-7,-4,-10);P(0,-7,1,-10);break;
        case 5: // bookmark
            P(-6,9,-6,-9);P(-6,-9,6,-9);P(6,-9,6,9);P(6,9,0,4);P(0,4,-6,9);break;
        case 6: // history
            Circle(0,0,8.45);P(0,-6,0,.4);P(0,0,5,3);break;
        case 7: // sight
            Circle(0,0,7.38);Dot(L,T,R*.274,C);
            P(-11,0,-7,0);P(7,0,11,0);P(0,7,0,11);P(0,-7,0,-11);break;
        case 8:P(-7,-7,7,7);P(-7,7,7,-7);break;
        case 9:P(-9,0,9,0);P(0,-9,0,9);break;
        case 10:P(-9,0,9,0);break;
        case 11:P(-8,0,8,0);P(1,-7,8,0);P(1,7,8,0);break;
        case 12:P(8,0,-8,0);P(-1,-7,-8,0);P(-1,7,-8,0);break;
        case 13: // external page
            P(-8,-3,-8,8);P(-8,8,7,8);P(7,8,7,2);P(-8,-3,-3,-3);P(-1,1,8,-8);P(8,-8,1,-8);P(8,-8,8,-1);break;
        case 14: // map
            P(-10,-6,-4,-9);P(-4,-9,4,-6);P(4,-6,10,-9);P(-10,9,-4,6);P(-4,6,4,9);P(4,9,10,6);
            P(-10,-6,-10,9);P(-4,-9,-4,6);P(4,-6,4,9);P(10,-9,10,6);break;
        case 15:P(-8,-5,8,-5);P(-8,0,8,0);P(-8,5,8,5);break;
        case 16: // sliders
            P(-9,-5,-5,-5);P(-1,-5,9,-5);P(-9,5,1,5);P(5,5,9,5);
            Circle(-3,-5,2.38);Circle(3,5,2.38);break;
        case 17: // directions
            P(-9,0,0,-9);P(0,-9,9,0);P(9,0,0,9);P(0,9,-9,0);P(-3,2,-3,-1);P(-3,-1,3,-1);
            P(1,-3,3,-1);P(1,1,3,-1);break;
        case 18: // house
            P(-10,0,0,-9);P(0,-9,10,0);P(-7,-2,-7,8);P(7,-2,7,8);P(-7,8,7,8);P(-2,7,-2,1);P(2,7,2,1);break;
        case 19: // departure
            P(-1,-8,-8,-8);P(-8,-8,-8,8);P(-8,8,-1,8);P(-1,0,9,0);P(4,-5,9,0);P(4,5,9,0);break;
        case 20: // walking
            Dot(L+R*2/12,T-R*.72,R*.167,C);P(-1,-5,2,-5);P(-1,-5,-3,2,2.6f);
            P(-1,-5,-6,-1);P(-6,-1,-7,3);P(2,-5,4,-1);P(4,-1,8,0);P(-3,2,-6,9);P(-3,2,2,4);P(2,4,4,10);break;
        case 21:P(-8,0,-2,6,2.7f);P(-2,6,8,-6,2.7f);break;
        case 22: // layers
            P(-10,-4,0,-9);P(0,-9,10,-4);P(10,-4,0,1);P(0,1,-10,-4);
            P(-10,0,0,5);P(0,5,10,0);P(-10,4,0,9);P(0,9,10,4);break;
        case 23: // tiled route
            Circle(-6,6,2);Circle(6,-6,2);P(-4,6,6,6);P(6,6,8,4);P(8,4,8,2);P(8,2,6,0);
            P(6,0,-6,0);P(-6,0,-8,-2);P(-8,-2,-8,-4);P(-8,-4,-6,-6);P(-6,-6,4,-6);break;
        case 24:P(-6,-3,0,3);P(0,3,6,-3);break;
        case 25:P(-6,3,0,-3);P(0,-3,6,3);break;
        case 26:Circle(0,0,5.1);for(int j=0;j<8;j++){double A=PI*j/4.;P(7.5*cos(A),7.5*sin(A),10.1*cos(A),10.1*sin(A));}break;
        default:Dot(L,T,R*.21,C);
    }
}

// One course plate is kept while choosing, released before entering the grid.
// Header and decompression are bounded. Missing files use the vector road book.
void AThamesWalker::SelectChart106(int Pick)
{
    if(Pick==Loaded106)return;
    Chart106=nullptr;Loaded106=Pick;
    if(Pick<0||Pick>8)return; // 8 is the shared studio illustration, never a race.
    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100")/FString::Printf(TEXT("Plan106_%d.bin"),Pick+1));
    TUniquePtr<IFileHandle> Stream(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*Path));
    struct FPlateHeader{uint32 Code,Id,Width,Height;float Transform[9];uint32 Size;};
    static_assert(sizeof(FPlateHeader)==56);
    FPlateHeader H{};
    if(!Stream||!Stream->Read(reinterpret_cast<uint8*>(&H),sizeof(H))||H.Code!=0x36303143||
       H.Id!=uint32(Pick+1)||H.Width!=1888||H.Height!=1072||!H.Size||H.Size>8*1024*1024||
       Stream->Size()!=int64(sizeof(H)+H.Size))return;
    for(float U:H.Transform)if(!FMath::IsFinite(U)||FMath::Abs(U)>65536.f)return;
    TArray<uint8> Packed,Surface;
    Packed.SetNumUninitialized(H.Size);
    Surface.SetNumUninitialized(H.Width*H.Height*4);
    if(!Stream->Read(Packed.GetData(),Packed.Num())||
       !FCompression::UncompressMemory(NAME_Zlib,Surface.GetData(),Surface.Num(),Packed.GetData(),Packed.Num()))return;
    FMemory::Memcpy(Projection106,H.Transform,sizeof(H.Transform));
    Chart106=ThamesArtwork::Texture(Surface,H.Width,H.Height,false);
}
