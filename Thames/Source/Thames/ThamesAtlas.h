#pragma once
#include "CoreMinimal.h"

struct FThamesPlace
{
    const TCHAR* Title;
    const TCHAR* English;
    int Path;
    double Metres;
    float Yaw;
    float Pitch;
};
namespace ThamesPlan
{
    // These mark safe places to stand. No guide is started on arrival.
    inline constexpr FThamesPlace Stops[]={
        {TEXT("金禧步行桥"),TEXT("Golden Jubilee Bridge"),14,0,193.786f,2.4f},
        {TEXT("皇家节日音乐厅"),TEXT("Royal Festival Hall"),2,959,51.f,8.f},
        {TEXT("伦敦眼"),TEXT("London Eye"),1,112,-8.f,31.f},
        {TEXT("郡政厅河岸"),TEXT("County Hall"),1,195.5,144.f,13.0f},
        {TEXT("威斯敏斯特桥"),TEXT("Westminster Bridge"),1,427,-98.f,2.9f},
        {TEXT("大本钟与议会"),TEXT("Elizabeth Tower"),1,516,-117.f,18.5f},
        {TEXT("威斯敏斯特教堂"),TEXT("Westminster Abbey"),7,63,105.f,13.f},
        {TEXT("议会街"),TEXT("Parliament Street"),11,211,32.f,8.f},
        {TEXT("国王查理街"),TEXT("King Charles Street"),9,85,276.f,3.2f},
        {TEXT("骑兵卫队阅兵场"),TEXT("Horse Guards Parade"),8,212,92.f,4.6f},
        {TEXT("泰特舍尔城堡号"),TEXT("Tattershall Castle"),12,35,70.f,4.2f},
        {TEXT("泰伯恩亲水平台"),TEXT("Tyburn Quay"),13,36,153.f,1.f}
    };
    inline constexpr int Count=UE_ARRAY_COUNT(Stops);
    // The square western sheet shares the original pan/zoom space. Keep its
    // metric scale isotropic and centre it within the same paper bounds.
    inline constexpr double WestSize=810.,WestScale=WestSize/3200.;
    inline FVector2D Screen(const FVector& P,bool West=false)
    {
        if(West)return FVector2D(45.+(P.Y*.01+5300.)*WestScale,(1600.-P.X*.01)*WestScale);
        return FVector2D((P.Y*.01+700.)*.75,(446.-P.X*.01)*.75);
    }
    inline constexpr float Width=1410,Height=859,ArtX=486,ArtY=24,ArtWidth=900,ArtHeight=810;
    inline constexpr float First=145,Step=46;
}
