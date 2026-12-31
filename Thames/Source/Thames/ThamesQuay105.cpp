#include "ThamesQuay105.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"

bool ThamesQuay105::Read(TArray<uint8>& BGRA)
{
    const FString Leaf=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Quay105.bin"));
    TUniquePtr<IFileHandle> Stream(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*Leaf));
    constexpr int32 Size=W*H*4;
    if(!Stream||Stream->Size()!=Size)return false;
    BGRA.SetNumUninitialized(Size);
    if(!Stream->Read(BGRA.GetData(),Size)){BGRA.Reset();return false;}
    // Neutral print shading at the type and credits. No per-frame colour pass.
    uint16 Left[W];
    for(int x=0;x<W;x++)Left[x]=uint16(256.f*(.224f+.776f*FMath::SmoothStep(.18f,.615f,float(x)/W)));
    auto* C=BGRA.GetData();
    for(int y=0;y<H;y++){
        const float t=float(y)/H;
        const unsigned Shade=uint32(256.f*(1.f-.83f*FMath::SmoothStep(.72f,1.f,t)-.194f*(1.f-FMath::SmoothStep(0.f,.48f,t))));
        for(int x=0;x<W;x++,C+=4){
            const unsigned light=(Left[x]*Shade)>>8;
            const unsigned dark=256-light;
            C[0]=uint8((C[0]*light+dark*16u)>>8);
            C[1]=uint8((C[1]*light+dark*15u)>>8);
            C[2]=uint8((C[2]*light+dark*14u)>>8);
            C[3]=255;
        }
    }
    return true;
}
