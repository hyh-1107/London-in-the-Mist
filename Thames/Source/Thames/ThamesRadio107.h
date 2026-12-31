#pragma once
#include "CoreMinimal.h"
#include "Math/RandomStream.h"

namespace ThamesRadio107
{
    constexpr int32 Count=8;
    inline const TCHAR* Title(int32 Id){
        static const TCHAR* Songs[Count]={TEXT("失重一秒"),TEXT("日落不打烊"),TEXT("凌晨两点十七"),
            TEXT("坏天气俱乐部"),TEXT("别等我"),TEXT("尽头是海"),TEXT("潜流"),TEXT("借我一支舞")};
        return Songs[FMath::Clamp(Id,0,Count-1)];
    }
    inline const TCHAR* Sleeve(int32 Id){
        static const TCHAR* Styles[Count]={TEXT("DRUM & BASS"),TEXT("DISCO HOUSE"),TEXT("UK GARAGE"),
            TEXT("BIG BEAT"),TEXT("INDIE ROCK"),TEXT("LIQUID D&B"),TEXT("MELODIC TECHNO"),TEXT("LIVE FUNK")};
        return Styles[FMath::Clamp(Id,0,Count-1)];
    }
    inline int32 Duration(int32 Id){
        static constexpr int32 Length[Count]={152,147,156,155,154,168,145,146};
        return Length[FMath::Clamp(Id,0,Count-1)];
    }
    struct FOrder
    {
        uint8 Tracks[Count]={0,1,2,3,4,5,6,7};
        int32 Start=-1;
        int32 Step(int32 Playing,int32 Move)const{
            for(int32 J=0;J<Count;++J)if(Tracks[J]==Playing)return Tracks[(J+Move+Count)%Count];
            return Tracks[0];
        }
        int32 Shuffle(int32 Previous=-1){
            // A private stream leaves the simulation, ghost and opponent seeds intact.
            FRandomStream Source(int32(FGuid::NewGuid().A));
            for(int32 J=Count-1;J>0;--J)Swap(Tracks[J],Tracks[Source.RandRange(0,J)]);
            if(Tracks[0]==Start||Tracks[0]==Previous){
                int32 Indices[Count],N=0;
                for(int32 J=1;J<Count;++J)if(Tracks[J]!=Start&&Tracks[J]!=Previous)Indices[N++]=J;
                Swap(Tracks[0],Tracks[Indices[Source.RandHelper(N)]]);
            }
            return Start=Tracks[0];
        }
    };
    struct FPocket
    {
        FOrder Order;
        int32 Chosen=0,Heard=-1,Revision=0;
        float Position=0.f;
        bool bOpen=false,bPlay=false,bShuffle=false,bFailed=false;
        void Pick(int32 Song){
            Chosen=FMath::Clamp(Song,0,Count-1);Heard=-1;Position=0.f;
            bFailed=false;bOpen=bPlay=true;++Revision;
        }
        void Enter(){
            if(!bOpen||bFailed)Pick(Chosen);
            else bPlay=true;
        }
        void Skip(int32 Sign){Pick(Order.Step(Chosen,Sign));}
        void Randomize(){
            bShuffle=!bShuffle;
            if(bShuffle)Order.Shuffle(Chosen);else Order=FOrder{};
            Pick(Order.Step(Chosen,1));
        }
    };
}
