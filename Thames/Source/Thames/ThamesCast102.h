#pragma once
#include "CoreMinimal.h"
#include "ThamesSitter102.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class AActor;
struct FStreamableHandle;

// One evaluation, one 99-joint leader. Garments only read its pose. First
// person uses the original hands and the exact two sleeve cuts in isolation.
struct FThamesCast102
{
    enum Piece : int { Portrait, Brows, Locks, Jacket, Inset, Trouser, Shoe, Case, Scarf, Mitt, Brolly, Count };
    TWeakObjectPtr<UPoseableMeshComponent> Parts[Count];
    TWeakObjectPtr<UMaterialInstanceDynamic> Dyes[Count][3];
    FString Current[Count];
    FThamesSitter102 Last,Requested;
    bool bIssued=false,bFitted=false,bView=false,bForEye=false,bShown=false,bStreet=false,bLit=false;
    uint32 MeshKey=0;
    double LastBlink=0.;
    float LastLid=-1.f;
    FName FaceId;
    FLinearColor Tint=FLinearColor::White;
    TSharedPtr<FStreamableHandle> Hold,Pending;
    UPoseableMeshComponent* Leader()const{return Parts[0].Get();}
    bool Ready()const{return bFitted&&Leader()!=nullptr;}
    void Queue(const FThamesSitter102& Person,bool Eye=false);
    bool Fit(AActor* Owner,const FThamesSitter102& Person,bool Eye=false,bool Rival=false);
    void Dye();
    void Expression(float Lid,float Joy,float Mouth,float Brow,bool Force=false);
    void Show(bool On);
    void Release();
    void Shade(bool Studio);
    void ProjectedDetail102(float EyeDistance);
    void FinishPose();
    int Triangles()const;
    bool WardrobeMatches()const;
};
