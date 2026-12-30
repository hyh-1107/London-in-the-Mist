#pragma once
#include "CoreMinimal.h"

// Physical hubs and grips in the traveller bind frame (centimetres). The same
// table feeds workshop, first person, IK, rider silhouettes and wheel rotation.
namespace ThamesCycles102
{
    struct FSpec
    {
        const TCHAR* Name;
        const TCHAR* Class;
        const TCHAR* Caption;
        double Back,BackR,Front,FrontR,SeatRise,CrankY,CrankZ;
    };
    inline constexpr FSpec Stock[]={
        {TEXT("经典街车"),TEXT("CITY    /    通勤"),TEXT("低跨车架和宽车把，沿河慢骑很轻松。"),-47,34,62,34,0,5,30.5},
        {TEXT("河堤 GX"),TEXT("GRAVEL    /    砾石"),TEXT("轻快起步，在窄街里连续换向。"),-47,34,62,34,0,5,30.5},
        {TEXT("赤隼 R"),TEXT("ROAD    /    公路"),TEXT("兼顾提速与转弯，适合穿越两岸。"),-47,34,62,34,0,5,30.5},
        {TEXT("潮汐 TT"),TEXT("TIME TRIAL    /    计时"),TEXT("高速巡航出色，进急弯前提早减速。"),-47,34,62,34,0,5,30.5},
        {TEXT("豆丁三轮"),TEXT("TRIKE    /    宝宝脚踏车"),TEXT("双后轮、小车斗和车铃。起跑特别猛。"),-38,15,49,22,-23,8,25.5},
        {TEXT("口袋快线"),TEXT("MINI    /    折叠"),TEXT("小轮快转，带锁扣的折叠车架擅长穿街。"),-41,22,57,22,-4,5,30.5},
        {TEXT("邮差一号"),TEXT("CARRIER    /    货运"),TEXT("满载邮包，转向沉稳，适合看风景。"),-54,34,65,27,0,5,30.5},
        {TEXT("一便士"),TEXT("HIGH WHEEL    /    复古"),TEXT("高低轮配后驱，抬高坐姿俯看河岸。"),-47,18,61,54,9,-3,34}
    };
    inline constexpr int Count=UE_ARRAY_COUNT(Stock);
    inline const FSpec& Item(int I){return Stock[FMath::Clamp(I,0,Count-1)];}
}
