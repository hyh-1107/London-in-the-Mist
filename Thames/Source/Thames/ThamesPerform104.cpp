// Small on-foot cast for public space. All targets below are in anatomical
// centimetres, left +X, forward +Y, and expressed relative to the floor.
// Resolve line of action in component space before extracting parent rotations.
#include "ThamesCivic104.h"
#include "ThamesStudioBind102.h"
#include "ThamesDistrict.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"

namespace City104
{
namespace Contact
{
    namespace J=ThamesStudio102;
    static inline double Ease(double A,double B,double V)
    {
        V=FMath::Clamp((V-A)/(B-A),0.,1.);return V*V*(3.-2.*V);
    }
    static inline double Pulse(double A,double B,double C,double D,double V){return Ease(A,B,V)*Ease(D,C,V);}
    static constexpr double Turn=6.283185307179586;
    static double Frac(double V){return V-FMath::FloorToDouble(V);}
    inline FQuat Axis(const FVector& D,double A){return FQuat(D,FMath::DegreesToRadians(A));}
    static double Sine(double V){return FMath::Sin(Turn*V);}
    static FLinearColor Cotton(uint32 K)
    {
        static const FColor Dyes[]={
            {37,55,82},{150,120,94},{86,114,100},{151,62,56},{42,42,51},{188,165,130},
            {58,93,117},{87,56,62},{193,134,67},{128,149,153},{119,101,82},{78,81,109},
            {89,98,68},{205,197,178},{139,84,83},{105,104,105},{58,100,101},{50,77,102}};
        return FLinearColor::FromSRGBColor(Dyes[K%UE_ARRAY_COUNT(Dyes)]);
    }
    struct FAnatomy
    {
        const FVector* Bind;
        FTransform Space[J::Count];
        FAnatomy(bool Female):Bind(J::Rest(Female)){}
        FVector P(int32 I)const{return Space[I].GetLocation();}
        FQuat R(int32 I)const{return Space[I].GetRotation();}
        FVector Delta(int32 I)const{return Bind[I]-Bind[J::Parent[I]];}
        void Link(int32 I,const FQuat& Q)
        {
            const int32 Parent=J::Parent[I];
            Space[I]=FTransform(Q,Space[Parent].TransformPosition(Delta(I)));
        }
        void Copy(int32 I){Link(I,R(J::Parent[I]));}
        // Analytic two-bone solve. Project the elbow/knee on the pole plane.
        // Leave a small natural bend at reach. Never stretch or reverse a joint.
        void Limb(int32 I,int32 Mid,int32 Tip,FVector Target,FVector Pole,FQuat Hand)
        {
            const FVector Start=Space[J::Parent[I]].TransformPosition(Delta(I));
            FVector Line=Target-Start;
            const double A=Delta(Mid).Size(),B=Delta(Tip).Size();
            const double Chord=FMath::Clamp(Line.Size(),FMath::Abs(A-B)+.95,A+B-.055);
            if(!Line.Normalize())Line=-FVector::UpVector;
            const double U=(A*A+Chord*Chord-B*B)/(2.*Chord);
            FVector Bend=Pole-Line*(Line|Pole);
            if(!Bend.Normalize()){FVector Other;Line.FindBestAxisVectors(Bend,Other);}
            const FVector Knee=Line*U+Bend*FMath::Sqrt(FMath::Max(0.,A*A-U*U));
            const FQuat Q=FQuat::FindBetweenNormals(Delta(Mid).GetSafeNormal(),Knee.GetSafeNormal());
            const FVector Lower=(Line*Chord-Knee).GetSafeNormal();
            const FQuat V=FQuat::FindBetweenNormals(Delta(Tip).GetSafeNormal(),Lower);
            Link(I,Q);Link(Mid,V);Link(Tip,Hand);
        }
        void Write(UPoseableMeshComponent* C)
        {
            C->BoneSpaceTransforms[0]=Space[0];
            for(int32 I=1;I<J::Count;I++){
                auto& Local=C->BoneSpaceTransforms[I];
                Local=Space[I].GetRelativeTransform(Space[J::Parent[I]]);
                Local.NormalizeRotation();
            }
            C->RefreshBoneTransforms(nullptr);
        }
    };
}
void FWalker::Rest()
{
    if(auto* M=Mesh.Get())if(M->IsVisible())M->SetVisibility(false);
    if(auto* C=Hand.Get())if(C->IsVisible())C->SetVisibility(false);
    if(auto* C=Second.Get())if(C->IsVisible())C->SetVisibility(false);
    Last=-1;bLive=false;Wait=Weight=0.;Motion=FVector::ZeroVector;
}
void FWalker::Destroy()
{
    if(auto* M=Mesh.Get())M->DestroyComponent();
    if(auto* C=Hand.Get())C->DestroyComponent();
    if(auto* C=Second.Get())C->DestroyComponent();
    *this=FWalker{};
}
bool FWalker::Prepare(AThamesBindings* Owner, USkeletalMesh* Shape,UTexture2D* Texture,const FCall& Spec)
{
    using namespace Contact;
    if(!Owner||!Shape||!Texture||Shape->GetRefSkeleton().GetRawBoneNum()!=J::Count)return false;
    auto* C=Mesh.Get();
    const bool New=(C==nullptr);
    if(New)
    {
        C=NewObject<UPoseableMeshComponent>(Owner,NAME_None,RF_Transient);
        C->SetMobility(EComponentMobility::Movable);C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetLightingChannels(true,false,false);
        C->SetupAttachment(Owner->GetRootComponent());C->SetBoundsScale(1.24f);
        C->SetCastShadow(true);C->SetVisibility(false);Mesh=C;Shade=true;
    }
    const bool NewShape=New||C->GetSkinnedAsset()!=Shape;
    if(NewShape)
    {
        C->EmptyOverrideMaterials();
        C->SetSkinnedAssetAndUpdate(Shape);
        C->BoneSpaceTransforms=Shape->GetRefSkeleton().GetRawRefBonePose();
        Model=Spec.Body;
    }
    if(New){C->RegisterComponent();C->SetComponentTickEnabled(false);}
    if(C->BoneSpaceTransforms.Num()!=int32(J::Count))return false;
    if(NewShape||Spec.Seed!=Color)
    {
        const uint32 P=uint32(Spec.Seed);
        Color=Spec.Seed;
        const bool Cafe=Spec.Job==Act::Barista, Work=(Spec.Rules&Service)!=0;
        const FLinearColor Coat=Work?Cotton(Cafe?(P%2?2:9):(P%3?0:4)):Cotton(P>>6);
        const FLinearColor Denim=Cotton((P&1)?0:((P&16)?4:17));
        const FLinearColor Fabric=Work?Cotton(Cafe?10:13):Cotton((P>>12)+7);
        static const FLinearColor Tone[]={
            {.98f,.97f,.96f},{.79f,.74f,.64f},{.48f,.37f,.28f},{1.05f,.98f,.94f},
            {.82f,.77f,.66f},{.31f,.238f,.207f},{1.03f,1.07f,1.04f},{.71f,.62f,.56f}};
        static const FColor Roots[]={{48,33,25},{28,25,26},{101,72,47},{48,44,39},{142,119,84},{74,49,39},{115,111,105},{63,47,36}};
        const FLinearColor Locks=FLinearColor::FromSRGBColor(Roots[(P>>4)%8]);
        for(int32 I=0;I<Shape->GetMaterials().Num();I++)
        {
            UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(I));
            if(!M)M=C->CreateDynamicMaterialInstance(I);
            if(!M)continue;
            const FName Name=Shape->GetMaterials()[I].MaterialSlotName;
            if(Name==TEXT("Skin")){
                M->SetTextureParameterValue(TEXT("Atlas"),Texture);
                M->SetVectorParameterValue(TEXT("Blush"),Tone[(P>>15)%8]);
                M->SetVectorParameterValue(TEXT("Iris"),Cotton(P>>19)*.46f);
                M->SetVectorParameterValue(TEXT("Mottle"),FLinearColor(0.f,(P%4)*.055f,.088f));
                M->SetVectorParameterValue(TEXT("Tress"),Locks);
            }else if(Name==TEXT("Weave")){
                M->SetVectorParameterValue(TEXT("Wool"),Coat);
                M->SetVectorParameterValue(TEXT("Binding"),Denim);
                M->SetVectorParameterValue(TEXT("Flax"),Fabric);
                M->SetVectorParameterValue(TEXT("Trim"),Cotton((P>>10)%3?4:13)*.76f);
            }else M->SetVectorParameterValue(TEXT("Tress"),Locks);
        }
    }
    return true;
}
void FWalker::Perform(const FCall& C,const FPlay& V,const FTransform& Root,double Dist)
{
    using namespace Contact;
    auto* SkinMesh=Mesh.Get();if(!SkinMesh)return;
    const bool Female=(C.Body&1)!=0;
    FAnatomy A(Female);
    const auto* Rest=A.Bind;
    const double Unit=Rest[J::Pelvis].Z/94.1;
    const double Tick=V.Clock,Cycle=V.Phase,Wave=V.Gait;
    const double Individual=(C.Seed%1009)/1009.,Angle=(C.Seed%16)-7.5;
    const double Breathe=Sine(Tick*.271+Individual), Sway=Sine(Tick*.133+Individual);
    const double Move=Ease(2.,87.,V.Velocity),Running=Ease(151.,313.,V.Velocity);
    const double Work=V.Work,Talk=V.Chat,Resting=V.Sit,Reach=V.Reach;
    const double Stride=Sine(Wave), Planted=Sine(Wave*2.-.25);
    const bool Slide=C.Job==Act::DownSlide,Climbing=V.Climb>.001;
    const bool Guarding=C.Job==Act::Block, Shot=C.Job==Act::Basket;
    const bool Court=Guarding||Shot, Racquet=C.Job==Act::Tennis||C.Job==Act::Return;
    const bool BallFeet=C.Job==Act::Football;
    const bool ReadNow=(C.Job==Act::Read||C.Job==Act::Books||C.Job==Act::Map);
    const bool SitSeat=(C.Rules&Seated)!=0;
    const double Dribble=(Shot?Pulse(.0,.023,.125,.171,Cycle)+Pulse(.868,.926,1.,1.053,Cycle):0.);
    const double Gather=Court?Pulse(.143,.203,.216,.28,Cycle):0.;
    const double Follow=Court?Pulse(.195,.29,.36,.469,Cycle):0.;
    const double Catch=Court?Pulse(.487,.552,.642,.748,Cycle):0.;
    const double Coil=Racquet?Work:BallFeet?Work:0.;
    const double HipShift=(1.-Move)*(.85*Sway+1.72*Sine(.082*Tick+Individual))+Move*2.32*Sine(Wave+.18);
    const double StepDrop=(-3.6+2.51*Planted+Running*(-3.55+2.*Planted))*Move;
    const double SeatHeight=(SitSeat&&!Slide&&C.Value>=.19f&&C.Value<=.9f)?C.Value*100./FMath::Max(.6,Root.GetScale3D().Z):46.;
    const double Drop=(Rest[J::Pelvis].Z-SeatHeight-9.);
    const double Rock=Pulse(.0,.30,.33,.72,Cycle);
    double Dip=(1.-Resting)*(1.39-(.38*Breathe)+Work*1.8+Reach*2.4+V.Yield*1.4);
    if(Court)Dip+=4.+Gather*13.+(Guarding?3.+5.4*Catch:1.8*Dribble);
    if(Racquet)Dip+=5.+5.*Coil;
    const bool Batting=C.Job==Act::Cricket;
    if(C.Job==Act::Sport)Dip+=15.*Work;
    if(Batting)Dip+=6.+5.*Work;
    if(BallFeet)Dip+=3.+Work*2.;
    if(C.Job==Act::Stretch)Dip+=Work*7.;
    if(Climbing)Dip+=6.*V.Climb;
    const double FacePlayer=V.Focus;
    FVector Hips=Rest[J::Pelvis]+FVector(HipShift*(1.-Resting*.62),-Resting*3.-Gather*6.8+1.35*Reach,StepDrop-Dip-Drop*Resting);
    if(Slide)Hips.Y-=4.*Resting;
    if(C.Job==Act::Rocker)Hips.Y+=Resting*9.*Sway;
    const double Roll=Move*2.21*Stride+Sway+(C.Job==Act::Stretch?18.*Sway*Work:0.);
    const double Torsion=Move*7.62*Stride+2.3*Sway+Coil*15.-3.*Reach;
    const double Lean=V.Lean+Move*(5.7+9.5*Running)+Resting*(Slide?-18.:6.2)+Reach*14.+V.Yield*5.8+
        (Court?7.+8.*Gather-7.*Follow:0.)+(Racquet?4.+10.*Work:0.)+(Climbing?10.*V.Climb:0.);
    const FQuat RollQ=Axis(FVector::YAxisVector,Roll);
    const FQuat BaseQ=Axis(FVector::ZAxisVector,Torsion);
    const FQuat Tilt=Axis(FVector::XAxisVector,-Lean);
    A.Space[J::Root]=FTransform::Identity;
    A.Space[J::Pelvis]=FTransform(BaseQ*Axis(FVector::XAxisVector,-Lean*.26),Hips);
    A.Link(J::Lumbar,Axis(FVector::XAxisVector,-Lean*.67)*RollQ);
    A.Link(J::Spine,Tilt*RollQ*Axis(FVector::ZAxisVector,-Torsion*.38));
    const FQuat Chest=Tilt*RollQ*Axis(FVector::ZAxisVector,-Torsion*.83+Reach*5.);
    A.Link(J::Chest,Chest);
    const FVector EyeTo=Root.InverseTransformPosition(V.Aim)-A.P(J::Chest)-FVector(0,0,18.);
    const double Attention=FMath::Clamp((V.Look+.46*Talk+FacePlayer)*(1.-Move*.88),0.,1.);
    const double FocusYaw=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(-EyeTo.X,EyeTo.Y)),-56.,56.);
    const double Look=FMath::Lerp(Angle*.59+4.8*Sine(Tick*.127+Individual)+3.55*Sine(Tick*.321),FocusYaw,Attention);
    const double TiltHead=FMath::Lerp(-Lean*.29-2.8+1.76*Breathe+2.*Talk*Sine(1.22*Tick),FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(EyeTo.Z,EyeTo.Size2D())),-32.,22.),Attention);
    A.Link(J::Neck,Axis(FVector::ZAxisVector,Look*.44)*Axis(FVector::XAxisVector,TiltHead*.51));
    A.Link(J::Head,Axis(FVector::ZAxisVector,Look)*Axis(FVector::XAxisVector,TiltHead+(Court?Follow*20.:0.))*Axis(FVector::YAxisVector,Roll*.31));
    // Plant each shoe through the supporting half step. Knees lead on stairs and as the hip lowers.
    for(int32 Side=0;Side<2;Side++)
    {
        const bool Left=Side==0;const double Sgn=Left?1.:-1.;
        const int32 Ankle=Left?J::AnkleL:J::AnkleR;
        const int32 Hip=Left?J::HipL:J::HipR,Knee=Left?J::KneeL:J::KneeR;
        const double K=Frac(Wave+Side*.5);
        const double Advance=(K<.54?1.-2.*K/.54:-1.+2.*Ease(.54,1.,K));
        const double Lift=K<.54?0.:FMath::Sin((K-.54)/.46*3.141592653589793);
        const double Distance=Move*(30.+11.*Running);
        FVector Shoe=Rest[Ankle]+FVector(Sgn*(1.14-2.55*Move),Sgn*3.18*(1.-Move)+Advance*Distance,Move*(12.+16.*Running)*Lift);
        if(Court||Racquet){
            Shoe.X+=Sgn*(7.7+2.9*Work);Shoe.Y+=Sgn*6.7;
            Shoe.Z+=FMath::Clamp(V.Jump*.14,0.,9.);
        }
        if(BallFeet&&!Left){
            Shoe.Y+=Work*32.;Shoe.Z+=Work*15.;
        }
        if(C.Job==Act::Stretch)Shoe.X+=Sgn*6.5*Work;
        if(Batting){Shoe.X+=Sgn*8.;Shoe.Y+=Sgn*(9.+6.*Work);}
        if(C.Job==Act::Sport){Shoe.Z+=V.Jump*.19;Shoe.X+=Sgn*(6.+V.Jump*.13);Shoe.Y-=V.Jump*.22;}
        if(Climbing){
            const double Foot=Frac(Cycle*7.5+Side*.5);
            const double Stair=(Foot<.57?.53-Foot/.57:Ease(.57,1.,Foot)-.47);
            // Heel on the rung, toe beyond its leading edge.
            Shoe=FMath::Lerp(Shoe,Rest[Ankle]+FVector(0.,11.+Stair*17.,Stair*24.+Pulse(.55,.72,.83,1.,Foot)*9.),V.Climb);
        }
        const double SeatedL=Slide?62.:C.Job==Act::Swing?39.+16.*Sine(Tick*.382):34.+Sgn*7.;
        const double SeatedH=Slide?38.:C.Job==Act::Swing?19.+10.*Rock:0.;
        Shoe=FMath::Lerp(Shoe,Rest[Ankle]+FVector(Sgn*2.16,SeatedL,SeatedH*Unit),Resting);
        const double Toe=Lift*Move*16.*(K<.78?-1.:.36)+(Slide?Resting*35.:0.)+(BallFeet&&!Left?19.*Work:0.);
        const FQuat Boots=Axis(FVector::ZAxisVector,-Sgn*(6.8-3.8*Move))*Axis(FVector::XAxisVector,Toe);
        A.Limb(Hip,Knee,Ankle,Shoe,FVector(Sgn*(Resting*.12+.039),1.,.05),Boots);
        A.Copy(Left?J::ToeL:J::ToeR);
        const int32 Tail=Left?J::TailL:J::TailR;
        A.Link(Tail,FQuat::Slerp(BaseQ,A.R(Hip),.64));
        A.Link(Tail+1,A.R(Hip));A.Link(Tail+2,FQuat::Slerp(A.R(Hip),A.R(Knee),.29));
    }
    // Poses are built from activity and phase. Every object uses the actual hand socket, never the route origin.
    FVector Hands[2];
    double Grips[2];
    const bool Window=V.Thing==Item::Phone||V.Thing==Item::Camera;
    const bool Page=ReadNow||V.Thing==Item::News||V.Thing==Item::Book||V.Thing==Item::Map||V.Thing==Item::Clipboard;
    const bool Sip=V.Thing==Item::Coffee||V.Thing==Item::Bottle||V.Thing==Item::Thermos;
    const bool Rain=V.Thing==Item::Umbrella;
    const bool PhonePicture=C.Job==Act::Tourist||C.Job==Act::Snap||C.Job==Act::Portrait||C.Job==Act::RideEye||(C.Job==Act::Deck&&V.Thing==Item::Camera);
    const bool HandPair=V.Thing==Item::Parcel||V.Thing==Item::Bread||V.Thing==Item::Bouquet;
    const bool Shake=V.Thing==Item::Duster;
    for(int32 Side=0;Side<2;Side++)
    {
        const bool Left=Side==0;const double Sgn=Left?1.:-1.;
        const int32 Collar=Left?J::CollarL:J::CollarR;
        const int32 Arm=Left?J::ShoulderL:J::ShoulderR, Bend=Left?J::ElbowL:J::ElbowR, HandId=Left?J::WristL:J::WristR;
        A.Link(Collar,Chest*Axis(FVector::YAxisVector,-Sgn*(2.*Reach+2.*Breathe+14.*Follow)));
        const FVector Shoulder=A.Space[Collar].TransformPosition(A.Delta(Arm));
        const double Lag=Sine(Wave+Side*.5+.282);
        const double Quiet=(1.-Move)*(.64*Sway-3.2*Angle/7.5);
        const double ArmHeight=Rest[HandId].Z+Hips.Z-Rest[J::Pelvis].Z+1.8;
        FVector Wrist(Sgn*(26.8+2.*Move+.78*Sway),6.9+Quiet+Move*(Lag*26.+Running*14.),ArmHeight+Move*(11.3+Lag*5.+Running*14.));
        Wrist=FMath::Lerp(Wrist,FVector(Sgn*(14.1+2.14*Sway),26.+Sgn*3.,Hips.Z+11.4),Resting);
        if(Slide)Wrist=FMath::Lerp(Wrist,FVector(Sgn*32.,1.,Hips.Z+12.),Resting);
        if(C.Job==Act::Swing)Wrist=FVector(Sgn*26.,5.,Hips.Z+52.);
        if(C.Job==Act::Rocker)Wrist=FVector(Sgn*17.,31.,Hips.Z+24.);
        if(Talk>.01){
            const double L=FMath::Clamp(Talk*(Left?.54:1.),0.,1.);
            Wrist=FMath::Lerp(Wrist,FVector(Sgn*(22.+4.5*Sine(.42*Tick+Side)),32.+7.*Sine(.721*Tick),Hips.Z+18.+8.45*Sine(.509*Tick+Individual)),L);
        }
        double Grip=.13+.21*Move;
        if(Page&&V.bHold){
            const double PageTurn=(Left?0.:Pulse(.26,.32,.39,.45,Cycle));
            Wrist=FVector(Sgn*(15.-PageTurn*11.),29.-PageTurn*3.+Sgn*1.19, Hips.Z+22.+Work*5.+PageTurn*7.);
            Grip=.48;
        }else if(Window&&V.bHold&&(!Left||(PhonePicture&&V.Thing==Item::Camera))){
            const double Over=PhonePicture?Work:0.;
            Wrist=FVector(Sgn*(PhonePicture?9.8:13.),31.+17.*Over,Hips.Z+24.+37.*Over+Work*2.);
            Grip=.62;
        }else if(Sip&&!Left&&V.bHold){
            const double Tip=(C.Job==Act::Drink||C.Job==Act::Lunch||C.Job==Act::Seat||C.Job==Act::Guest)?Work:0.;
            Wrist=FVector(-16.+10.*Tip,29.-12.*Tip+7.*Reach,Hips.Z+16.+36.*Tip+2.*Breathe);
            Grip=.66;
        }else if(HandPair&&V.bHold){
            Wrist=FVector(Sgn*16.,33.+12.*Reach,Hips.Z+14.+7.5*Work);
            Grip=.45;
        }else if(Shake&&!Left){
            Wrist=FVector(-14.+Work*16.*Sine(Tick*.893),38.+10.*Work,Hips.Z+8.5+Work*Sway);Grip=.65;
        }else if((V.Thing==Item::Apron||V.Thing==Item::Wrench||V.Thing==Item::Ticket)&&!Left){
            Wrist=FVector(-9.-3.*Sway,27.+14.*Work,Hips.Z+15.+7.*Work);Grip=.65;
        }else if((Rain||V.Thing==Item::Rod||V.Thing==Item::Brush)&&!Left){
            Wrist=FVector(-22.,21.+Sway*4.,Hips.Z+24.+4.*Work);Grip=.76;
        }else if(V.Thing==Item::Tote||V.Thing==Item::PaperBag||V.Thing==Item::ToolCase){
            if(!Left){Wrist=FVector(-32.,4.+Move*Lag*8.,Hips.Z+1.+Move*4.5);Grip=.86;}
        }else if(C.Job==Act::Sketch){
            Wrist=FVector(Sgn*13.,33.+Work*10.,Hips.Z+27.+Work*Sine(Tick)*5.);Grip=.59;
        }
        if(Reach>.01&&(!Left||HandPair)&&!Window&&!Rain&&!Shake){
            const FVector Goal=Root.InverseTransformPosition(C.Aim);
            const FVector Dest(FMath::Clamp(Goal.X,-17.,15.)+Sgn*(HandPair?12.:5.),FMath::Clamp(Goal.Y-3.,28.,49.),FMath::Clamp(Goal.Z,82.,144.));
            Wrist=FMath::Lerp(Wrist,Dest,Reach);
        }
        if(Court)
        {
            const double GatherHands=Guarding?Pulse(.450,.52,.652,.745,Cycle):Pulse(.123,.187,.363,.456,Cycle);
            const double Across=Guarding?Catch:Follow;
            const double ReachDown=Sine(Tick*1.9);
            Wrist=FMath::Lerp(Wrist,FVector(Sgn*(14.+4.*Across),34.+9.*Across,Hips.Z+21.+67.*Across),GatherHands);
            if(Shot&&!Left){
                const double Chase=FMath::Max(Dribble,Pulse(.807,.881,.983,1.,Cycle));
                Wrist=FMath::Lerp(Wrist,FVector(-30.,25.,Hips.Z+8.+V.Bounce*14.),Chase);
            }
            if(Guarding){
                Wrist=FMath::Lerp(Wrist,FVector(33.*Sgn,19.+ReachDown*2.,Hips.Z+35.+24.*Follow),FMath::Min(.96,Follow+.39*Work));
            }
        }
        if(Racquet){
            if(!Left){Wrist=FVector(-39.+61.*Coil,15.+22.*Sine(Coil*.5),Hips.Z+7.+Coil*35.);Grip=.81;}
            else Wrist=FMath::Lerp(Wrist,FVector(44.,20.,Hips.Z+28.),Work);
        }
        if(Batting){
            Wrist=FVector(-22.+39.*Work,19.+21.*Sine(.5*Work),Hips.Z+(Left?12.:4.)+23.*Work);
            Grip=.85;
        }
        if(C.Job==Act::Sport){
            Wrist=FVector(Sgn*(24.+36.*V.Bounce),12.+V.Jump*.43,Hips.Z+13.-26.*Work+V.Jump*.96);
        }
        if(C.Job==Act::Nursery){
            const double Strike=Left?Reach:1.-Reach;
            Wrist=FMath::Lerp(Wrist,FVector(Sgn*22.,45.,Hips.Z+23.+Strike*28.),Strike);
        }
        if(C.Job==Act::Stretch){
            Wrist=FMath::Lerp(Wrist,FVector(Sgn*15.,-1.,Hips.Z+95.),Work);
        }
        if(Climbing){
            const double Grasp=Sine(Cycle*7.5+Side*.5+.19);
            Wrist=FMath::Lerp(Wrist,FVector(Sgn*24.,34.,Hips.Z+47.+16.*Grasp),V.Climb);Grip=.66;
        }
        if(V.Yield>.01)Wrist.X*=1.-V.Yield*.18;
        if(C.Job==Act::DogWalk&&!Left){Wrist=FVector(-32.,24.+3.36*Sway,Hips.Z+6.32);Grip=.82;}
        FVector AxisArm=(Wrist-Shoulder).GetSafeNormal();
        const FVector AimWrist=FVector(AxisArm.X*.23,.87,-.46).GetSafeNormal();
        const FVector Pole(Sgn*(.48+Move*.25),-.83,-.58);
        const FQuat HandQ=FQuat::FindBetweenNormals(A.Delta(HandId).GetSafeNormal(),AxisArm);
        A.Limb(Arm,Bend,HandId,Wrist,Pole,HandQ);
        // Preserve the pronation of the forearm except for a held handle or a reading grip.
        const FQuat Fore=A.R(Bend);
        const FQuat Carry=FQuat::FindBetweenNormals(A.Delta(HandId).GetSafeNormal(),AimWrist);
        const double Load=(Page||Window||Sip||HandPair||Rain||Shake||Talk>.4)?(Left&&!Page&&!HandPair?.18:.67):.05;
        const FQuat Palm=FQuat::Slerp(Fore,Carry,Load);
        A.Link(HandId,Palm);
        const int32 FingerBase=Left?J::PalmL:J::PalmR;
        A.Copy(FingerBase);
        Hands[Side]=A.P(FingerBase);
        Grips[Side]=Grip;
    }
    A.Copy(J::Satchel);A.Copy(J::Scarf);A.Copy(J::Handle);A.Copy(J::Silk);
    const double Blink=Dist<1620.?Pulse(0.,.018,.024,.057,Frac(Tick*.241+Individual)):0.;
    for(int32 Side=0;Side<2;Side++){
        const bool Left=!Side;const double Sign=Left?1.:-1.;
        const int32 Base=Left?J::ScapulaL:J::ScapulaR;
        const int32 Arm=Left?J::ShoulderL:J::ShoulderR;
        const int32 Leg=Left?J::HipL:J::HipR;
        A.Copy(Base);A.Link(Base+1,FQuat::Slerp(A.R(Arm),A.R(Arm+1),.18));
        A.Link(Base+2,FQuat::Slerp(A.R(Arm+1),A.R(Arm+2),.57));
        A.Copy(Base+3);A.Copy(Base+4);
        for(int i=0;i<15;i++){
            const int Id=Base+5+i;
            if(Dist>=1730.)A.Copy(Id);
            else{
                const double Flex=(i<3?9.:21.+6.*(i%3))*Grips[Side];
                A.Link(Id,A.R(J::Parent[Id])*Axis(FVector::YAxisVector,Sign*Flex));
            }
        }
        const int Eye=Left?J::EyeL:J::EyeR;
        A.Copy(Eye);
        A.Link(Eye+1,A.R(J::Head)*Axis(FVector::XAxisVector,-Blink*19.));
        A.Link(Eye+2,A.R(J::Head)*Axis(FVector::XAxisVector,Blink*7.));
        A.Copy(Eye+3);A.Copy(Eye+4);A.Copy(Eye+5);
        A.Link(Eye+6,FQuat::Slerp(A.R(J::Pelvis),A.R(Leg),.62));
        A.Copy(Eye+7);
    }
    A.Link(J::Jaw,A.R(J::Head)*Axis(FVector::XAxisVector,-Talk*(1.82+1.76*Sine(Tick*3.19))));
    A.Copy(J::Lips);A.Copy(J::Occipital);A.Copy(J::Rucksack);A.Copy(J::Strap);A.Copy(J::Tassel);A.Copy(J::Crown);A.Copy(J::Pony);
    SkinMesh->SetWorldTransform(Root);
    A.Write(SkinMesh);
    Prop=V.bHold?V.Thing:Item::None;
    Accessory=Item::None;
    const FVector L=Hands[0],R=Hands[1];
    FQuat Dir=FQuat::Identity;
    FVector Point=R;
    if(Page){Point=(R+L)*.5+FVector(0.,1.,4.);Dir=Axis(FVector::XAxisVector,34.+Work*6.);}
    else if(HandPair){Point=(R+L)*.5+FVector(0.,1.,4.);}
    else if(Window){
        Point=V.Thing==Item::Camera?.5*(L+R):R;
        Point+=FVector(1.,1.35,5.5);Dir=Axis(FVector::XAxisVector,PhonePicture?-16.*(1.-Work):-26.);
    }
    else if(Sip){Point+=FVector(2.,0.,4.);Dir=Axis(FVector::XAxisVector,(C.Job==Act::Drink||C.Job==Act::Seat)?25.*Work:0.);}
    else if(Rain){Point+=FVector(2.,0.,0.);Dir=Axis(FVector::YAxisVector,14.)*Axis(FVector::XAxisVector,9.);}
    else if(Batting){Point=R;Dir=Axis(FVector::YAxisVector,27.-58.*Work)*Axis(FVector::XAxisVector,-171.+121.*Work);}
    else if(Racquet){Dir=Axis(FVector::YAxisVector,26.-62.*Work)*Axis(FVector::XAxisVector,-38.);}
    else if(C.Job==Act::Angler){Dir=Axis(FVector::XAxisVector,-39.-19.*Work);}
    if(Prop==Item::Ball)Point=V.bInAir?Point:(L+R)*.5+FVector(0.,7.,7.);
    Socket=V.bInAir?FTransform(FRotator(Tick*217.,Tick*71.,0.),V.Prop):FTransform(Dir,Point)*Root;
    if(Prop==Item::Racket&&C.Value>.5)Socket.SetScale3D(FVector(.654,.87,.448));
    if(V.Bounce>.93&&(C.Job==Act::Tennis||C.Job==Act::Volley||C.Job==Act::Cricket)){
        Accessory=C.Job==Act::Tennis?Item::Tennis:Item::Ball;Other=FTransform(FQuat::Identity,V.Prop,FVector(C.Job==Act::Cricket?.307:C.Value>.5?.601:1.));
    }
    if(!SkinMesh->IsVisible())SkinMesh->SetVisibility(true);
}
}
