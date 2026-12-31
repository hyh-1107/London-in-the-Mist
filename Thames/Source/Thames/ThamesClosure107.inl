// Parked cars are baked into Street cells, outside the dynamic traffic pool.
// Close only the listed positions, including paired glazing and saloon bodies.
// The owner drops this state when a cell unloads. Nothing is written to disk.
void AThamesDistrict::CourseClear107(uint8 Mask107)
{
    if(!Mask107){
        if(!Parked107.Num())return;
        int32 Restored=0;
        for(auto& P:Parked107){
            auto* Unit=P.Unit.Get();
            if(!Unit)continue;
            if(P.Instance==INDEX_NONE){
                Unit->SetHiddenInGame(P.Hidden,false);
                if(Unit->GetCollisionEnabled()!=P.Collision)Unit->SetCollisionEnabled(P.Collision);
                ++Restored;
            }else if(auto* Group=Cast<UInstancedStaticMeshComponent>(Unit)){
                if(Group->UpdateInstanceTransform(P.Instance,P.Pose,false,true,true))++Restored;
            }
        }
        THAMES_EVENT96(Display,TEXT("R107 street restore=%d saved=%d cell=%s"),Restored,Parked107.Num(),*SurveyId.ToString());
        Parked107.Reset();
        return;
    }
    if(Parked107.Num()||Layer!=TEXT("Street"))return;
    struct FSite107 {FVector Anchor; uint8 Routes;};
    static const TMap<FName,TArray<FSite107>> Map={
#include "ThamesParking107.inl"
    };
    TInlineComponentArray<UStaticMeshComponent*> Units(this);
    for(auto* Unit:Units){
        if(!IsValid(Unit)||!Unit->GetStaticMesh())continue;
        const auto* Locations=Map.Find(Unit->GetStaticMesh()->GetFName());
        if(!Locations)continue;
        auto* Group=Cast<UInstancedStaticMeshComponent>(Unit);
        const int32 Count=Group?Group->GetInstanceCount():1;
        TArray<int32,TInlineAllocator<8>> Found;
        for(int32 I=0;I<Count;++I){
            FTransform At=Unit->GetComponentTransform();
            if(Group&&!Group->GetInstanceTransform(I,At,true))continue;
            if(Locations->ContainsByPredicate([&](const FSite107& L){return (L.Routes&Mask107)&&L.Anchor.Equals(At.GetLocation(),2.);}))
                Found.Add(I);
        }
        if(!Found.Num())continue;
        int32 Cleared=0;
        if(Count==Found.Num()){
            auto& P=Parked107.AddDefaulted_GetRef();
            P.Unit=Unit;P.Collision=Unit->GetCollisionEnabled();P.Hidden=Unit->bHiddenInGame;
            if(P.Collision!=ECollisionEnabled::NoCollision)Unit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Unit->SetHiddenInGame(true,false);
            Cleared=Count;
        }else if(Group){
            // Never hide the entire cluster if another instance belongs to a side street.
            for(int32 I:Found){
                FTransform Original;
                if(!Group->GetInstanceTransform(I,Original,false))continue;
                FTransform Away=Original;
                Away.AddToTranslation(FVector(0.,0.,-4500.));
                if(!Group->UpdateInstanceTransform(I,Away,false,true,true))continue;
                auto& P=Parked107.AddDefaulted_GetRef();
                P.Unit=Unit;P.Instance=I;P.Pose=Original;
                ++Cleared;
            }
        }
        THAMES_EVENT96(Display,TEXT("R107 street closed=%d selected=%d count=%d cell=%s id=%s"),Cleared,Found.Num(),Count,*SurveyId.ToString(),*Unit->GetStaticMesh()->GetName());
    }
}
void AThamesDistrict::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Reason==EEndPlayReason::RemovedFromWorld)CourseClear107(0);
    Parked107.Reset();
    Super::EndPlay(Reason);
}
