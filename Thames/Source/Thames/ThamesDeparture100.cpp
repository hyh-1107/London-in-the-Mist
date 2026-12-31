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
#include "ThamesQuay105.h"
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

            TArray<uint8> Raw;
            if(ThamesCut100::Typeset(Raw))
                Brand=FSlateDynamicImageBrush::CreateWithImageData(FName(TEXT("Thames.Departure100")),
                    FVector2f(ThamesCut100::Width,ThamesCut100::Height),Raw);
            Raw.Reset();
            if(ThamesQuay105::Read(Raw))
                Scene=FSlateDynamicImageBrush::CreateWithImageData(FName(TEXT("Thames.Quay105")),
                    FVector2f(ThamesQuay105::W,ThamesQuay105::H),Raw);
            Paper=FCoreStyle::Get().GetBrush("WhiteBrush");
            Inspect=FParse::Param(FCommandLine::Get(),TEXT("SurveyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("THCold100"))
                    &&FParse::Param(FCommandLine::Get(),TEXT("THProfileQA96"));
        }
        virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(960,540);}
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                              int32 Z,const FWidgetStyle&,bool)const override
        {
            using namespace ThamesQuay105;
            const FVector2f Size=G.GetLocalSize();
            if(Size.X<64||Size.Y<64)return Z;
            const float Scale=FMath::Min(Size.X/1600.f,Size.Y/1000.f);
            const FVector2f O=Size*.5f-FVector2f(800,500)*Scale;
            auto Region=[&](float X,float Y,float Width,float Height){
                return G.ToPaintGeometry(FVector2f(Width,Height)*Scale,FSlateLayoutTransform(O+FVector2f(X,Y)*Scale));
            };
            auto Ink=[](int R,int Green,int B){return FLinearColor::FromSRGBColor(FColor(R,Green,B));};
            const auto Cream=Ink(255,248,233),Honey=Ink(244,199,140);
            FSlateDrawElement::MakeBox(Out,Z,G.ToPaintGeometry(),Paper,ESlateDrawEffect::None,Ink(26,23,21));
            if(Scene){
                const float Zoom=FMath::Max(Size.X/1600.f,Size.Y/1000.f)/Scale;
                FSlateDrawElement::MakeBox(Out,Z,Region((1.f-Zoom)*800.f,(1.f-Zoom)*500.f,1600.f*Zoom,1000.f*Zoom),
                    Scene.Get(),ESlateDrawEffect::None,FLinearColor::White);
            }
            auto Label=[&](float X,float Y,float Pt,const TCHAR* Text,FLinearColor Hue){
                const auto Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::Max(9,FMath::RoundToInt(Pt*Scale)));
                FSlateDrawElement::MakeText(Out,Z+4,Region(X,Y,790,78),FString(Text),Font,ESlateDrawEffect::None,Hue);
            };
            auto Stroke=[&](FVector2f A,FVector2f B,float Width,uint32 Hue){
                const auto Tint=Ink((Hue>>16)&255,(Hue>>8)&255,Hue&255);
                FSlateDrawElement::MakeLines(Out,Z+1,G.ToPaintGeometry(),TArray<FVector2f>{O+A*Scale,O+B*Scale},
                    ESlateDrawEffect::None,Tint,true,Width*Scale);
            };
            if(Brand)FSlateDrawElement::MakeBox(Out,Z+3,Region(L,TitleY,464.f*Mark,104.f*Mark),Brand.Get(),ESlateDrawEffect::None,Cream);
            else Label(L,TitleY,64,TEXT("雾岸伦敦"),Cream);
            Stroke({L+6,NoteY},{L+56,NoteY},1.75f,Brass);
            Label(L+73,NoteY-12,14,TEXT("L O N D O N    I N    T H E    M I S T"),Honey);
            Dial(L+20,Base,FPlatformTime::Seconds(),Stroke);
            Label(L+58,Base-16,17,TEXT("正在准备城市"),Cream);
            Label(1202,Base-12,12,TEXT("W E S T M I N S T E R    /    L O N D O N"),Honey);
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
        TSharedPtr<FSlateDynamicImageBrush> Brand,Scene;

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
