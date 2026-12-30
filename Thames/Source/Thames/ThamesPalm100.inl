// This prop shares the traffic-safe, already resident trim palette. Its entire
// transform follows the animated hand instead of querying a skeletal socket each tick.
#include "Components/PoseableMeshComponent.h"
void AThamesWalker::Palm100()
{
    using namespace ThamesRaceFrame98;
    auto& R=Life.Rig;
    auto* NewBody=PalmAnchor104();
    USceneComponent* Torso=NewBody?NewBody:static_cast<USceneComponent*>(R.Body.Get());
    const bool Show=Torso&&(NewBody||R.bWasVisible)&&Pocket100.Motion>.042&&!Cycling()&&
        !RidingMetro()&&!Pocket100.Lens()&&!bPendingShot&&(NewBody||Torso->IsVisible());
    if(!Show)
    {
        if(Device100&&Device100->IsVisible())Device100->SetVisibility(false);
        return;
    }
    if(!Device100)
    {
        const auto* M=R.Bike.Assets[0].Get();
        if(!M||!M->GetMaterial(0))return;
        ThamesRaceFrame98::FFrame Mesh(FVector::ZeroVector);
        const FVector Face(0,-1,0);
        auto Rim=[](int i)
        {
            constexpr double Corners=.82;
            const double U=(UE_DOUBLE_PI*.5)*(double(i/5)+.25*(i%5));
            return FVector((i/5==0||i/5==3?2.82:-2.82)+Corners*FMath::Cos(U),0.,
                (i/5<2?6.71:-6.71)+Corners*FMath::Sin(U));
        };
        TArray<FVector> Cornice;
        for(int k=0;k<20;++k)Cornice.Add(Rim(k));
        for(int k=0;k<20;++k)
        {
            const FVector A=Cornice[k],B=Cornice[(k+1)%20];
            Mesh.Quad(A-Face*.36,B-Face*.36,B+Face*.36,A+Face*.36,Black,(A+B).GetSafeNormal());
            for(int Side:{-1,1})
            {
                const FVector Z=Side*Face;
                Mesh.Quad(A+Z*.36,B+Z*.36,B*.957+Z*.412,A*.957+Z*.412,Bright,Z);
            }
        }
        // Smooth, single plane for the screen and back. Rounded caps share their perimeter.
        for(int Side:{-1,1})
        {
            const FVector Z=Side*Face;
            for(int k=0;k<20;k+=2)
                Mesh.Quad(.957*Cornice[k]+Z*.415,.957*Cornice[k+1]+Z*.415,
                    .957*Cornice[(k+2)%20]+Z*.415,Z*.415,Side>0?Black:Rubber,Z);
        }
        const FVector X(1,0,0),Up(0,0,1);
        auto Strip=[&](double a,double b,double c,double d,int Shade,double Width)
        {Mesh.Bar(FVector(a,-.45,b),FVector(c,-.45,d),Up,Width,.039,Shade);};
        Strip(-2.66,5.71,1.04,5.71,Chalk,.36);
        Strip(-2.66,4.94,-.34,4.94,Bronze,.19);
        Strip(-2.76,1.09,-1.31,2.22,Lacquer,.39);
        Strip(-1.31,2.22,.02,1.42,Lacquer,.39);
        Strip(.02,1.42,2.67,3.08,Lacquer,.39);
        for(int k=-1;k<=1;++k)for(int row=0;row<2;++row)
            Strip(k*1.91-.58,-1.35-row*2.,k*1.91+.58,-1.35-row*2.,k==row?Bronze:Bright,1.1);
        Strip(-1.27,-6.43,1.27,-6.43,Chalk,.19);
        Mesh.Bar({3.62,0.,1.82},{3.62,0.,3.22},X,.15,.38,Bronze);
        for(int j=0;j<2;++j)
        {
            const FVector V(-2.38,.43,6.27-1.46*j);
            for(int k=0;k<12;++k)
            {
                auto P=[&](int i){return X*FMath::Cos(i*UE_DOUBLE_PI/6.)+Up*FMath::Sin(i*UE_DOUBLE_PI/6.);};
                Mesh.Quad(V+.63*P(k),V+.63*P(k+1),V+.48*P(k+1)-Face*.12,V+.48*P(k)-Face*.12,Bright,-Face);
                if(!(k%2))Mesh.Quad(V+.48*P(k)-Face*.12,V+.48*P(k+1)-Face*.12,V+.48*P(k+2)-Face*.12,V-Face*.12,Black,-Face);
            }
        }
        auto* Kit=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        Device100=Kit;
        Kit->SetMobility(EComponentMobility::Movable);
        Kit->SetCanEverAffectNavigation(false);Kit->SetGenerateOverlapEvents(false);
        Kit->SetCollisionEnabled(ECollisionEnabled::NoCollision);Kit->SetCastShadow(false);
        Kit->SetupAttachment(Torso);
        Kit->SetRelativeTransform(R.Handset100);Kit->SetMaterial(0,M->GetMaterial(0));
        Kit->CreateMeshSection(0,Mesh.V,Mesh.T,Mesh.N,Mesh.Albedo,Mesh.Dye,Mesh.Still,
            TArray<FVector2D>(),TArray<FColor>(),Mesh.Tangents,false);
        Kit->RegisterComponent();Kit->SetComponentTickEnabled(false);
        PocketState100(TEXT("prop"));
    }
    if(Device100->GetAttachParent()!=Torso)
        Device100->AttachToComponent(Torso,FAttachmentTransformRules::KeepRelativeTransform);
    Device100->SetFirstPersonPrimitiveType(NewBody&&Resident198&&!Follow96()?EFirstPersonPrimitiveType::FirstPerson:EFirstPersonPrimitiveType::None);
    Device100->SetRelativeTransform(R.Handset100);
    if(!Device100->IsVisible())Device100->SetVisibility(true);
}
