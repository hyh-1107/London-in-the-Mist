// Real occlusion below lanterns, without rendering six shadow views per bulb.
#include "ThamesLife.h"
#include "ThamesOptions.h"
#include "ThamesDistrict.h"
#include "Components/LocalLightComponent.h"
#include "Components/SpotLightComponent.h"

void FThamesLife::ResetPools105()
{
    for(auto& Pool:Pools105)
    {
        if(auto* Cone=Pool.Cone.Get())Cone->DestroyComponent();
        Pool=FPool105{};
    }
    PoolPick105=PoolClock105=-1.;
}

void FThamesLife::StepPools105(const FVector& Eye)
{
    const float Dt=PoolClock105<0?.016f:float(FMath::Clamp(Elapsed-PoolClock105,0.,.08));
    PoolClock105=Elapsed;
    if(PoolPick105<=Elapsed)
    {
        PoolPick105=Elapsed+.154;
        // Rank the *live* fixtures only. Switching requires a clear lead and a
        // retiring cone must finish fading before the slot can move elsewhere.
        struct FCandidate { int32 Key; float Score,Weight; };
        TArray<FCandidate,TInlineAllocator<12>> Near;
        const FVector Centre=bVisitor&&FVector::DistSquared(Visitor,Eye)<1.e6?Visitor:Eye;
        for(int32 Key:ActiveLights)
        {
            const FPractical& L=Lamps[Key];
            if(!L.bStreet||L.Track>=0||!L.Light.IsValid()||L.Target<1.f)continue;
            const FVector Delta=L.Base.GetTranslation()-Centre;
            if(Delta.Z<12.||Delta.Z>1280.||Delta.SizeSquared2D()>FMath::Square(1870.))continue;
            float Score=float(Delta.SizeSquared2D()+.15*Delta.Z*Delta.Z);
            for(const auto& Pool:Pools105)if(Pool.Lamp==Key&&Pool.Target>0)Score*=.68f;
            const float Mix=1.f-FMath::SmoothStep(910.f,1870.f,float(Delta.Size2D()));
            Near.Add({Key,Score,Mix});
        }
        Near.Sort([](const FCandidate& A,const FCandidate& B){return A.Score<B.Score;});
        const int32 Budget=Settings->Visual105().Pool();
        const int32 Limit=FMath::Min(Near.Num(),Budget);
        for(auto& Pool:Pools105)Pool.Target=0;
        for(int i=0;i<Limit;++i)
        {
            const auto& N=Near[i];
            FPool105* Use=nullptr;
            for(int j=0;j<Budget;++j)
            {
                if(Pools105[j].Lamp==N.Key){Use=&Pools105[j];break;}
                if(!Use&&Pools105[j].Lamp==INDEX_NONE)Use=&Pools105[j];
            }
            if(!Use)continue;
            Use->Target=N.Weight;
            if(Use->Lamp==N.Key)continue;
            Use->Lamp=N.Key;Use->Flux=-1.f;
            auto& L=Lamps[N.Key];
            USpotLightComponent* Cone=Use->Cone.Get();
            if(!Cone)
            {
                Cone=NewObject<USpotLightComponent>(Host.Get(),NAME_None,RF_Transient);
                Cone->SetMobility(EComponentMobility::Movable);
                Cone->SetIntensityUnits(ELightUnits::Lumens);
                Cone->SetIntensity(0);
                Cone->SetSourceRadius(9.f);
                Cone->SetOuterConeAngle(74.f);
                Cone->SetInnerConeAngle(55.f);
                Cone->SetCastShadows(true);
                Cone->SetSpecularScale(.48f);
                Cone->SetAffectTranslucentLighting(false);
                Cone->SetVolumetricScatteringIntensity(0.f);
                Cone->SetupAttachment(Host->GetRootComponent());
                Use->Cone=Cone;
            }
            // Leave the point's omnidirectional glint inside the housing.
            // Place the downlight under the shade and off its opaque central
            // spindle. The displacement is fixed in world space, never eye-led.
            const FVector P=L.Base.GetTranslation();
            const bool Globe=L.Radius>32.f;
            const FVector Aperture=P+(Globe?FVector(21.,12.,-57.):FVector(8.,6.,-21.));
            Cone->SetWorldLocationAndRotation(Aperture,FRotator(-90,0,0));
            Cone->SetAttenuationRadius(Globe?1380.f:1690.f);
            Cone->SetLightColor(L.Colour,false);
            if(!Cone->IsRegistered())Cone->RegisterComponent();
            Cone->SetVisibility(true);
        }
    }
    for(auto& Slot:Pools105)
    {
        if(Slot.Lamp==INDEX_NONE)continue;
        auto& L=Lamps[Slot.Lamp];
        auto* Cone=Slot.Cone.Get();
        auto* Fill=L.Light.Get();
        if(!Fill||!Cone)
        {
            if(Cone)Cone->SetVisibility(false);
            Slot.Lamp=INDEX_NONE;Slot.Target=Slot.Weight=0.f;
            continue;
        }
        const float Weight=FMath::FInterpConstantTo(Slot.Weight,Slot.Target,Dt,3.6f);
        const bool Changed=Slot.Weight!=Weight;
        Slot.Weight=Weight;
        const float Blend=FMath::SmoothStep(0.f,1.f,Weight);
        const float Age=float(Elapsed)-L.Start;
        const float Flux=L.Target*(L.Start<0?1.f:.025f+.975f*FMath::SmoothStep(0.f,.37f,Age));
        if(Changed||Slot.Flux!=Flux)
        {
            Slot.Flux=Flux;
            // A 74-degree spot subtends 36% of the point light's solid angle.
            // Trade fill for the pool rather than stacking two full bulbs.
            Fill->SetIntensity(Flux*(1.f-.69f*Blend));
            Cone->SetIntensity(Flux*.355f*Blend);
        }
        if(Weight<=0.f&&Slot.Target<=0.f)
        {
            Cone->SetVisibility(false);
            Slot.Lamp=INDEX_NONE;
        }
    }
}
