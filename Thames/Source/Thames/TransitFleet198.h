#pragma once
#include "CoreMinimal.h"
#include "ThamesCycle.h"
#ifndef TRANSIT198_HAS_RIG
#include "Gait183.h"
#include "Optic198.h"
#include "Travel198.h"
#endif
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

// Owned by the local walker. Only the host steers and drives. Keep independent
// display instances for the real shadow and the owner's first-person layer.
// The actor owns all transient components. Neither layer owns collision.
struct FTransitFleet198
{
    FThamesCycle Street,Local;
    bool bBound=false;
    TWeakObjectPtr<UProceduralMeshComponent> Stem[2];
    static constexpr double TrikePost=20.;
    // Adult fit on the small trike. Extend only the exposed telescopic tube.
    // Work on these two transient draw instances once, never on B or a source
    // asset. The crown, fork, axle, wheelbase and handling remain untouched.
    void AdjustStem(FThamesCycle& B,bool Near){
        if(B.Drive.model99!=4)return;
        auto* Fork=B.Build99[1].Get();
        if(!Fork||Stem[Near].Get()==Fork)return;
        const auto* Source=Fork->GetProcMeshSection(0);
        if(!Source)return;
        FProcMeshSection Copy=*Source;
        Copy.SectionLocalBox.Init();
        const double Base=B.Axis102().Z;
        for(auto& V:Copy.ProcVertexBuffer){
            V.Position.Z+=TrikePost*FMath::SmoothStep(Base+1.6,Base+9.35,V.Position.Z);
            Copy.SectionLocalBox+=V.Position;
        }
        Fork->SetProcMeshSection(0,Copy);
        Stem[Near]=Fork;
    }
    static FChassis198 Dimensions(const FThamesCycle& B){
        FChassis198 Kit;Kit.bExternal=true;
        Kit.Scale=B.Scale102();Kit.Pivot=B.Axis102();Kit.Crank=B.Crank102();
        Kit.Rise=B.Size102().SeatRise;
        if(B.Drive.model99>=4){
            const double Post=B.Drive.model99==4?TrikePost:0.;
            Kit.ClampPoint=Kit.Scale*FVector(0.,34.,105.8+Post);
            Kit.GripA=FVector(19.,34.,105.8+Kit.Rise+Post);
            Kit.GripB=FVector(30.,34.,105.8+Kit.Rise+Post);
        }else if(B.Drive.model99!=0){
            Kit.ClampPoint=Kit.Scale*FVector(0.,44.,104.);
            Kit.GripA=FVector(19.,39.,105.);
            Kit.GripB=FVector(30.,31.,105.8);
        }
        return Kit;
    }
    void Hide(bool Drop=false){
        Street.Hide(Drop);Local.Hide(Drop);
        if(Drop)bBound=false;
    }
    bool Bind(const FThamesCycle& B,FDrive198& In){
        if(In.bOnBike||In.bParked){
            if(!B.Ready())return false;
            for(auto* Frame:{&Street,&Local}){
                for(int i=0;i<6;++i)Frame->Assets[i]=B.Assets[i];
                Frame->Drive.model99=B.Drive.model99;
                Frame->Livery102=B.Livery102;Frame->FoilTime99=B.FoilTime99;
                Frame->bBrake=B.bBrake;
            }
            bBound=true;
        }
        if(bBound)In.Kit=Dimensions(Street);
        return true;
    }
    void Place(FThamesCycle& B,AWalkStudy183& Actor,const FTransform& Pose,bool First,bool Near){
        B.Heading=90.;B.Active=true;
        B.Steer=Actor.MotionDriver->ForkDegrees();
        B.CrankAngle=Actor.Current[4]*UE_TWO_PI;B.Wheel=Actor.Current[5];
        B.Draw(&Actor,Pose.GetLocation(),true,true);
        AdjustStem(B,Near);
        const auto Type=(!First?EFirstPersonPrimitiveType::None:(Near?EFirstPersonPrimitiveType::FirstPerson:EFirstPersonPrimitiveType::WorldSpaceRepresentation));
        auto Rebase=[&](UPrimitiveComponent* P){
            if(!P||!P->IsVisible())return;
            const FTransform& A=P->GetComponentTransform();
            const FVector Delta=A.GetLocation()-Pose.GetLocation();
            const FQuat R=(Pose.GetRotation()*A.GetRotation()).GetNormalized();
            P->SetWorldLocationAndRotation(Pose.TransformPosition(Delta),R);
            P->SetFirstPersonPrimitiveType(Type);
            if(Near&&!P->bOnlyOwnerSee){
                P->SetOnlyOwnerSee(true);P->SetBoundsScale(2.0f);P->SetCastShadow(false);
            }
        };
        for(auto& P:B.Parts)Rebase(P.Get());
        for(auto& P:B.Build99)Rebase(P.Get());
    }
    bool Draw(AWalkStudy183& A){
        if(!bBound||!A.bShowBike){Hide();return !A.bShowBike;}
        if(!Street.Ready()||!Local.Ready())return false;
        const bool First=A.Sight->IsFirstPerson()&&A.Sight->NearRoot&&
            (A.Current[21]>=362.f||A.Current[19]>.0001f||A.Current[22]>.0001f||A.Current[23]>.0001f);
        const FTransform& Pose=A.MotionDriver->VehicleLocal();
        Place(Street,A,Pose*A.GetActorTransform(),First,false);
        if(First){
            FTransform Root=A.Sight->NearRoot->GetComponentTransform();
            if(A.Current[21]<409.f){
                const double Q=FMath::Clamp((A.Current[21]-362.)/47.,0.,1.);
                FTransform LocalFrame;
                LocalFrame.Blend(A.GetActorTransform(),Root,Q*Q*Q*(10.+Q*(6.*Q-15.)));
                Root=LocalFrame;
            }
            Place(Local,A,Pose*Root,true,true);
        }else Local.Hide();
        return true;
    }
};
