#include "ThamesFolio102.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "ThamesWalker.h"
#include "ThamesInk.h"
#include "ThamesEvents96.h"
#include "ThamesStudioBind102.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

void FThamesFolio102::Start(AActor* Owner,const FVector& Base,const FThamesSitter102& P,const FThamesCycle& Cycle)
{
    using namespace ThamesAtelier102;
    if(Residents199())Proof104=UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(TEXT("/Game/Thames/Mould104/T_Cast104.T_Cast104")));
    Initial=Look=P;if(!P.Modern104())Model.Queue(P);
    Preview=FThamesRig();Preview.bFixture=true;PoseWas=-1;Slide=-1;Step=0;PendingCode=-1;MessageLeft=0.;Hot=-1;LockView=false;Pitch=0.;
    Open=true;NeedsStage=true;Age=Since=0.;Undo.Reset();Row=Tab=Slot=Light=Pose=0;Dragging=false;Step=0;Key=INDEX_NONE;
    bPrepared=Strip=Hold=bExit=false;Message.Reset();Delay=0.;
    Angle=Aim=-13.;Reframe(0);Zoom=Lens;
    Dice.Initialize(GetTypeHash(FPlatformTime::Cycles64()));
    Bay.Base=Base;
    Bay.Exhibit.Drive.model99=Cycle.Drive.model99;
    Bay.Exhibit.Active=true;Bay.Exhibit.CrankAngle=1.11;
    for(int I=0;I<6;++I)Bay.Exhibit.Assets[I]=Cycle.Assets[I];
}
void FThamesFolio102::Reframe(int32 V)
{
    View=(V+4)%4;
    Lens=View==0?.61:View==1?1.:View==2?.0:(CastGlass?.168:.0);
    TargetPitch=View==1?.0:View==0?1.4:4.3;
    if(View==3)Aim=180.;
    else if(FMath::Abs(FMath::UnwindDegrees(Aim))>120.)Aim=-13.;
}
void FThamesFolio102::Lamps()
{
    const bool Night=Light==2;
    const FLinearColor KeyCol=Night?FLinearColor(1.f,.727f,.448f):Light?FLinearColor(.87f,.917f,1.f):FLinearColor(1.f,.917f,.834f);
    const FLinearColor Soft=Night?FLinearColor(.37f,.596f,1.f):Light?FLinearColor(.888f,.934f,1.f):FLinearColor(.73f,.856f,1.f);
    static constexpr float Watt[3][3]={{34.f,43.f,9.f},{17.f,24.f,14.f},{6.f,28.f,4.f}};
    for(int I=0;I<3;I++)if(auto* C=Bay.Fill[I].Get()){
        C->SetLightingChannels(false,false,true);
        C->SetLightColor(I==0?KeyCol:Soft);
        C->SetSourceRadius(I==0?38.f:30.f);
        C->SetSoftSourceRadius(Light==1?78.f:41.f);
        C->SetIntensity(Watt[Light][I]);
        C->SetWorldLocation(Bay.Base+(I==0?FVector(-121.,73.,209.):I==1?FVector(89.,-56.,204.):FVector(-94.,-131.,122.)));
    }
}
void FThamesFolio102::Close()
{
    if(!Open)return;
    Proof104.Reset();Open=false;bPrepared=false;NeedsStage=false;Hold=false;
    if(Edge.IsValid())Edge->DestroyComponent();Edge.Reset();
    if(Foot.IsValid())Foot->DestroyComponent();Foot.Reset();
    Bay.Release();Model.Release();Preview.Bike.Hide(true);Preview.Release();
}
void FThamesFolio102::Info(const FString& What,double Duration){Message=What;MessageLeft=Duration;}
void FThamesFolio102::Mark(){
    if(Undo.IsEmpty()||Undo.Last()!=Look){if(Undo.Num()>=80)Undo.RemoveAt(0);Undo.Add(Look);}
}
void FThamesFolio102::LookBack(){if(Undo.Num()){Look=Undo.Pop();Info(TEXT("已撤回上一次调整"));}}
void AThamesWalker::BeginFitting102(APlayerController* PC,bool First,bool Dressing)
{
    auto& F=Folio102;
    if(F.Open||bWaiting)return;
    Transit198Release();
    F.First=First;F.Club=Dressing;
    F.Start(this,FVector(Feet.X,Feet.Y,-6260.),Options.Profile102.Person,Life.Rig.Bike);
    F.Strip=F.CastGlass=bFittingTest102&&FParse::Param(FCommandLine::Get(),TEXT("THGlass102"));
    if(F.CastGlass)F.Zoom=F.Lens=.648;
    if(Dressing){F.Page(6);F.Zoom=F.Lens;}
    Speed=FVector::ZeroVector;LatchedSpeed=0;F.bExit=false;
    UI.Begin();UI.Deferred=0;PointerMode(PC,true);
    THAMES_EVENT96(Display,TEXT("C102 fitting first=%d dress=%d key=%08X"),int(First),int(Dressing),F.Look.Key());
}
void AThamesWalker::ExitFitting102(APlayerController* PC,bool Save)
{
    auto& F=Folio102;
    const bool Live104=F.Look.Modern104()&&!F.CastGlass;
    if(Save&&(!F.bPrepared||(Live104?!FittingReady104():(!F.Model.Ready()||F.Model.Last!=F.Look)))){F.Info(TEXT("正在试穿，请稍候"));return;}
    if(Save&&!Live104&&!F.Preview.Hands.Fit(this,F.Look,true)){
        F.bExit=true;F.Info(TEXT("正在准备随身物品"));return;
    }
    F.bExit=false;
    if(Save&&!Options.Profile102.Save(F.Look)){F.Info(TEXT("未能写入人物存档，请检查空间后再试"));return;}
    THAMES_EVENT96(Display,TEXT("C102 fitting close commit=%d key=%08X expected=%08X"),int(Save),Options.Profile102.Person.Key(),F.Look.Key());
    if(Save){
        EyeHeight=F.Look.Female()?154.7f:166.1f;
        if(!Live104){
            Life.Rig.Whole.Fit(this,F.Look);
            Life.Rig.Hands.Fit(this,F.Look,true);
        }
    }
    Transit198Release();
    F.Close();UI.Begin();UI.Deferred=0;PointerMode(PC,UI.bTitle);
    if(Save&&F.First){
        Welcome(PC,false);
        if(F.PendingCode==-2)EnterTour(14,0.);
        else if(F.PendingCode>=0)GoToLocation(PC,F.PendingCode);
    }
    if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    if(Save&&!F.First)Notify(TEXT("外观已保存"));
}

namespace ThamesProof102
{
    using namespace ThamesAtelier102;
    enum Point:int32{
        Section=5200, Focus=5220, Before=5240, After=5260, CurveBar=5280, Swatches=5310, Still=5350, Exposure=5360, Motion=5370,
        Pick=5380, Put=5390, Recall=5400, Finish=5410, Discard,UndoCut,Shuffle,ResetRow,ResetAll,Blank,FacePose,Compare,LookTo,FitAgain,FacePick104=5440
    };
    constexpr int32 NPage=9;
    static constexpr int32 Order[NPage][10]={
        {Sex,Face,Pigment,Iris,Freckles,Lips,-1},
        {Width,Length,ForePlane,Temple,CheekLevel,Malar,Jaw,JawAngle,Ear,-1},
        {EyeSize,EyeGap,OrbitZ,OrbitY,Cant,Arch,Brow,BrowTilt,BrowGap,-1},
        {Sellion,RootSpan,Bridge,NoseLong,NoseAway,Tip,TipSpan,Nostril,WingRise,-1},
        {Mouth,OralZ,OralY,Lip,Curve,Smile,Chin,Contour,ChinAway,-1},
        {Hair,Hue,Beard,Freckles,Pigment,-1},
        {Wardrobe,Inner,Shell,Legs,Boots,Bag,Accent,Gloves,-1},
        {ShirtDye,OuterDye,LegDye,BootDye,StrandDye,-1},
        {-1}
    };
    static constexpr const TCHAR* Names[]={TEXT("肖像"),TEXT("轮廓"),TEXT("眉眼"),TEXT("鼻形"),TEXT("唇颏"),TEXT("发肤"),TEXT("衣柜"),TEXT("配色"),TEXT("存样")};
    static constexpr const TCHAR* Gloss[]={TEXT("P O R T R A I T"),TEXT("P R O F I L E"),TEXT("E Y E S"),TEXT("N O S E"),TEXT("M O U T H"),TEXT("T O N E"),TEXT("D R E S S"),TEXT("D Y E S"),TEXT("P R O O F S")};
    static_assert(UE_ARRAY_COUNT(Names)==NPage&&UE_ARRAY_COUNT(Gloss)==NPage);
    constexpr bool AllDials104(){
        int Seen[Fields]{};
        for(int P=1;P<=4;++P)for(int I=0;I<9;I++){
            if(Order[P][I]<Width||Order[P][I]>=Fields)return false;
            Seen[Order[P][I]]++;
        }
        for(int K=Width;K<Fields;K++)if(Seen[K]!=1)return false;
        return true;
    }
    static_assert(AllDials104());
    static constexpr const TCHAR* Angles[]={TEXT("半身"),TEXT("近景"),TEXT("全身"),TEXT("背面")};
    static constexpr const TCHAR* Sky[]={TEXT("日光"),TEXT("阴天"),TEXT("夜景")};
    static constexpr const TCHAR* Acts[]={TEXT("静候"),TEXT("行走"),TEXT("跑步"),TEXT("骑行")};
    constexpr double Left=56.,Wide=413.,Top=259.,RowGap=58.0,Rail=Left+119.,Span=234.;
    static bool Palette(int J){return J==Hue||J==Iris||J==Pigment||(J>=ShirtDye&&J<=StrandDye);}
    static bool InRange(int Code,int First,int N){return Code>=First&&Code<First+N;}
    static void Action(FThamesFolio102& A,int Index)
    {
        A.Pose=Index%4;
        if(A.Pose!=0){
            A.Reframe(2);
            if(A.Pose==3){A.Lens=-.148;A.Aim=-65.;}
        }else A.Reframe(A.Tab<6?0:2);
    }
    static const TCHAR* GuideLine(int Item)
    {
        switch(Item){
        case Sex:return TEXT("点选头像切换外观，按 Z 撤回。");
        case Face:return TEXT("只更换面部骨相，保留已调整的细节。");
        case OrbitY:case NoseAway:case OralY:case ChinAway:case ForePlane:
            return TEXT("按 F 查看侧面    /    退格键还原这项");
        case EyeSize:case Cant:case OrbitZ:case Lip:case Smile:
            return TEXT("按 G 检查表情和闭眼    /    Home 回到正面");
        case Wardrobe:return TEXT("试穿整套时，脸型、发色和肤色会保留。");
        case Shell:return TEXT("选「单穿上衣」可查看完整袖口和内搭。");
        case Pigment:case Iris:case Hue:return TEXT("点击色样试色，按 L 可在不同光线下比较。");
        case Accent:return TEXT("围巾、耳饰、眼镜和领结每次选戴一件。");
        default:return Item>=Width?TEXT("拖动刻度微调    /    按住 Shift 加大步幅"):TEXT("用方向键浏览，也可以点两侧箭头。");
        }
    }
}
int32 FThamesFolio102::Lines()const
{
    if(Tab==8)return ThamesAtelier102::BookSize;
    int32 N=0;
    while(N<9&&ThamesProof102::Order[Tab][N]>=0)++N;
    return N;
}
int32 FThamesFolio102::Field()const{return Tab==8?-1:ThamesProof102::Order[Tab][FMath::Clamp(Row,0,Lines()-1)];}
void FThamesFolio102::Page(int32 I)
{
    Tab=(I+ThamesProof102::NPage)%ThamesProof102::NPage;Row=Tab==8?Slot:0;
    Slide=-1;Dragging=false;Step=0;Delay=0.;MessageLeft=0.;
    if(Tab==8)return;
    if(Tab<6)Pose=0;
    if(Pose==3)return;
    Reframe(Tab==0||Tab==5?0:Tab>=6?2:1);
}
void FThamesFolio102::Apply(int32 I,int32 Value)
{
    if(I<0||I>=ThamesAtelier102::Fields)return;
    if(I==ThamesAtelier102::Wardrobe||I==ThamesAtelier102::Sex||I==ThamesAtelier102::Block||Value!=Look[I]){
        if(Slide<0)Mark();
        Look.Adjust(I,Value);Flash=.12;
    }
}
void AThamesWalker::FolioKeys102(APlayerController* PC,float Dt)
{
    using namespace ThamesProof102;
    auto& A=Folio102;
    if(!PC)return;
    SampleInterface(PC);
    auto K=[PC](FKey K0){return PC->WasInputKeyJustPressed(K0);};
    auto H=[PC](FKey K0){return PC->IsInputKeyDown(K0);};
    int32 Code=UI.Deferred;UI.Deferred=0;
    const bool LeftClick=K(EKeys::LeftMouseButton);
    if(LeftClick)Code=UI.Hover;
    if(A.Strip)Code=0;
    if(K(EKeys::Escape)||Code==Discard){
        if(A.Strip){A.Strip=false;return;}
        ExitFitting102(PC,false);return;
    }
    if(A.bExit){
        if((A.Release+=Dt)>6.){A.bExit=false;A.Info(TEXT("手部资产未就绪，请重新选择装束"));return;}
        ExitFitting102(PC,true);return;
    }
    if(K(EKeys::Enter)||Code==Finish){A.Release=0.;ExitFitting102(PC,true);return;}
    if(K(EKeys::SpaceBar)||Code==Blank){A.Strip=!A.Strip;UI.Begin();}
    if(K(EKeys::L)||InRange(Code,Exposure,3)){A.Light=Code>=Exposure&&Code<Exposure+3?Code-Exposure:(A.Light+1)%3;A.Lamps();}
    if(K(EKeys::V)||InRange(Code,Still,4))A.Reframe(InRange(Code,Still,4)?Code-Still:A.View+1);
    const bool Shift=H(EKeys::LeftShift)||H(EKeys::RightShift);
    if(K(EKeys::Tab)||InRange(Code,Section,NPage))A.Page(InRange(Code,Section,NPage)?Code-Section:A.Tab+(Shift?-1:1));
    if(K(EKeys::B)||InRange(Code,Motion,4))Action(A,InRange(Code,Motion,4)?Code-Motion:(A.Pose+1)%4);
    if(K(EKeys::G)||Code==FacePose){
        auto& N=A.Preview.PoseSelector102;
        N=uint8((N+(Shift?4:1))%5);A.Hold=N!=0;
    }
    if(K(EKeys::Home)){A.Aim=0.;A.TargetPitch=0.;}
    if(K(EKeys::End))A.Aim=180.;
    if(K(EKeys::F))A.Aim+=45.;
#if WITH_EDITOR
    if(A.CastGlass&&FParse::Param(FCommandLine::Get(),TEXT("THForm102"))&&(K(EKeys::U)||K(EKeys::I))){
        A.Look.Dress(A.Look.Cast());
        A.Look.V[Shell]=A.Look.V[Bag]=A.Look.V[Accent]=A.Look.V[Gloves]=0;
        A.Look.V[Inner]=K(EKeys::U)?4:0;
    }
#endif
    if(K(EKeys::Z)||Code==UndoCut)A.LookBack();
    if(K(EKeys::R)||Code==Shuffle){A.Mark();A.Look.Surprise(A.Dice,A.Tab==6||A.Tab==7);A.Info(A.Tab==6||A.Tab==7?TEXT("已随机搭配衣饰"):TEXT("已重新搭配造型"));}
    if(K(EKeys::BackSpace)||Code==ResetAll||Code==ResetRow){
        A.Mark();
        if(Shift||Code==ResetAll){A.Look=A.Initial;A.Info(TEXT("已恢复进摄影室时的造型"));}
        else if(A.Field()>=0){
            FThamesSitter102 Default;Default.Dress(A.Look.Cast());
            A.Look.Adjust(A.Field(),Default[A.Field()]);A.Info(TEXT("已恢复这项的初始值"));
        }
    }
    if(K(EKeys::Y)||Code==FitAgain){A.Mark();A.Look.Dress(A.Look.Cast());A.Info(TEXT("已重新载入本套造型"));}
    const int AdvanceRow=int(K(EKeys::S)||K(EKeys::Down))-int(K(EKeys::W)||K(EKeys::Up));
    if(AdvanceRow){A.Row=(A.Row+AdvanceRow+A.Lines())%A.Lines();A.Slide=-1;A.Delay=0.;}
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    for(int I=0;I<(A.Tab==8?BookSize:Count199());I++)if(K(Keys[I])||(A.Tab==0&&Code==FacePick104+I)){
        if(A.Tab==8){A.Row=FMath::Min(I,BookSize-1);}
        else if(A.Look.Cast()!=I){A.Mark();A.Look.Dress(I);A.Slide=-1;A.MessageLeft=0.;A.Flash=.12;}
    }
    if(A.Tab==8){
        if(InRange(Code,Pick,BookSize))A.Row=Code-Pick;
        if(InRange(Code,Put,BookSize))A.Row=Code-Put;
        if(InRange(Code,Recall,BookSize))A.Row=Code-Recall;
        A.Slot=A.Row;
        auto& Store=Options.Profile102;
        if(InRange(Code,Put,BookSize)||K(EKeys::K)){
            if(Store.bHas[A.Slot]&&(A.Hot!=A.Slot||A.MessageLeft<=0)){
                A.Info(TEXT("再按一次存入，替换这里的造型"),2.8);A.Hot=A.Slot;
            }else{
                const bool Ok=Store.Save(A.Look,A.Slot);
                A.Info(Ok?TEXT("造型已单独存放"):TEXT("写入失败，请检查可用空间"));
                A.Hot=-1;
                THAMES_EVENT96(Display,TEXT("C102 slot write=%d ok=%d key=%08X"),A.Slot,int(Ok),A.Look.Key());
            }
        }else if(InRange(Code,Recall,BookSize)||K(EKeys::J)){
            A.Hot=-1;
            if(Store.bHas[A.Slot]){
                A.Mark();A.Look=Store.Saved[A.Slot];A.Info(TEXT("已载入造型，按回车确认使用"));
                THAMES_EVENT96(Display,TEXT("C102 slot read=%d key=%08X"),A.Slot,A.Look.Key());
            }else A.Info(TEXT("这里还没有存样"));
        }
    }else{
        if(InRange(Code,Focus,9))A.Row=Code-Focus;
        if(InRange(Code,Before,9))A.Row=Code-Before;
        if(InRange(Code,After,9))A.Row=Code-After;
        if(InRange(Code,CurveBar,9)){A.Mark();A.Row=A.Slide=Code-CurveBar;}
        const int J0=A.Field();
        if(InRange(Code,Swatches,16)&&Palette(J0))A.Apply(J0,Code-Swatches);
        const int Delta=int(K(EKeys::D)||K(EKeys::Right)||InRange(Code,After,9))-int(K(EKeys::A)||K(EKeys::Left)||InRange(Code,Before,9));
        const int Held=int(H(EKeys::D)||H(EKeys::Right))-int(H(EKeys::A)||H(EKeys::Left));
        if(Delta)A.Delay=.38;
        else if(!Held){A.Delay=0.;A.Step=0;}
        const bool Repeat=!Delta&&Held&&((A.Delay-=Dt)<=0.);
        if(Repeat)A.Delay=J0>=Width?.051:.19;
        if(Delta||Repeat){
            const int Sign=Delta?Delta:Held;
            if(A.CastGlass&&A.Tab==0&&A.Row==0&&J0==Sex){
                A.Mark();A.Look.Dress((A.Look.Cast()+Sign+Count199())%Count199());
            }else if(J0>=Width)A.Apply(J0,A.Look[J0]+Sign*(Shift?10:2));
            else A.Apply(J0,(A.Look[J0]+Sign+Max(J0)+1)%(Max(J0)+1));
        }
        if(A.Slide>=0&&UI.bCursor){
            const double T=FMath::Clamp((UI.Pointer.X-Rail)/Span,0.,1.);
            A.Apply(A.Field(),FMath::RoundToInt(200.*T)-100);
        }
    }
    const bool Button=H(EKeys::LeftMouseButton);
    if(!Button){A.Slide=-1;A.Dragging=false;}
    if(LeftClick&&!Code&&UI.bCursor&&UI.Pointer.X>Left+Wide&&A.Slide<0){
        A.Click=UI.Pointer;A.Dragging=true;
    }
    if(A.Dragging&&Button&&UI.bCursor){
        const FVector2D Move=UI.Pointer-A.Click;
        A.Aim-=Move.X*.41;A.TargetPitch=FMath::Clamp(A.TargetPitch+Move.Y*.16,-21.,23.);
        A.Click=UI.Pointer;
    }
    A.Aim+=Dt*94.*(int(H(EKeys::E))-int(H(EKeys::Q)));
    A.Lens=FMath::Clamp(A.Lens+.104*(int(K(EKeys::MouseScrollUp)||K(EKeys::Equals))-int(K(EKeys::MouseScrollDown)||K(EKeys::Hyphen))),-.23,1.186);
}
void AThamesWalker::PoseFolio102(APlayerController* PC,float Dt)
{
    auto& F=Folio102;
    F.Age+=Dt;F.Since+=Dt;F.MessageLeft-=Dt;F.Flash-=Dt;
    if(F.NeedsStage){
        if(!Life.Rig.Bike.Ready())return;
        for(int I=0;I<6;++I)F.Bay.Exhibit.Assets[I]=Life.Rig.Bike.Assets[I];
        F.Bay.Stage(this);F.Lamps();if(F.Bay.Mat.IsValid())F.Bay.Mat->SetVisibility(false);
        F.NeedsStage=!F.Bay.Plinth.IsValid();
        if(F.NeedsStage)return;
    }
    const auto Rate=UI.bReduced100?1.:1.-FMath::Exp(-18.*Dt);
    F.Angle+=Rate*FMath::FindDeltaAngleDegrees(F.Angle,F.Aim);
    F.Pitch+=Rate*(F.TargetPitch-F.Pitch);F.Zoom+=Rate*(F.Lens-F.Zoom);
    if(Transit199Fitting(Dt)){
        if(!F.bPrepared&&FittingReady104()){
            F.bPrepared=true;
            if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        return;
    }
    if(!F.Model.Fit(this,F.Look))return;
    if(!F.bPrepared||F.Model.MeshKey!=uint32(F.Key)){
        F.Model.Shade(true);F.Since=0.;F.Key=static_cast<int32>(F.Model.MeshKey);
        if(!F.bPrepared&&PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        F.bPrepared=true;
        THAMES_EVENT96(Display,TEXT("C102 model sex=%d face=%d style=%d cut=%d fit=%d legs=%d shoes=%d joints=%d tri=%d key=%08X"),
            int(F.Look.Female()),F.Look[ThamesAtelier102::Face],F.Look.Cast(),F.Look[ThamesAtelier102::Hair],F.Look[ThamesAtelier102::Shell],
            F.Look[ThamesAtelier102::Legs],F.Look[ThamesAtelier102::Boots],F.Model.Leader()->GetNumBones(),F.Model.Triangles(),F.Look.Key());
    }
    const bool RestPhoto=F.CastGlass&&F.Strip&&F.Pose==0&&!F.Hold;
    if(!RestPhoto){
        auto& R=F.Preview;
        auto& B=R.Bike;
        if(F.PoseWas!=F.Pose){
            if(B.Active&&F.Pose!=3)B.Hide(false);
            if((F.PoseWas==3)!=(F.Pose==3))R.bWasVisible=false;
            F.PoseWas=F.Pose;
        }
        R.StudioSpeed=F.Pose==1?163.f:F.Pose==2?415.f:0.f;
        R.LowPose=F.Hold?FMath::Clamp(float(R.LowPose+Dt*6.),0.f,1.f):FMath::Max(0.f,R.LowPose-Dt*5.f);
        B.Active=F.Pose==3;
        if(B.Active){
            for(int i=0;i<6;++i)B.Assets[i]=F.Bay.Exhibit.Assets[i];
            B.Heading=180.+F.Angle;B.Drive.model99=F.Bay.Exhibit.Drive.model99;
            // Preview is always moving; no CycleMotion step runs in the studio.
            B.Speed=594.;B.bPedal=true;B.Effort=.45;B.Support=0.;
            B.CrankAngle=FMath::Fmod(B.CrankAngle+6.73*Dt,2.*PI);
            B.Wheel=FMath::Fmod(B.Wheel+17.1*Dt,2.*PI);
            B.Draw(this,F.Bay.Base,true,true);
        }
        R.LastYaw=float(180.+F.Angle);
        R.Present(F.Model,F.Bay.Base,R.LastYaw,R.StudioSpeed,Dt,0.,0.,false);
        return;
    }
    F.Preview.Bike.Hide(false);F.Preview.Bike.Active=false;
    F.PoseWas=-1;F.Preview.bWasVisible=false;
    auto* C=F.Model.Leader();
    F.Preview.Body=C;F.Preview.bWoman=F.Model.Last.Female();F.Preview.bEye=false;
    F.Preview.bLongCoat102=F.Model.Last[ThamesAtelier102::Shell]==4;
    namespace J=ThamesStudio102;
    const FVector* Bind=J::Rest(F.Model.Last.Female());
    for(int i=0;i<J::Count;++i){
        const int ParentIndex=J::Parent[i];
        C->BoneSpaceTransforms[i]=FTransform(Bind[i]-(ParentIndex<0?FVector::ZeroVector:Bind[ParentIndex]));
    }
    // Bind-pose comparison booth alone. Natural blink remains active for the player.
    const double Blink=0.;
    F.Model.LastBlink+=Dt;F.Model.Expression(float(Blink),.081f,0.f,0.f);
    C->SetWorldLocationAndRotation(F.Bay.Base,FRotator(0.,90.+F.Angle,0.));
    F.Model.FinishPose();F.Model.Show(true);
}
void AThamesWalker::ViewFolio102(FMinimalViewInfo& Out)const
{
    const auto& F=Folio102;
    const bool Female=F.Look.Female();
    const double Z=F.Zoom;
    const double FollowHeight=FMath::Lerp(F.Pose==3?77.:(Female?83.:89.),F.Pose==3?(Female?136.5:146.5):(Female?154.3:165.3),FMath::Clamp(Z*(F.CastGlass?1.11:1.285),.0,1.));
    const double V=FMath::Max(18.,(Female?192.:205.)*FMath::Exp(-1.85*Z));
    // A smooth exponential zoom leaves the head too high if its aim
    // is interpolated linearly. Include the crown and hair at intermediate
    // focal lengths. At macro range honour the intended eye-level crop.
    const double Crest=Female?169.3:181.7;
    const double Far=Female?154.3:165.3;
    double H=F.Pose==3?FollowHeight:FMath::Max(FollowHeight,FMath::Min(Far,Crest-V*.431));
    const double Actual=Transit199Height();
    if(Actual>1.)H=FMath::Lerp(H,Actual,FMath::Clamp((Z-.38)*1.97,0.,1.));
    const double Len=V*2.04+39.;
    const double Focus=F.Strip?0.:FMath::Clamp(520./double(Out.AspectRatio>=1.60?1000.*Out.AspectRatio:1600.),.11,.327);
    const double A=FMath::DegreesToRadians(F.Pitch);
    Out.Location=F.Bay.Base+FVector(-Len*FMath::Cos(A),0.,H+Len*FMath::Sin(A));
    Out.Rotation=FRotator(-F.Pitch,0.,0.);
    Out.FOV=Out.DesiredFOV=2.*FMath::RadiansToDegrees(FMath::Atan(.5*V*Out.AspectRatio/Len));
    Out.OffCenterProjectionOffset=FVector2D(-Focus,0.);
}
void AThamesWalker::PaintFolio102(FThamesInk& D)
{
    using namespace ThamesProof102;
    auto& A=Folio102;
    const double W=D.X,H=D.Y;
    constexpr uint32 Ink=0x252526,Text=0x3D3C39,Faint=0x65635D,Paper=0xF3F0E8,Accent102=0xAD3B21,Fine=0xCAC6BB,Light=0xFFFCF3;
    if(!A.bPrepared){
        D.Box(0,0,W,H,Paper);
        D.Print(TEXT("L O N D O N     /     P O R T R A I T   R O O M"),W*.5,H*.475,13,Accent102,1,true);
        D.Print(TEXT("正在准备摄影室"),W*.5,H*.53,24,Ink,1);
        for(int i=0;i<15;++i)D.Line(W*.5-91+i*13,H*.585,W*.5-91+i*13,H*.585+10,i==int(A.Age*12.)%15?Accent102:Fine,2.);
        return;
    }
    if(A.Strip)return;
    const int Item=A.Field();
    const auto& LookData=A.Look;
    auto Act=[&](int Code,const FString& Label0,double X,double Y,double Width0,bool Toggle=false,int Size=16,int Align=1){
        const bool Over=D.Hot(Code);
        D.Print(Label0,X,Y,Size,Over||Toggle?Accent102:Text,Align,Over||Toggle,false,Width0-5.);
        D.Hit(Code,X-.5*Align*Width0,Y-17,Width0,34);
    };
    auto AngleMark=[&](double X,double Y,int Dir,bool On){
        for(int j:{-1,1})D.Line(X-Dir*2,Y+6*j,X+Dir*3,Y,On?Accent102:Faint,On?2.25f:1.15f);
    };
    // Printed leaf and perforated edge. The rest of the image is the live studio.
    const double Pad=Left+Wide+49.;
    D.Box(0,0,Pad,H,Paper);
    D.Line(Pad-16,0,Pad-16,H,Fine,.8f,.86f);
    D.Line(Pad-13,0,Pad-13,H,Light,1.f,.92f);
    for(int i=0;i<9;i++){
        const double X=Left+4.+i*4.6;
        const double A0=FMath::Sin(i*.4);
        D.Line(X,48.-9.*A0,X,61.+4.*A0,(i==7||i==8)?Accent102:Ink,2.3f);
    }
    D.Print(TEXT("W E S T M I N S T E R      /      S T U D I O"),Left+59,52,12,Text,0,true);
    D.Print(FString::Printf(TEXT("%02d   /   %02d"),A.Tab+1,NPage),Left+Wide,52,14,Faint,2);
    D.Print(A.First?TEXT("伦敦初见"):A.Club?TEXT("我的穿衣镜"):TEXT("旅人肖像"),Left-2,115,41,Ink,0,true);
    D.Print(Gloss[A.Tab],Left+Wide,126,12,Accent102,2,true);
    D.Line(Left,166,Left+Wide,166,Ink,1.45f);
    for(int i=0;i<NPage;i++){
        const double U=Left+Wide*(i+.5)/NPage;
        Act(Section+i,Names[i],U,192,Wide/NPage,i==A.Tab,16);
        if(i==A.Tab)D.Box(U-19,215,38,3,Accent102);
    }
    D.Line(Left,219,Left+Wide,219,Fine);
    for(int i=0;i<A.Lines();i++){
        const bool Selected=A.Row==i;
        if(A.Tab==8){
            const double Y=279.+i*92.;
            const bool Used=Options.Profile102.bHas[i];
            const auto& Profile=Options.Profile102.Saved[i];
            D.Hit(Pick+i,Left,Y-37,Wide,78);
            D.Print(FString::Printf(TEXT("%02d"),i+1),Left,Y,24,Selected?Accent102:Faint,0,Selected);
            if(Used){
                D.Print(Form(Face,Profile[Face]),Left+52,Y-11,17,Ink);
                D.Print(Form(Hair,Profile[Hair])+TEXT("   /   ")+Form(Shell,Profile[Shell]),Left+52,Y+16,13,Faint,0,false,false,184);
                Act(Recall+i,TEXT("载入"),Left+Wide-92,Y,58,true);
            }else D.Print(TEXT("未存放"),Left+52,Y,17,Faint);
            Act(Put+i,Used&&A.Hot==i&&A.MessageLeft>0.?TEXT("确认"):TEXT("存入"),Left+Wide-23,Y,53,Selected);
            D.Line(Left,Y+42.,Left+Wide,Y+42.,Fine);
            continue;
        }
        const int Id=Order[A.Tab][i],Value=LookData[Id],Mid=Value;
        const bool Lit=Selected||D.Hot(Focus+i)||D.Hot(After+i)||D.Hot(Before+i)||D.Hot(CurveBar+i);
        const double Y=Top+RowGap*i;
        D.Hit(Focus+i,Left-14.,Y-26.,Wide+24.,54.);
        if(Selected)D.Box(Left-14.,Y-10.,3.,20.,Accent102);
        D.Print(Label(Id),Left,Y,18,Lit?Ink:Text,0,Selected,false,103.f);
        if(Id>=Width){
            const double Vb=Rail+Span*(100.+Value)*.005;
            D.Line(Rail,Y,Rail+Span,Y,0xA9A598,1.1f);
            for(int j=0;j<11;j++){
                const double L=Rail+Span*j*.1;
                D.Line(L,Y-(j==5?6.:j%5?2.:4.),L,Y+(j==5?6.:j%5?2.:4.),j==5?Ink:0x9E9A8F,.91f);
            }
            D.Line(Rail+Span*.5,Y,Vb,Y,Lit?Accent102:Text,2.5f);
            D.Dot(Vb,Y,Lit?7.4:5.7,Lit?Accent102:Ink);
            D.Dot(Vb,Y,2.,Paper);
            D.Print(Form(Id,Value),Left+Wide,Y,16,Lit?Accent102:Faint,2,Selected);
            D.Hit(CurveBar+i,Rail-11.,Y-23.,Span+22.,46.);
        }else{
            const double MidPoint=Left+Wide-131.;
            FString What=Form(Id,Mid);
            if(Id==Wardrobe){
                FThamesSitter102 Original=LookData;Original.Fit(Value);
                if(Original!=LookData)What+=TEXT("   *");
            }
            const bool Colour=Palette(Id);
            if(Colour){
                const FColor Sample0=Swatch(Id,Mid).ToFColorSRGB();
                const uint32 Tone=uint32(Sample0.R)<<16|uint32(Sample0.G)<<8|uint32(Sample0.B);
                D.Dot(MidPoint-47.,Y,9.,0x9F9B8D);D.Dot(MidPoint-47.,Y,8.2,Tone);
            }
            D.Print(What,MidPoint+(Colour?13.:0.),Y,18,Selected?Accent102:Ink,1,Selected,false,181.f);
            const double X0=Left+Wide-245.,X1=Left+Wide-15.;
            AngleMark(X0,Y,-1,Selected||D.Hot(Before+i));AngleMark(X1,Y,1,Selected||D.Hot(After+i));
            D.Hit(Before+i,X0-24,Y-22,48,44);D.Hit(After+i,X1-24,Y-22,48,44);
        }
        D.Line(Left,Y+RowGap*.5,Left+Wide,Y+RowGap*.5,Selected?0xA89F8D:Fine,.85f);
    }
    if(Palette(Item)){
        const int Count0=Max(Item)+1;
        const double Y=Top+RowGap*(A.Lines()-.5)+31.;
        for(int J=0;J<Count0;++J){
            const uint32 Tone=Swatch(Item,J).ToFColorSRGB().ToPackedARGB()&0xffffff;
            const double U=Left+(J+.5)*Wide/Count0;
            if(J==LookData[Item]||D.Hot(Swatches+J)){D.Dot(U,Y,12.,Ink);D.Dot(U,Y,10.25,Paper);}
            D.Dot(U,Y,8.8,Tone);D.Hit(Swatches+J,U-12,Y-16,24.,32.);
        }
    }
    D.Print(A.MessageLeft>0?A.Message:A.Tab==8?FString(TEXT("K  存入     J  载入     ·     确认后再应用到街上")):FString(GuideLine(Item)),
        Left,795,15,A.MessageLeft>0?Accent102:Faint,0,false,false,Wide);
    Act(UndoCut,TEXT("Z   撤回"),Left,841,80,false,15,0);
    Act(Shuffle,TEXT("R   随机"),Left+105,841,83,false,15,0);
    Act(ResetRow,TEXT("还原这项"),Left+245,841,94,false,15);
    Act(ResetAll,TEXT("恢复全部"),Left+Wide,841,85,false,15,2);
    const double Baseline=H-79.;
    D.Line(Left,Baseline-44.,Left+Wide,Baseline-44.,Ink,1.);
    Act(Discard,A.First?TEXT("Esc   退回首页"):TEXT("Esc   取消"),Left,Baseline,139,false,16,0);
    const uint32 Pen=D.Hot(Finish)?Ink:Accent102;
    D.Print(A.First?TEXT("进入伦敦"):TEXT("确认造型"),Left+Wide-45,Baseline,22,Pen,2,true);
    D.Line(Left+Wide-30.,Baseline,Left+Wide,Baseline,Pen,2.);
    for(int j:{-1,1})D.Line(Left+Wide-9,Baseline+8*j,Left+Wide,Baseline,Pen,2.);
    D.Print(TEXT("ENTER"),Left+Wide-151,Baseline+1.,12,Pen,2,true);
    D.Hit(Finish,Left+Wide-201,Baseline-27,212,52);
    // Quiet film markings stay outside the portrait and keep the active state legible against all lamps.
    if(D.Masks){
        D.Sheet.DrawTexture(D.Masks,Pad*D.S,0.,(W-Pad)*D.S,176.f*D.S,.502f,.502f,.45f,.497f,FThamesInk::Hue(0x171718,.72f));
        D.Sheet.DrawTexture(D.Masks,Pad*D.S,(H-164.)*D.S,(W-Pad)*D.S,164.f*D.S,.502f,.999f,.45f,-.497f,FThamesInk::Hue(0x151519,.85f));
    }
    const double T=Pad+48.;
    auto Optical=[&](int Code,const FString& Label1,double X,double Y,bool On,int Weight=16){
        D.Print(Label1,X,Y,Weight,On||D.Hot(Code)?0xFFE5AC:Light,1,On,false,77);
        if(On)D.Box(X-12.,Y+19.,24.,2.,0xffca8f);
        D.Hit(Code,X-34.,Y-20.,68.,43.);
    };
    // Eight unlabelled portraits are the picker. Never render a biographical field.
    if(A.Tab==0&&Residents199()){
        auto* Atlas=A.Proof104.IsValid()&&A.Proof104->HasLoadCompleted()?
            Cast<UTexture2D>(A.Proof104->GetLoadedAsset()):nullptr;
        const double Size=FMath::Clamp(FMath::Min((H-248.)/8.-9.,(W-Pad)*.074),48.,83.);
        const double Y0=(H-Size*8.-7.*10.)*.5;
        const double X=T+19.;
        for(int I=0;I<8;++I){
            const bool Chosen=I==LookData.Cast(),Hover=D.Hot(FacePick104+I);
            const double Y=Y0+I*(Size+10.);
            if(Atlas)D.Sheet.DrawTexture(Atlas,X*D.S,Y*D.S,Size*D.S,Size*D.S,(I+.008f)/8.f,.008f,.984f/8.f,.984f,
                FLinearColor::White,BLEND_Opaque);
            if(Chosen||Hover){
                const uint32 LineTone=Chosen?0xFFCB80:Light;
                D.Line(X-6,Y-.5,X-6,Y+Size+.5,LineTone,Chosen?3.:1.4);
                for(int J=0;J<2;J++)D.Line(X-6,Y+J*Size,X+1,Y+J*Size,LineTone,1.3);
            }
            D.Print(FString::FromInt(I+1),X-23.,Y+Size*.5,Chosen?17:14,Chosen?0xFFCB80:Light,1,Chosen,true);
            D.Hit(FacePick104+I,X-32.,Y-4.,Size+36.,Size+8.);
        }
    }
    if(Residents199()){
        const TCHAR* Guide104=A.Tab==8?TEXT("1 – 5    选择存样"):
            A.Tab==0?TEXT("1 – 8    切换外观"):A.Tab<5?TEXT("Q / E    旋转预览       F    转过 45°"):TEXT("Y    恢复初始搭配");
        D.Print(Guide104,T,55.,16,Light,0,true);
    }
    for(int j=0;j<3;++j)Optical(Exposure+j,Sky[j],W-220+j*74,52,A.Light==j);
    D.Print(TEXT("L"),W-280,52,12,0xFFE5AC,1,true);
    for(int j=0;j<4;++j)Optical(Still+j,Angles[j],T+67*j+20,H-85,A.View==j);
    for(int j=0;j<4;++j)Optical(Motion+j,Acts[j],W-279+68*j,H-85,A.Pose==j);
    D.Print(TEXT("拖动旋转    /    滚轮缩放       V   取景       L   光线       B   动作       空格   净屏"),T,H-34,14,Light,0,false,false,580.f);
    const TCHAR* Gestures[]={TEXT("G  表情"),TEXT("G  微笑"),TEXT("G  张口"),TEXT("G  合眼"),TEXT("G  组合")};
    Optical(FacePose,Gestures[A.Preview.PoseSelector102%5],W-92,H-34,A.Hold,14);
    if((A.Look.Modern104()&&!A.CastGlass?!FittingReady104():A.Model.Last!=A.Look)||A.bExit)D.Print(TEXT("正在试穿"),W-58,105.,16,Light,2,true);
}
