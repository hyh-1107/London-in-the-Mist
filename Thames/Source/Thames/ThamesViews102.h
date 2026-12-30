#pragma once
#include "CoreMinimal.h"

namespace ThamesViews102
{
    // Distance behind, target height, shoulder, rise, FOV and FOV gain.
    struct Lens { const TCHAR* Name; double Boom,Target,Side,Rise;float Fov,Gain; };
    static constexpr Lens Bike[]={
        {TEXT("巡航跟随"),392.,116.,0.,29.,75.f,5.2f},
        {TEXT("低位追车"),292.,97.,0.,9.,74.f,5.f},
        {TEXT("宽幅远景"),535.,130.,0.,78.,78.f,4.1f},
        {TEXT("右肩近景"),251.,131.,62.,21.,71.f,4.3f}
    };
    static constexpr Lens Air[]={
        {TEXT("随行"),353.,123.,49.,17.,73.f,0.f},
        {TEXT("近肩"),246.,134.,75.,22.,70.f,0.f},
        {TEXT("全景"),612.,118.,0.,58.,83.f,0.f}
    };
    struct Flight {const TCHAR* Name; double Glide,Boost,Trim;};
    static constexpr Flight Pace[]={
        {TEXT("慢游"),275.,1060.,59.},
        {TEXT("标准"),711.,2730.,97.},
        {TEXT("疾行"),1350.,3510.,128.},
        {TEXT("远航"),2370.,4390.,194.}
    };
}
