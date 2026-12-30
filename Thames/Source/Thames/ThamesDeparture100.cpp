// This game ships monolithic. ObjectSystemReady follows Slate/RHI init and
// precedes PreLoadingScreen and the engine's first PlayMovie in 5.8.
// Keep the editor and commandlets out of it. No level, stream, game font or UObject dependency.
#include "CoreMinimal.h"
#if !WITH_EDITOR && IS_MONOLITHIC
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "MoviePlayer.h"
#include "Widgets/SLeafWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Styling/CoreStyle.h"
#include "ThamesHatch100.h"
#include "ThamesBend100.h"
namespace ThamesDeparture100
{
    struct FInspection
    {
        int32 Pass=0;
        FIntPoint Extent{0,0};
        TArray<FColor> RGBA;
    };
    // Only an explicit isolated game QA session may capture our own loading surface.
    static FInspection& Capture(){static FInspection Page;return Page;}
    class SFirstCrossing final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SFirstCrossing){} SLATE_END_ARGS()
        void Construct(const FArguments&)
        {
            Started=FPlatformTime::Seconds();
            TArray<uint8> Raw;
            if(ThamesCut100::Typeset(Raw))
                Brand=FSlateDynamicImageBrush::CreateWithImageData(FName(TEXT("Thames.Departure100")),
                    FVector2f(ThamesCut100::Width,ThamesCut100::Height),Raw);
            Paper=FCoreStyle::Get().GetBrush("WhiteBrush");
            Inspect=FParse::Param(FCommandLine::Get(),TEXT("SurveyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("THCold100"))
                    &&FParse::Param(FCommandLine::Get(),TEXT("THProfileQA96"));
        }
        virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(960,540);}
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                              int32 Z,const FWidgetStyle&,bool)const override
        {
            using namespace ThamesBend100;
            const FVector2f Size=G.GetLocalSize();
            if(Size.X<64||Size.Y<64)return Z;
            const float Scale=FMath::Min(Size.X/1600.f,Size.Y/1000.f);
            const FVector2f O=Size*.5f-FVector2f(800,500)*Scale;
            auto Region=[&](float X,float Y,float Width,float Height){
                return G.ToPaintGeometry(FVector2f(Width,Height)*Scale,FSlateLayoutTransform(O+FVector2f(X,Y)*Scale));
            };
            auto Ink=[](int R,int Green,int B){return FLinearColor::FromSRGBColor(FColor(R,Green,B));};
            const auto Cream=Ink(252,246,231),Mint=Ink(113,176,170),Honey=Ink(255,204,88);
            FSlateDrawElement::MakeBox(Out,Z,G.ToPaintGeometry(),Paper,ESlateDrawEffect::None,Ink(9,26,39));
            auto Label=[&](float X,float Y,float Pt,const TCHAR* Text,FLinearColor Hue){
                const auto Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::Max(9,FMath::RoundToInt(Pt*Scale)));
                FSlateDrawElement::MakeText(Out,Z+4,Region(X,Y,790,78),FString(Text),Font,ESlateDrawEffect::None,Hue);
            };
            auto Project=[&](FXY A) {
                return O+FVector2f(280.f+1040.f*(A.E*C+A.N*S-X0)/W,310.f+1040.f*(A.E*S-A.N*C+Y0)/W)*Scale;
            };
            auto Bank=[&](const auto& Path){
                TArray<FVector2f> Points;Points.Reserve(UE_ARRAY_COUNT(Path));
                for(auto A:Path)Points.Add(Project(A));
                FSlateDrawElement::MakeLines(Out,Z+1,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Mint,true,1.6f*Scale);
            };
            Bank(Bank0);Bank(Bank1);
            const double Clock=FPlatformTime::Seconds()-Started;
            for(int J=0;J<int(UE_ARRAY_COUNT(Crossings));J++)
            {
                const FVector2f A=Project(Crossings[J].A),B=Project(Crossings[J].B);
                const FVector2f U=(B-A).GetSafeNormal(),N(-U.Y,U.X);
                const auto Tone=FMath::Lerp(Cream,Honey,float(.5+.5*FMath::Cos(Clock*2.75-J*1.257)));
                auto Stroke=[&](FVector2f D,FVector2f E){
                    FSlateDrawElement::MakeLines(Out,Z+2,G.ToPaintGeometry(),TArray<FVector2f>{D,E},ESlateDrawEffect::None,Tone,true,1.25f*Scale);
                };
                const FVector2f L=A-U*4.f*Scale,R=B+U*4.f*Scale;
                for(float K:{-1.f,1.f})Stroke(L+N*(K*1.38f*Scale),R+N*(K*1.38f*Scale));
                for(const auto& P:{L,R})Stroke(P-N*(3.1f*Scale),P+N*(3.1f*Scale));
            }
            if(Brand)FSlateDrawElement::MakeBox(Out,Z+3,Region(283,316,428.736f,96.096f),Brand.Get(),ESlateDrawEffect::None,Cream);
            else Label(283,316,64,TEXT("雾岸伦敦"),Cream);
            Label(287,435,12,TEXT("L O N D O N    I N    T H E    M I S T"),Honey);
            FSlateDrawElement::MakeBox(Out,Z+3,Region(52,896,1496,1.2),Paper,ESlateDrawEffect::None,Ink(66,98,108));
            FSlateDrawElement::MakeBox(Out,Z+3,Region(53,930,10,10),Paper,ESlateDrawEffect::None,Honey);
            Label(78,920,14,TEXT("正在准备城市"),Cream);
            Label(1340,923,10,TEXT("© OpenStreetMap contributors"),Mint);
            if(Inspect&&++Capture().Pass==4&&Out.GetRenderWindow())
            {
                auto& Image=Capture();
                Image.Extent=FIntPoint(FMath::RoundToInt(Size.X),FMath::RoundToInt(Size.Y));
                FSlateApplication::Get().GetRenderer()->PrepareToTakeScreenshot(FIntRect(FIntPoint::ZeroValue,Image.Extent),&Image.RGBA,Out.GetRenderWindow());
            }
            return Z+4;
        }
    private:
        const FSlateBrush* Paper=nullptr;
        TSharedPtr<FSlateDynamicImageBrush> Brand;
        double Started=0.;
        bool Inspect=false;
    };
    static FDelayedAutoRegisterHelper AtLaunch(EDelayedRegisterRunPhase::ObjectSystemReady,[](){
        if(!FSlateApplication::IsInitialized()||!FSlateApplication::Get().GetRenderer()||!IsMoviePlayerEnabled()
            ||FParse::Param(FCommandLine::Get(),TEXT("THSkipCover100")))return;
        auto* Player=GetMoviePlayer();
        if(!Player||Player->IsMovieCurrentlyPlaying())return;
        FLoadingScreenAttributes A;
        A.bAutoCompleteWhenLoadingCompletes=true;
        A.bWaitForManualStop=false;
        A.MinimumLoadingScreenDisplayTime=-1.f;
        A.WidgetLoadingScreen=SNew(SFirstCrossing);
        Player->SetupLoadingScreen(A);
        if(FParse::Param(FCommandLine::Get(),TEXT("THCold100"))&&FParse::Param(FCommandLine::Get(),TEXT("THProfileQA96"))
            &&FParse::Param(FCommandLine::Get(),TEXT("SurveyTest")))
        {
            Player->OnMoviePlaybackFinished().AddLambda([](){
                auto& Test=Capture();
                auto Dest=FPaths::ProjectSavedDir();
                if(!Dest.Contains(TEXT("ProfileQA_")))return;
                if(Test.RGBA.Num()>0&&Test.RGBA.Num()==Test.Extent.X*Test.Extent.Y)
                    FFileHelper::CreateBitmap(*(Dest/TEXT("Departure100.bmp")),Test.Extent.X,Test.Extent.Y,Test.RGBA.GetData());
                FFileHelper::SaveStringToFile(FString::Printf(TEXT("paint=%d size=%dx%d readback=%d"),Test.Pass,Test.Extent.X,Test.Extent.Y,Test.RGBA.Num()),*(Dest/TEXT("Departure100.txt")));
                Test.RGBA.Empty();
            });
        }
    });
}
#endif
