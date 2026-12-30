// The pre-survey chimney pass classified the old approach viaduct roof as
// three flat buildings. Keep the real building 39 m away in the same baked
// draw. Both its original UV sets / normals and its exact landing BVH survive.
namespace ThamesRamp104
{
    static void Apply(AThamesDistrict* Area)
    {
        static const FName Coarse(TEXT("Fin_Flues102_Vista_p001_p001_0"));
        static const FName DetailA(TEXT("Fin_Flues102_Detail_p006_p004_0"));
        static const FName DetailB(TEXT("Fin_Flues102_Detail_p006_p005_0"));
        const bool Mixed=Area->SurveyId==Coarse;
        if(!Mixed&&Area->SurveyId!=DetailA&&Area->SurveyId!=DetailB)return;
        const char* Chosen=Mixed?Roof:Area->SurveyId==DetailA?Flue:Outlet;
        const FName Expected(UTF8_TO_TCHAR(Chosen));
        TInlineComponentArray<UStaticMeshComponent*> Parts(Area);
        for(auto* Part:Parts){
            if(!Part->GetStaticMesh()||Part->GetStaticMesh()->GetFName()!=Expected)continue;
            if(Mixed){
                #include "ThamesReturn104.inl"
                UProceduralMeshComponent* Fragment=NewObject<UProceduralMeshComponent>(Area,NAME_None,RF_Transient);
                Fragment->SetMobility(EComponentMobility::Static);
                Fragment->SetupAttachment(Area->GetRootComponent());
                FTransform World104=Part->GetComponentTransform();
                if(auto* Instances=Cast<UInstancedStaticMeshComponent>(Part)){
                    if(Instances->GetInstanceCount()!=1||!Instances->GetInstanceTransform(0,World104,true))return;
                }
                Fragment->SetRelativeTransform(World104.GetRelativeTransform(Area->GetActorTransform()));
                Fragment->SetCastShadow(Part->CastShadow);
                Fragment->SetCullDistance(Part->LDMaxDrawDistance);
                Fragment->SetCanEverAffectNavigation(false);
                TArray<FVector> P,N; TArray<FVector2D> UV0,UV1; TArray<int32> I;
                for(const auto& Corner:Retained104){
                    I.Add(P.Num());P.Emplace(Corner[0],Corner[1],Corner[2]);
                    N.Emplace(Corner[3],Corner[4],Corner[5]);UV0.Emplace(Corner[6],Corner[7]);UV1.Emplace(Corner[8],Corner[9]);
                }
                Fragment->CreateMeshSection(0,P,I,N,UV0,UV1,{},{},{},{},false);
                Fragment->SetMaterial(0,Part->GetMaterial(0));
                Fragment->RegisterComponent();
            }
            Part->SetVisibility(false);
            Part->SetHiddenInGame(true);
            Part->SetCastShadow(false);
            THAMES_EVENT96(Display,TEXT("WATERLOO104 replaced=%s mesh=%s retained=%d"),*Area->SurveyId.ToString(),*Expected.ToString(),Mixed?27:0);
        }
    }
}
