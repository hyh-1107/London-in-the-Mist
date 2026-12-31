#include "ThamesLife.h"
#include "ThamesOptions.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "HAL/IConsoleManager.h"
#include "ThamesFilmArea.inl"
#include "ThamesGreenArea.inl"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstanceDynamic.h"
namespace ThamesGreenArea
{
    static TAutoConsoleVariable<float> Mix(TEXT("th.Riverside"),1.f,TEXT("Daylight and overcast profile inside the green walk area."));
}

namespace ThamesFilmArea
{
    static TAutoConsoleVariable<float> Weight(TEXT("th.FirstLight"),1.f,
        TEXT("Mix local diffuse fill on streets in the first edition (0-1)."));
}
bool FThamesLife::GreenTraffic(const FVector& Position) const
{
    return ThamesGreenArea::Read(Position)>.44f;
}
void FThamesLife::FirstLight(const FVector& Camera)
{
    if (!MPC.IsValid() || !Settings) return;
    const int32 SkyNumber=Settings->Weather;
    // Suppression of indirect light by the court map is too strong under
    // the arcade in the non-Lumen renderer. Keep the river and night intact.
    const bool Blue=SkyNumber==4 || SkyNumber==5;
    const float Factor=Settings->Quality?(Blue?0.f:.27f):(Blue?.16f:1.f);
    const float W=ThamesFilmArea::Read(Camera)*Factor*FMath::Clamp(ThamesFilmArea::Weight.GetValueOnGameThread(),0.f,1.f);
    // City 94. Continuous metered falloff around the tall residential canyon and
    // the covered station. Use this same value for both the cached and the live grade.
    // No extra capture, local light or per-object work. Fade fully when flying above it.
    static const bool bLegacy=FParse::Param(FCommandLine::Get(),TEXT("TH90Light"));
    const double Span=FMath::Max(FMath::Abs(Camera.X+220200.)/44200.,FMath::Abs(Camera.Y+18300.)/33000.);
    const float South=bLegacy?0.f:float((1.-FMath::SmoothStep(.59,1.,Span))*
        (1.-FMath::SmoothStep(1850.,5560.,Camera.Z))*FMath::SmoothStep(110.,417.,Camera.Z));
    const float Local=South*(Blue?.61f:SkyNumber==3?.49f:.79f);
    const float G=FMath::Max(Local,ThamesGreenArea::Read(Camera))*FMath::Clamp(ThamesGreenArea::Mix.GetValueOnGameThread(),0.f,1.f);
    if ((W==LastLightArea || (W>0.f && FMath::Abs(W-LastLightArea)<.005f)) &&
        (G==LastWaterfront || (G>0.f && FMath::Abs(G-LastWaterfront)<.003f))) return;
    LastWaterfront=G;
    LastLightArea=W;
    FLinearColor Pigment=FirstPigment;
    FLinearColor Response=FirstResponse;
    Pigment.B*=1.f-.316f*W;
    Response.B*=1.f-.109f*W;
    // Wet stone and soffits are doubly darkened by the ambient map and actual GI.
    // Fade local fill in survey metres and always restore the full original parameters at zero.
    const bool Overcast=SkyNumber==1;
    const float ExposureStops=SkyNumber==6?.104f:Blue?.094f:Overcast?.315f:.202f;
    Pigment.B*=1.f-G*(Blue?.077f:Settings->Quality?.158f:.105f);
    Response.B*=1.f-G*(Blue?.046f:.113f);
    Response.G*=FMath::Exp2(-ExposureStops*.72f*G);
    if(Grade.IsValid())
    {
        auto& PP=Grade->Settings;
        PP.AutoExposureBias=BaseExposure+G*ExposureStops;
        PP.FilmToe=(Blue?.493f:.529f)-G*(Blue?.013f:.047f);
        PP.ColorSaturation=FVector4(1.f,1.f,1.f,(Blue?.82f:.954f)+G*(Blue?.033f:.052f));
    }
    if(Sky.IsValid())Sky->SetScalarParameterValue(TEXT("GreenOvercast"),G);
    MPC->SetVectorParameterValue(TEXT("Pigment"),Pigment);
    MPC->SetVectorParameterValue(TEXT("Response"),Response);
    if(Dome.IsValid())Dome->GetLightComponent()->SetIntensity(FirstDome*(1.f+.084f*W+G*(Blue?.034f:Overcast?.174f:SkyNumber==6?.034f:.11f)));
}
