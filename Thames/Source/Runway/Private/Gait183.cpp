#include "Gait183.h"
#include "Resident199.h"
#include "Optic198.h"
#include "Travel198.h"
#include "Journey198.h"
#include "Misc/PackageName.h"
#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace G183
{
const TCHAR* Wheels[7]={TEXT("Frame"),TEXT("Stem"),TEXT("Rear"),TEXT("Front"),TEXT("Drive"),TEXT("Left"),TEXT("Right")};
const TCHAR* Names[2][8]={
 {TEXT("UpperM6"),TEXT("PortraitM"),TEXT("BrowM"),TEXT("LocksM0"),TEXT("BibM0"),TEXT("LegM0"),TEXT("BootM0"),TEXT("CaseM1")},
 {TEXT("UpperF6"),TEXT("PortraitF"),TEXT("BrowF"),TEXT("LocksF3"),TEXT("BibF0"),TEXT("LegF0"),TEXT("BootF0"),TEXT("")}
};
constexpr uint32 Dyestuff[2][8]={
    {0x20314D,0,0,0,0xE5DDCC,0x3C424B,0xE5DDCC,0x483123},
    {0x87968A,0,0,0,0x722937,0x20314D,0xE5DDCC,0}
};
FLinearColor Tint(uint32 C){
    return FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C),255));
}
template<class T>T* Read(const FString& Name)
{
    return LoadObject<T>(nullptr,*(TEXT("/Game/Thames/People183/")+Name+TEXT(".")+Name));
}
struct FAppearance198
{
    uint32 Skin, Hair, Iris, Coat, Jumper, Trouser, Shoe, Trim;
    FLinearColor Detail;
};
const FAppearance198 Cast[2][3]={
 {{0xEABFAE,0x573726,0x777342,0x455443,0xC7B28D,0x20314D,0x483123,0x722937,{1.f,.98f,.122f,1.f}},
  {0x673D2D,0x1B1616,0x45291F,0x3C424B,0x1A1D23,0x3C424B,0x1A1D23,0xD9612A,{3.f,.245f,.122f,1.f}},
  {0xDBAB8E,0x171515,0x38241C,0x303539,0xE4DAC8,0x4A4942,0x262323,0x343332,{0.f,.28f,.122f,1.f}}},
 {{0xEABFAE,0x914427,0x777342,0xB3875C,0x20314D,0x483123,0x483123,0xB3875C,{0.f,1.225f,.366f,1.f}},
  {0x975C3F,0x1B1616,0x45291F,0x235768,0xD0CFC9,0x3C424B,0xE5DDCC,0xD9612A,{0.f,.245f,.244f,1.f}},
  {0xD9A88A,0x90623B,0x46645F,0x935432,0x455563,0x344452,0x553920,0x70503F,{0.f,.813f,.366f,1.f}}}
};
const TCHAR* Parts[]={TEXT("Shell"),TEXT("Head"),TEXT("Brow"),TEXT("Hair"),TEXT("Knit"),TEXT("Pant"),TEXT("Shoe"),TEXT("Carry")};
template<class T>T* NewPart(const FString& Name)
{
    return LoadObject<T>(nullptr,*(TEXT("/Game/Motion198/")+Name+TEXT(".")+Name));
}
void Weave(UMaterialInstanceDynamic* M,int Side,int Layer,FName Slot,UTexture2D* Face,int Number)
{
    const FAppearance198* P=Number>=2?&Cast[Side][Number-2]:nullptr;
    FLinearColor Strands=Tint(P?P->Hair:(Side?0x251D1A:0x1B1616));
    if(Layer==2)Strands=Strands*.86f+FLinearColor(.015f,.01f,.007f,0);
    M->SetVectorParameterValue(TEXT("Tress"),Strands);
    if(Slot==TEXT("Skin")){
        FLinearColor Tone=Side?Tint(0xDFB19A)/FLinearColor(.702f,.379f,.284f,1.f):Tint(0xD49D7C)/FLinearColor(.659f,.33f,.221f,1.f);
        if(P)Tone=Tint(P->Skin)/(Side?FLinearColor(.702f,.379f,.284f,1.f):FLinearColor(.659f,.33f,.221f,1.f));
        M->SetTextureParameterValue(TEXT("Atlas"),Face);
        M->SetVectorParameterValue(TEXT("Blush"),Tone);
        M->SetVectorParameterValue(TEXT("Iris"),Tint(P?P->Iris:0x45291F));
        M->SetVectorParameterValue(TEXT("Mottle"),P?P->Detail:FLinearColor(0.f,Side?.245f:0.f,Side?.244f:.122f,1));
    }else if(Slot==TEXT("Weave")){
        const uint32 Colour=P?(Layer==0?P->Coat:Layer==4?P->Jumper:Layer==5?P->Trouser:Layer==6?P->Shoe:P->Trim):Dyestuff[Side][FMath::Min(7,Layer)];
        const FLinearColor Cloth=Tint(Colour);
        FLinearColor Binding=Cloth*.687f;
        FLinearColor Flax=Cloth*1.32f;
        if(!P&&Layer==0)Binding=Cloth*.61f+Tint(0x1A1D23)*.39f;
        if(!P&&Layer==6){Binding=Cloth*.632f;Flax=Tint(0xD0CFC9);}
        M->SetVectorParameterValue(TEXT("Wool"),Cloth);
        M->SetVectorParameterValue(TEXT("Binding"),Binding);
        M->SetVectorParameterValue(TEXT("Flax"),Flax);
        M->SetVectorParameterValue(TEXT("Trim"),Tint(P?P->Trim:0x483123));
    }
}
float Wrap(double Phase){return float(Phase-FMath::FloorToDouble(Phase));}
float Ease(float v){return v*v*v*(v*(6*v-15)+10);}
}
AWalkStudy183::AWalkStudy183()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    auto* Pivot=CreateDefaultSubobject<USceneComponent>(TEXT("Studio"));
    SetRootComponent(Pivot);
    MotionDriver=CreateDefaultSubobject<UTravel198>(TEXT("TravellerMotion"));
    Sight=CreateDefaultSubobject<UOptic198>(TEXT("TravellerEye"));
    for(const auto* Name:{TEXT("Jacket"),TEXT("Visage"),TEXT("Brows"),TEXT("Hair"),TEXT("Shirt"),TEXT("Trousers"),TEXT("Shoes"),TEXT("CameraCase"),TEXT("Neckwear104"),TEXT("Gloves104")}){
        auto* C=CreateDefaultSubobject<USkeletalMeshComponent>(Name);
        C->SetupAttachment(Pivot);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        C->bEnableUpdateRateOptimizations=false;
        C->SetCanEverAffectNavigation(false);
        C->SetBoundsScale(1.75f);
        Ensemble.Add(C);
    }
    Jacket=Ensemble[0];
    for(const auto* Name:G183::Wheels){
        auto* C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Roadster_%s"),Name));
        C->SetupAttachment(Pivot);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetVisibility(false);
        Bicycle.Add(C);
    }
}
bool AWalkStudy183::Fit()
{
    Complete=false;Clips.Reset();Elapsed=0;
    Sight->Refit();MotionDriver->Reset();
    const int Side=bFinch?1:0;
    const FString S=bFinch?TEXT("F"):TEXT("M");
    if(CastNumber<1||CastNumber>4)return false;
    const bool NewResident=CastNumber>1;

    UTexture2D* Face=NewResident&&CastNumber<4?G183::NewPart<UTexture2D>(TEXT("T_Study")+S+FString::FromInt(CastNumber-1)):G183::Read<UTexture2D>(TEXT("T_Study")+S+TEXT("0"));
    if(!Face)return false;
    for(const TCHAR* Shot:{TEXT("Idle"),TEXT("Walk"),TEXT("Run"),TEXT("Cycle")}){
        UAnimSequence* Scl=G183::Read<UAnimSequence>(FString(TEXT("A_"))+Shot+S);
        if(!Scl || Scl->GetPlayLength()<=0)return false;
        Clips.Add(Scl);
    }
    for(int i=0;i<Ensemble.Num();++i)
    {
        USkeletalMeshComponent* C=Ensemble[i];
        // Empty means the cut designed for this cast. A dash suppresses a
        // removable item. Only the resident's own head can occupy slot 1.
        const bool Order104=(i!=1&&Threads104.IsValidIndex(i)&&!Threads104[i].IsEmpty());
        FString Part;
        bool Bespoke199=false;
        if(Order104){
            if(Threads104[i]!=TEXT("-"))Part=Threads104[i];
        }else if(i<8){
            Part=(i==0)?TEXT("Shell")+CastId():FString(G183::Names[Side][i]);
            if(NewResident)Part=i==7&&CastId()!=TEXT("M2")?FString():FString(G183::Parts[i])+CastId();
            Bespoke199=!Part.IsEmpty()&&(CastNumber==4||i==0||i==4||i==5||i==7);
            if(Bespoke199)Part=FString(G183::Parts[i])+CastId();
        }
        C->SetLeaderPoseComponent(nullptr);
        C->EmptyOverrideMaterials();
        C->ClearMorphTargets();
        C->SetVisibility(!Part.IsEmpty());
        if(Part.IsEmpty()){C->SetSkeletalMesh(nullptr);continue;}
        const FString Id=TEXT("SK_")+Part;
        const FString Form104=(i==1?TEXT("SK_Head"):TEXT("SK_Brow"))+CastId();
        USkeletalMesh* Garment=Order104?LoadObject<USkeletalMesh>(nullptr,*(TEXT("/Game/Thames/Threads104/")+Id+TEXT(".")+Id)):(i==1||i==2)?LoadObject<USkeletalMesh>(nullptr,*(TEXT("/Game/Thames/Mould104/")+Form104+TEXT(".")+Form104)):Bespoke199?LoadObject<USkeletalMesh>(nullptr,*(TEXT("/Game/Residents199/")+Id+TEXT(".")+Id)):
            (NewResident?G183::NewPart<USkeletalMesh>(Id):G183::Read<USkeletalMesh>(Id));
        if(!Garment||Garment->GetSkeleton()!=Clips[0]->GetSkeleton())return false;
        C->SetSkeletalMesh(Garment);
        C->SetComponentTickEnabled(false);
        if(i!=0){C->SetLeaderPoseComponent(Jacket,true);}
        for(int slot=0;slot<Garment->GetMaterials().Num();++slot)
        {
            const FSkeletalMaterial& Data=Garment->GetMaterials()[slot];
            auto* Color=C->CreateDynamicMaterialInstance(slot,Data.MaterialInterface);
            if(!Color)return false;
            G183::Weave(Color,Side,i,Data.MaterialSlotName,Face,CastNumber);
        }
        if(!Order104&&!NewResident&&i>=1&&i<=3)C->SetMorphTarget(TEXT("Face1"),1.f);
    }
    Jacket->SetAnimInstanceClass(UStride183::StaticClass());
    auto* I=Cast<UStride183>(Jacket->GetAnimInstance());
    if(!I)return false;
    I->Takes=Clips;
    I->Resident199=Body199::Index(bFinch,CastNumber);
    if(bShowBike||bUseJourney){
        for(int i=0;i<Bicycle.Num();++i){
            auto* Gear=G183::Read<UStaticMesh>(FString(TEXT("SM_City"))+G183::Wheels[i]);
            if(!Gear)return false;
            Bicycle[i]->SetStaticMesh(Gear);
            if(FPackageName::DoesPackageExist(TEXT("/Game/Thames/People183/M_Road183"))){
                if(auto* Color=G183::Read<UMaterialInterface>(TEXT("M_Road183")))Bicycle[i]->SetMaterial(0,Color);
            }
        }
    }
    if(bUseJourney&&!LoadJourney())return false;
    Complete=true;
    StudyOrigin=GetActorTransform();
    if(bUseJourney)return AtFrame(0.f);
    Seek(Mode,StartPhase);
    return true;
}
void AWalkStudy183::OnConstruction(const FTransform& T){ Super::OnConstruction(T); if(Jacket->IsRegistered()) Fit(); }
void AWalkStudy183::BeginPlay(){ Super::BeginPlay(); if(!Ready())Fit(); }
bool AWalkStudy183::Ready()const{return Complete && Clips.Num()==4 && IsValid(Cast<UStride183>(Jacket->GetAnimInstance()));}
void AWalkStudy183::Seek(ECadence183 Motion,float T)
{
    Mode=Motion;PaceOffset=0.f;BrakeLoad=0.f;
    Hold[0]=Hold[1]=FVector::ZeroVector;
    for(auto& Channel:Relieve)Channel=FOff();
    if(Motion==ECadence183::Stand)T=.259f;
    Moving=Motion==ECadence183::Walk||Motion==ECadence183::Run?1.f:0.f;
    Fast=Motion==ECadence183::Run?1:0;
    Riding=Motion==ECadence183::Cycle;
    Mix(T,Moving-Fast,Fast,Riding,0,0);
}
void AWalkStudy183::BikePhase(float At,bool Pedalling)
{
    const bool Visible=Pedalling&&bShowBike;
    for(auto& C:Bicycle)if(C->IsVisible()!=Visible)C->SetVisibility(Visible);
    if(!Visible)return;
    const double A=UE_TWO_PI*At;
    FVector Crank(0.,4.825,30.5),Delta(14.2228,16.019*FMath::Sin(A),16.6*FMath::Cos(A));
    const FQuat Wheel(FVector::ForwardVector,-2.*A),Chain(FVector::ForwardVector,-A);
    Bicycle[2]->SetRelativeLocationAndRotation(FVector(0,-47.*.965,34),Wheel);
    Bicycle[3]->SetRelativeLocationAndRotation(FVector(0,62.*.965,34),Wheel);
    Bicycle[4]->SetRelativeLocationAndRotation(Crank,Chain);
    Bicycle[5]->SetRelativeLocation(Crank+Delta);
    Bicycle[6]->SetRelativeLocation(Crank-Delta);
}

void AWalkStudy183::Mix(float At,float Walking,float Running,bool bCycling,float Breath,float Blink,float Delta)
{
    if(!Ready())return;
    auto* Track=CastChecked<UStride183>(Jacket->GetAnimInstance());
    Track->JourneySequence=nullptr;Track->LivePose.Count=0;
    Phase=G183::Wrap(At);
    Track->bFemale=bFinch;Track->RootDelta[0]=Hold[0];Track->RootDelta[1]=Hold[1];
    Track->Loading=BrakeLoad;
    Track->ElapsedFrame=FMath::Min(Delta,.10f);
    Track->DistanceStep=StudySpeed()*Track->ElapsedFrame;
    Track->Phase=Phase;Track->Walking=bCycling?0:FMath::Clamp(Walking,0.f,1.f);
    Track->Running=bCycling?0:FMath::Clamp(Running,0.f,1.f-Track->Walking);
    Track->Riding=bCycling?1.f:0.f;Track->Breath=Breath;
    Ensemble[1]->SetMorphTarget(TEXT("SShutL"),Blink);
    Ensemble[1]->SetMorphTarget(TEXT("SShutR"),Blink);
    RefreshStudy(Delta);
    BikePhase(Phase,bCycling);
}
float AWalkStudy183::StudySpeed()const
{
    if(Riding)return 0.f;
    const float Walk=bFinch?120.29032f:121.09091f;
    const float Run=bFinch?297.6f:315.f;
    return FMath::Lerp(Walk,Run,G183::Ease(Fast))*G183::Ease(Moving)*Rate+PaceOffset;
}
void AWalkStudy183::StepStudy(float DeltaSeconds)
{
    if(!Ready())return;
    const float Dt=FMath::Min(.10f,FMath::Max(0.f,DeltaSeconds))*Rate;
    if(Dt<=0.f)return;
    Elapsed+=Dt;
    // Cycling is a distinct take. Mounting and scenery belong to the game.
    if(Riding!=(Mode==ECadence183::Cycle)){ Seek(Mode,0); }
    const float WasMoving=G183::Ease(Moving),WasFast=G183::Ease(Fast);
    const float A=(Mode==ECadence183::Walk||Mode==ECadence183::Run)?1.f:0.f;
    if(Moving<=0.f&&A>0.f){
        Phase=Hold[0].Y>Hold[1].Y+.5?.763f:.259f;
    }
    if(A==0.f&&Moving>=1.f){
        // Brake toward a mid-foot support, leaving time for the free foot to close.
        const float At=FMath::Fmod(Phase,.5f);
        const float To=(At<.16f?.263f:.763f)-At;
        BrakeTime=FMath::Clamp(2*To*Clips[1]->GetPlayLength()+Dt,.31f,.655f);
    }
    Moving=FMath::FInterpConstantTo(Moving,A,Dt,A>0.f?2.24f:1.f/BrakeTime);
    // Settle back into the hips on a longer braking step before the supporting
    // leg runs out of travel. Release the flexion smoothly if asked to resume.
    const float Effort=FMath::SmoothStep(.315f,.605f,BrakeTime)*FMath::Square(FMath::Sin(UE_PI*Moving));
    BrakeLoad=A?FMath::FInterpTo(BrakeLoad,0.f,Dt,11.f):Effort;
    Fast=FMath::FInterpConstantTo(Fast,Mode==ECadence183::Run?1.f:0.f,Dt,1.28f);
    const float W=G183::Ease(Moving), R=G183::Ease(Fast);
    const float WalkLength=bFinch?124.3f:133.2f,RunLength=bFinch?198.4f:220.5f;

    // A difference of stride changes both the heel-strike location and the time
    // spent on the supporting leg. Compensate in distance and phase, with a smooth
    // exchange just ahead of the next foot plant. The resulting study speed is
    // the suggested rate of root travel on a flat path, measured in cm/s.
    PaceOffset=0.f;
    const float Forward=StudySpeed()*FMath::Min(.10f,DeltaSeconds);
    const float Length=FMath::Lerp(WalkLength,RunLength,R);
    const float Shift=R>WasFast?-.02f:0.f;
    const float Across=FMath::Fmod(Phase+.75f-Shift,.5f)-.25f+Shift;
    const float Plant=Across+.5f*(1.f-FMath::SmoothStep(Shift-.065f,Shift+.065f,Across));
    const float Novel=(R-WasFast)*(.235f*WalkLength-.089f*RunLength+Plant*(RunLength-WalkLength))*WasMoving*W;
    const float Advance=Riding?Dt/Clips[3]->GetPlayLength():
        FMath::Clamp((Forward-.54f*Novel)/Length,0.f,1.527f*Dt);
    const float Dist=Riding?0.f:FMath::Max(.60f*Forward,Advance*Length+Novel);
    PaceOffset=(Dist-Forward)/FMath::Min(.10f,DeltaSeconds);
    if(!Riding){
        for(int leg=0;leg<2;++leg){
            const float Sign=leg?-1.f:1.f;
            // The heel is already within contact just before the cycle boundary.
            const float Near=G183::Wrap(Phase+leg*.5f);
            const float Before=Near>=.976f?Near-1.f:Near;
            const float After=Before+Advance;
            const float Leave=FMath::Lerp(bFinch?.613f:.605f,bFinch?.326f:.304f,R);
            auto Anchor=[&](float Travel,float FastWeight,float Part){
                FVector2D Stationary((bFinch?7.97f:9.77f)*Sign,(bFinch?-3.42f:-3.65f)+Sign*.43f);
                FVector2D Walk((bFinch?6.38f:7.58f)*Sign,WalkLength*(.235f-Part)-.21f);
                FVector2D Sprint((bFinch?5.36f:5.93f)*Sign,RunLength*(.089f-Part)-.21f);
                return FVector(FMath::Lerp(Stationary,FMath::Lerp(Walk,Sprint,FastWeight),Travel),0.);
            };
            auto& D=Hold[leg];
            auto& Off=Relieve[leg];
            if(After>=.976f)
            {
                Off=FOff();D=FVector::ZeroVector;
            }
            else if(!Off.Releasing&&After<=Leave)
            {
                const auto Drift=Anchor(W,R,After)-Anchor(WasMoving,WasFast,Before)+FVector(0,Dist,0);
                D-=Drift;
                const bool LongTrail=(D.Y< -6.15f && After>.29f);
                const bool Pushing=(D.Y>8.45f && After>.25f);
                const bool Receiving=(A==0.f&&After<.202f&&D.Y>0.f&&W<.42f);
                if(!Receiving&&(LongTrail||Pushing||D.Size2D()>10.f))
                {
                    Off.Releasing=true; Off.Elapsed=0;
                    Off.Duration=FMath::Clamp(.81f*(.995f-After)*Clips[1]->GetPlayLength(),.14f,.364f);
                    Off.Initial=D;
                    Off.Speed=(-Drift/FMath::Max(.001f,Dt)).GetClampedToMaxSize(88.f);
                    Off.Height=FMath::Clamp(1.44f+.38f*float(FMath::Abs(D.Y)),2.5f,5.5f);
                }
            }
            else if(!Off.Releasing)
            {
                auto Weight=[&](float T){
                    const float E=FMath::Clamp((T-Leave)/(.976f-Leave),0.f,1.f);
                    return 1.f-G183::Ease(E);
                };
                D*=FMath::Clamp(Weight(After)/FMath::Max(.00001f,Weight(Before)),0.f,1.f);
            }
            if(Off.Releasing){
                const float U=FMath::Min(1.f,Off.Elapsed/Off.Duration);
                D=(Off.Initial+Off.Speed*Off.Elapsed*FMath::Pow(1.f-U,4.f))*(1.f-G183::Ease(U));
                D.Z=Off.Height*FMath::Square(FMath::Sin(UE_PI*U));
                Off.Elapsed+=Dt;
            }
        }
    }
    const float Air=FMath::Sin(UE_TWO_PI*Elapsed/(bFinch?3.84f:4.15f));
    const float BlinkWindow=FMath::Fmod(Elapsed+(bFinch?.7f:1.4f),bFinch?4.38f:5.23f);
    const float Blink=G183::Ease(FMath::Clamp(FMath::Min(BlinkWindow/.071f,(.202f-BlinkWindow)/.131f),0.f,1.f));
    Mix(Phase+Advance,W*(1.f-R),W*R,Riding,Air,Blink,DeltaSeconds);
}
void AWalkStudy183::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!bPlay)return;
    if(bUseJourney&&Journey){
        AtFrame(Cursor+Rate*Dt*Journey->Frequency);
        if(Cursor>=Journey->Frames()-1)bPlay=false;
    }else StepStudy(Dt);
}
