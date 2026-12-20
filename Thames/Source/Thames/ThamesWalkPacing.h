#pragma once
#include "CoreMinimal.h"
#include "Engine/StreamableManager.h"

struct FThamesMeter;

// Owned by the player. Only the game thread touches these handles.
struct FThamesWalkPacing
{
    explicit FThamesWalkPacing(bool Record):bRecord(Record){}
    ~FThamesWalkPacing();
    void Update(const FVector& Lead,const FVector& Heading,double Speed,double Delta,
                bool Walking,const FThamesMeter& Meter);
    void Save(const FString& Folder) const;
private:
    struct FSlot
    {
        TSharedPtr<FStreamableHandle> Handle;
        double Issued=0,KeepUntil=0,Retry=0;
        bool Ready=false;
    };
    struct FEvent
    {
        double Time;
        int32 Index;
        const TCHAR* Action;
    };
    bool bRecord;
    TArray<FSlot> Slots;
    TArray<FEvent> Events;
    int32 Dropped=0,InFlight=INDEX_NONE;
    double NextScan=0,NextIssue=0;
    void Note(double Now,int32 Index,const TCHAR* Action);
    void Release(int32 Index,double Now);
};
