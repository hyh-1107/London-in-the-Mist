#include "ThamesCall100.h"
#include "Async/Async.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <sapi.h>
#include <wrl/client.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
namespace ThamesPA100
{
using Microsoft::WRL::ComPtr;
static int32 LocalVoice(ISpVoice& Voice)
{
    ComPtr<ISpObjectTokenCategory> Category;
    if(FAILED(::CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Category.GetAddressOf())))||
       FAILED(Category->SetId(SPCAT_VOICES,false)))return -1;
    // Use installed Microsoft desktop voices only. Never prompt, connect, change defaults or open a speaker.
    for(int32 LCID100:{0x809,0x409,0x804}){
        ComPtr<IEnumSpObjectTokens> Tokens;
        const FString Filter=FString::Printf(TEXT("Language=%X;Vendor=Microsoft"),LCID100);
        if(FAILED(Category->EnumTokens(*Filter,nullptr,Tokens.GetAddressOf())))continue;
        ComPtr<ISpObjectToken> Token;ULONG Found=0;
        if(SUCCEEDED(Tokens->Next(1,Token.GetAddressOf(),&Found))&&Found&&Token&&SUCCEEDED(Voice.SetVoice(Token.Get())))return LCID100;
    }
    return -1;
}
static bool Line(ISpVoice& Voice,const TCHAR* Text,TArray<float>& Samples)
{
    ComPtr<IStream> Memory;ComPtr<ISpStream> Output;
    WAVEFORMATEX Format={WAVE_FORMAT_PCM,1,22050,44100,2,16,0};
    if(FAILED(::CreateStreamOnHGlobal(nullptr,true,Memory.GetAddressOf()))||
       FAILED(::CoCreateInstance(CLSID_SpStream,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Output.GetAddressOf())))||
       FAILED(Output->SetBaseStream(Memory.Get(),SPDFID_WaveFormatEx,&Format))||
       FAILED(Voice.SetOutput(Output.Get(),false))||
       FAILED(Voice.Speak(Text,SPF_IS_NOT_XML,nullptr)))return false;
    STATSTG Info={};LARGE_INTEGER Begin={};
    if(FAILED(Memory->Stat(&Info,STATFLAG_NONAME))||Info.cbSize.QuadPart<1024||Info.cbSize.QuadPart>44100*8||
       FAILED(Memory->Seek(Begin,STREAM_SEEK_SET,nullptr)))return false;
    TArray<int16> Raw;Raw.SetNumUninitialized(int32(Info.cbSize.QuadPart/2));ULONG Bytes=0;
    if(FAILED(Memory->Read(Raw.GetData(),Raw.Num()*2,&Bytes))||Bytes!=ULONG(Raw.Num()*2))return false;
    int32 A=0,B=Raw.Num();
    while(A<B&&FMath::Abs(int(Raw[A]))<100)++A;
    while(B>A&&FMath::Abs(int(Raw[B-1]))<100)--B;
    A=FMath::Max(0,A-240);B=FMath::Min(Raw.Num(),B+670);
    if(B-A<768)return false;
    // Public address driver, not a chorus: remove lows, roll off treble and add one very short reflection.
    float Cap=0,Lo=0,Hi=0;Samples.Reserve(B-A);
    for(int32 i=A;i<B;++i){
        const float Dry=Raw[i]/32768.f;
        Lo+=.069f*(Dry-Lo);Hi+=.66f*(Dry-Lo-Hi);
        const float Y=Hi+(i-A>937?.072f*Samples[i-A-938]:0.f);
        Cap=FMath::Max(Cap,FMath::Abs(Y));Samples.Add(Y);
    }
    const float Gain=11600.f/FMath::Max(Cap,.086f);
    for(float& Value:Samples)Value=FMath::Clamp(Value*Gain,-11600.f,11600.f);
    return true;
}
static int32 Prepare(FThamesCall100& Set)
{
    ComPtr<ISpVoice> Voice;
    if(FAILED(::CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(Voice.GetAddressOf()))))return -1;
    const int32 LCID100=LocalVoice(*Voice.Get());
    if(LCID100<0)return -1;
    const TCHAR* const EN[]={TEXT("Vauxhall"),TEXT("Pimlico"),TEXT("Victoria"),TEXT("Westminster"),TEXT("Saint James's Park")};
    const TCHAR* const ZH[]={TEXT("沃克斯豪尔"),TEXT("皮姆利科"),TEXT("维多利亚"),TEXT("威斯敏斯特"),TEXT("圣詹姆斯公园")};
    Voice->SetRate(-1);
    for(int32 i=0;i<10;++i){
        const FString Statement=LCID100==0x804?
            (i<5?FString::Printf(TEXT("下一站，%s。"),ZH[i%5]):FString::Printf(TEXT("%s站到了。"),ZH[i%5])):
            (i<5?FString::Printf(TEXT("Next station, %s."),EN[i%5]):FString::Printf(TEXT("This is %s."),EN[i%5]));
        if(!Line(*Voice.Get(),*Statement,Set.Lines[i]))return -1;
    }
    return LCID100;
}
}
#endif
TSharedRef<FThamesCall100,ESPMode::ThreadSafe> FThamesCall100::Start()
{
    auto Clips=MakeShared<FThamesCall100,ESPMode::ThreadSafe>();
#if PLATFORM_WINDOWS
    Async(EAsyncExecution::Thread,[Clips](){
        const HRESULT Status=::CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        int32 Locale=-1;
        if(SUCCEEDED(Status)){
            Locale=ThamesPA100::Prepare(*Clips);
            ::CoUninitialize();
        }
        Clips->Ready.store(Locale,std::memory_order_release);
    });
#else
    Clips->Ready.store(-1,std::memory_order_release);
#endif
    return Clips;
}
