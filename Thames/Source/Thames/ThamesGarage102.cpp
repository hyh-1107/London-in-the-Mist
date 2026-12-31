#include "ThamesWalker.h"
#include "ThamesVelo102.h"
#include "ThamesEvents96.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"

const TCHAR* FThamesGarage102::Name(int32 I)const{return ThamesCycles102::Item(I).Name;}
const TCHAR* FThamesGarage102::Spec(int32 I)const{return ThamesCycles102::Item(I).Class;}
const TCHAR* FThamesGarage102::Description(int32 I)const{return ThamesCycles102::Item(I).Caption;}
void FThamesGarage102::Fit(int32 Index,int32 Step)
{
    auto& T=Slots[Index];
    switch(Row){
        case 0:T.Colour=(T.Colour+Step+4)%4;break;
        case 1:T.Ratio=(T.Ratio+Step+3)%3;break;
        case 2:T.Response=(T.Response+Step+3)%3;break;
        case 3:T.Damping=(T.Damping+Step+3)%3;break;
        default:break;
    }
}
void AThamesWalker::EnterGarage102()
{
    if(Stay96.Open()||Ride96.Active()||bWaiting||bInAir)return;
    const auto& Ride=Life.Rig.Bike;
    if(!Ride.Ready()){Notify(TEXT("单车正在准备，请稍后再试"));return;}
    auto& G=Garage102;
    G.Release();
    for(int I=0;I<ThamesCycles102::Count;++I)G.Slots[I].Read(Options.Tune102[I]);
    for(int I=0;I<6;++I)G.Exhibit.Assets[I]=Ride.Assets[I];
    G.Energy=Ride.Drive.reserve;
    G.Row=0;G.bClean=G.bDrag=false;G.ResetView();
    G.Base=FVector(Feet.X,Feet.Y,-5590.);
    G.Exhibit.Drive.model99=Options.Bike99;
    G.Exhibit.Active=true;G.Exhibit.CrankAngle=1.05;
    G.Stage(this);
    if(!G.Plinth.IsValid()){G.Release();Notify(TEXT("展台暂未就绪"));return;}
    BeginStay96(ThamesStay96::EPanel::Garage);
    Stay96.Choice=Options.Bike99;
    THAMES_EVENT96(Display,TEXT("C102 garage entry bike=%d mount=%d code=%d position=%s"),Stay96.Choice,int(Cycling()),G.Slots[Stay96.Choice].Code(),*Feet.ToString());
}
void AThamesWalker::LeaveGarage102(bool Save)
{
    auto& G=Garage102;
    const int Selected=FMath::Clamp(Stay96.Choice,0,ThamesCycles102::Count-1);
    if(Save){
        for(int I=0;I<ThamesCycles102::Count;++I)Options.Tune102[I]=G.Slots[I].Code();
        Options.Bike99=Selected;
        if(Cycling()){
            auto& Ride=Life.Rig.Bike;
            const double Yaw=Ride.Heading;
            const double Slope=Ride.Grade;
            const bool Spent=Ride.Drive.spent;
            Ride.Reset();Ride.Heading=Yaw;Ride.Grade=Slope;Ride.Active=true;Ride.CrankAngle=.97;
            Ride.Drive.model99=Selected;Ride.Drive.reserve=G.Energy;Ride.Drive.spent=Spent;
            G.Slots[Selected].Apply(Ride);
        }
        Options.Write();
        Notify(FString::Printf(TEXT("已选用 %s    ·    %s"),G.Name(Selected),Cycling()?TEXT("N  赛事"):TEXT("B  上车")),2.1f);
    }
    THAMES_EVENT96(Display,TEXT("C102 garage exit save=%d bike=%d code=%d real=%d yaw=%.1f zoom=%.2f clean=%d position=%s"),int(Save),Options.Bike99,Options.Tune102[Options.Bike99],Life.Rig.Bike.Drive.model99,G.Angle,G.Zoom,int(G.bClean),*Feet.ToString());
    G.Release();
}
void AThamesWalker::GarageKeys102(APlayerController* PC,float Delta,int32 Code){
    using namespace ThamesUI;
    auto& G=Garage102;auto& Choice=Stay96.Choice;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[PC](FKey K){return PC->IsInputKeyDown(K);};
    if(Press(EKeys::Escape)||Press(EKeys::BackSpace)||Press(EKeys::C)||Code==ClosePage){
        if(G.bClean){G.bClean=false;G.bDrag=false;return;}
        EndStay96(false);return;
    }
    if(Press(EKeys::Enter)||Press(EKeys::E)||Code==ConfirmPage){EndStay96(true);return;}
    if(Press(EKeys::SpaceBar)||Code==Focus102){G.bClean=!G.bClean;G.bDrag=false;return;}
    if(Press(EKeys::R)||Code==Reset102){G.ResetView();G.bDrag=false;return;}
    if(Press(EKeys::Delete)||Code==Reset102+8){G.Slots[Choice]=FThamesTune102();return;}
    const int Step=int(Press(EKeys::D))-int(Press(EKeys::A));
    if(Step)Choice=(Choice+Step+ThamesCycles102::Count)%ThamesCycles102::Count;
    if(Code>=WorkshopAt&&Code<WorkshopAt+ThamesCycles102::Count)Choice=Code-WorkshopAt;
    if(!G.bClean){
        G.Row=(G.Row+4+int(Press(EKeys::S)||Press(EKeys::Tab))-int(Press(EKeys::W)))%4;
        if(Code>=LineAt&&Code<LineAt+4)G.Row=Code-LineAt;
        const int Direction=int(Press(EKeys::X)||Press(EKeys::Period))-int(Press(EKeys::Z)||Press(EKeys::Comma));
        if(Direction)G.Fit(Choice,Direction);
        if(Code>=SwatchAt&&Code<SwatchAt+16){
            G.Row=(Code-SwatchAt)/4;
            const int Val=(Code-SwatchAt)%4;
            auto& S=G.Slots[Choice];
            if(!G.Row)S.Colour=Val;
            else if(Val<=2){if(G.Row==1)S.Ratio=Val;else if(G.Row==2)S.Response=Val;else S.Damping=Val;}
        }
    }
    if(UI.bCursor&&Press(EKeys::LeftMouseButton)&&Code==Spin102){G.Drag=UI.Pointer;G.bDrag=true;}
    if(!Held(EKeys::LeftMouseButton)||!UI.bCursor)G.bDrag=false;
    if(G.bDrag){
        const auto Diff=UI.Pointer-G.Drag;
        G.Drag=UI.Pointer;
        G.Aim-=Diff.X*.41;G.Tilt-=Diff.Y*.12;
    }
    G.Aim+=Delta*112.*(int(Held(EKeys::Right))-int(Held(EKeys::Left)));
    G.Tilt+=Delta*31.*(int(Held(EKeys::Up))-int(Held(EKeys::Down)));
    if(Code==TurnAt||Code==TurnAt+1)G.Aim+=(Code==TurnAt?-45.:45.);
    G.Tilt=FMath::Clamp(G.Tilt,-3.,29.);
    const int StepZoom=int(Press(EKeys::MouseScrollUp)||Press(EKeys::Equals)||Code==ZoomAt+1)-
                           int(Press(EKeys::MouseScrollDown)||Press(EKeys::Hyphen)||Code==ZoomAt);
    G.Focal=FMath::Clamp(G.Focal+StepZoom*.14,-.28,.84);
}
void AThamesWalker::ShowGarage102(float Delta){
    auto& G=Garage102;
    if(!G.Plinth.IsValid())return;
    const auto A=UI.bReduced100?1.:1.-FMath::Exp(-20.*Delta);
    G.Angle+=(G.Aim-G.Angle)*A;
    G.Pitch+=(G.Tilt-G.Pitch)*A;G.Zoom+=(G.Focal-G.Zoom)*A;
    const int I=Stay96.BikeSheet106()?Stay96.Bike106:Stay96.Choice;
    const auto& Fit=G.Slots[I];
    const bool ReSeat=G.Exhibit.Drive.model99!=I;
    G.Exhibit.Drive.model99=I;Fit.Apply(G.Exhibit);if(ReSeat)G.Stage(this);
    G.Exhibit.Heading=90.+G.Angle;
    const int Key=I*108+Fit.Code();
    if(G.Last!=Key){
        G.Last=Key;
        THAMES_EVENT96(Display,TEXT("C102 exhibit model=%d livery=%d ratio=%d response=%d damping=%d pitch=%.3f"),I,Fit.Colour,Fit.Ratio,Fit.Response,Fit.Damping,G.Exhibit.Drive.GearScale99());
    }
    G.Exhibit.Draw(this,G.Base,true,true);
    if(G.Mat.IsValid())G.Mat->SetWorldRotation(FRotator(0.,G.Angle,0.));
}
void AThamesWalker::GarageEye102(FMinimalViewInfo& Out)const{
    const auto& G=Garage102;
    const double Pitch=FMath::DegreesToRadians(G.Pitch),Len=355.;
    const double Focus=G.bClean?0.:Stay96.BikeSheet106()?.322:.291;
    const double Gate=G.bClean?153.:Stay96.BikeSheet106()?184.:178.;
    const double Tall=FMath::Max(1.,double(Out.AspectRatio)/1.84);
    const double F=2.*FMath::RadiansToDegrees(FMath::Atan(Gate*Tall/(Len*(1.+G.Zoom))));
    Out.Location=G.Base+FVector(-Len*FMath::Cos(Pitch),6.,50.+Len*FMath::Sin(Pitch));
    Out.Rotation=FRotator(-G.Pitch,0.,0.);
    Out.FOV=Out.DesiredFOV=float(F);
    Out.OffCenterProjectionOffset=FVector2D(-Focus,0.);
}

void AThamesWalker::PaintGarage102(FThamesInk& D)
{
    using namespace ThamesVelo102;
    namespace H=ThamesUI;
    auto& G=Garage102;
    const int I=FMath::Clamp(Stay96.Choice,0,ThamesCycles102::Count-1);
    const auto& Fit=G.Slots[I];const auto& Bike=G.Exhibit.Drive;
    const auto& Data=LondonRide::Drive::Table102(I);
    const double Y=D.Y*.5-500.,X=63.,Width=411.,Right=D.X-66.;
    const double Mid=D.X*.646,Bottom=D.Y-55.;
    D.Hit(H::Spin102,G.bClean?0.:X+Width+10.,0.,D.X,D.Y);
    if(G.bClean){
        if(Stay96.Time<2.6){
            Shade(D,D.X*.5,D.Y-49.,448.,118.,.54f);
            Cap(D,TEXT("Space   显示车库"),D.X*.5,D.Y-49,17.,Porcelain,1);
        }
        return;
    }
    D.Veil(0x0B0A0C,.96f,767.f);
    D.Veil(0x09090A,.78f,536.f);
    D.Veil(0x070608,.82f,336.f,true);
    D.Veil(0x070608,.48f,269.f,true);
    D.Veil(0x070608,.94f,258.f,true,true);
    D.Veil(0x09090A,.57f,777.f);
    Stamp(D,92,X+17,Y+61,41.,41.,Sun);
    Cap(D,TEXT("L O N D O N      /      C Y C L E   W O R K S"),X+53.,Y+61,14.6,Porcelain,0,true);
    Cap(D,TEXT("我的车库"),X,Y+122.,43.,Porcelain,0,true);
    Type(D,FString::Printf(TEXT("%02d"),I+1),X+Width-76.,Y+125.,22.,Sun);
    Cap(D,TEXT("/ 08"),X+Width,Y+128.,16.3,Smoke,2,true);
    Rule(D,X,Y+167.,Width,1.,.38f);
    for(int K=0;K<ThamesCycles102::Count;++K){
        const double Row=Y+198.+K*50.8;
        const int Id=H::WorkshopAt+K;
        const bool Selected=I==K,Over=D.Hot(Id);
        if(Selected)D.Box(X-16.,Row-13.,2.9,26.,Sun);
        const auto Text=Selected||Over?Sun:Porcelain;
        const int Tile=K<4?44+K:77+K-4;
        Stamp(D,Tile,X+27.,Row,54.,54.,Text,Selected||Over?1.f:.69f);
        Cap(D,G.Name(K),X+80.,Row,Selected?22.6:19.5,Text,0,Selected||Over,176.);
        if(Options.Bike99==K)Cap(D,TEXT("在用"),X+251.,Row+1.,14.,Selected?Sun:Smoke,0,false);
        Cap(D,FString::Printf(TEXT("%.0f"),3.6*LondonRide::Drive::Table102(K).Speed),X+Width-54.,Row,17.2,Text,2,true);
        Cap(D,TEXT("km/h"),X+Width,Row+1.,14.,Selected?Sun:Smoke,2);
        D.Hit(Id,X-17.,Row-24.,Width+24.,49.);
    }
    Rule(D,X,Y+584.,Width,1.,.32f);
    Cap(D,TEXT("车辆调校"),X,Y+623.,20.6,Porcelain,0,true);
    Cap(D,TEXT("Del   恢复原厂"),X+Width,Y+623.,15.,D.Hot(H::Reset102+8)?Sun:Smoke,2);
    D.Hit(H::Reset102+8,X+Width-128,Y+602.,137.,43.);
    const TCHAR* Labels[]={I==0?TEXT("后架包"):TEXT("涂装"),TEXT("齿比"),TEXT("转向"),TEXT("跟随")};
    const TCHAR* Tune[][4]={
        {I==0?TEXT("无"):TEXT("原厂"),TEXT("黄铜"),TEXT("朱红"),TEXT("银灰")},
        {TEXT("爬坡"),TEXT("标准"),TEXT("长距"),TEXT("")},
        {TEXT("舒缓"),TEXT("均衡"),TEXT("灵敏"),TEXT("")},
        {TEXT("柔和"),TEXT("平稳"),TEXT("紧随"),TEXT("")}
    };
    const int Values[]={Fit.Colour,Fit.Ratio,Fit.Response,Fit.Damping};
    for(int R=0;R<4;++R){
        const double Row=Y+673.+R*46.8;
        const bool Active=R==G.Row;
        Cap(D,Labels[R],X,Row,17.,Active?Sun:Smoke,0,Active);
        if(Active)D.Box(X-14.,Row-8.,2.5,16.,Sun);
        D.Hit(H::LineAt+R,X-15.,Row-19,99.,38.);
        const int Count=R?3:4;
        const double Spacing=(Width-79.)/Count;
        for(int K=0;K<Count;++K){
            const int Id=H::SwatchAt+4*R+K;
            const bool Selected=K==Values[R];
            const double At=X+86.+Spacing*(K+.5);
            Cap(D,Tune[R][K],At,Row,16.7,D.Hot(Id)?Sun:Selected?Porcelain:0xAFAEAE,1,Selected);
            if(Selected)D.Box(At-18.,Row+15.,36.,1.6,Active?Sun:Porcelain);
            D.Hit(Id,At-Spacing*.5,Row-22,Spacing-1,44.);
        }
    }
    const TCHAR* Notes[]={I==0?TEXT("后架包只改变外观，不加重量。"):TEXT("切换车架饰面，保留原厂部件。"),
         TEXT("短齿比起步有力，长齿比巡航踏频更低。"),
         TEXT("调整轻点左右键时，前轮转向的快慢。"),
         TEXT("调整追随视角入弯和回正的速度。")};
    Cap(D,Notes[G.Row],X,Y+872.,16.,Smoke,0,false,Width);
    const double A=Mid-376.;
    Shade(D,A+96.,Y+103.,778.,297.,.37f);
    Cap(D,G.Spec(I),A,Y+61.,16.,Sun,0,true);
    Cap(D,G.Name(I),A,Y+121.,49.,Porcelain,0,true,421.);
    Cap(D,G.Description(I),A,Y+178.,18.8,Porcelain,0,false,537.);
    Stamp(D,91,Right-128.,Y+61.,23.,23.,D.Hot(H::Focus102)?Sun:Porcelain);
    Cap(D,TEXT("Space   赏车"),Right,Y+61.,16.7,D.Hot(H::Focus102)?Sun:Porcelain,2,true);
    D.Hit(H::Focus102,Right-153.,Y+32.,167.,57.);
    const double Info=Y+838.;
    Shade(D,Mid,Info+11.,1461.,255.,.71f);
    // Actual tuning inputs, never a fictional score. Launch = full-effort
    // drive coefficient. Range and grip are relative to the neutral baseline.
    auto Figure=[&](int K,const TCHAR* Caption,const FString& Number,const TCHAR* Unit){
        const double Col=A+K*177.;
        Cap(D,Caption,Col,Info-12.,16.,Smoke);
        double W=Type(D,Number,Col,Info+24.,24.,Porcelain);Cap(D,Unit,Col+W+8.,Info+29.,14.,Sun,0,true);
    };
    Figure(0,TEXT("冲刺目标"),FString::Printf(TEXT("%.0f"),Data.Speed*3.6),TEXT("km/h"));
    Figure(1,TEXT("起步推力"),FString::Printf(TEXT("%.0f"),Bike.Launch99()*100.),TEXT("%"));
    Figure(2,TEXT("弯道抓地"),FString::Printf(TEXT("%.0f"),Data.Yaw*100.),TEXT("%"));
    Figure(3,TEXT("干地制动"),FString::Printf(TEXT("%.1f"),Data.Brake),TEXT("m/s²"));
    Figure(4,TEXT("续航系数"),FString::Printf(TEXT("%.0f"),Data.Range*100.),TEXT("%"));
    Rule(D,X,D.Y-99.,Right-X,1.,.32f);
    Ribbon(D,X,Bottom,TEXT("A / D"),TEXT("切车"));
    Ribbon(D,X+138.,Bottom,TEXT("W / S"),TEXT("选项"));
    Ribbon(D,X+279.,Bottom,TEXT("Z / X"),TEXT("调整"));
    Cap(D,TEXT("拖动 / 方向键   旋转      滚轮   缩放"),X+432.,Bottom,16.,Smoke);
    Ribbon(D,X+768.,Bottom,TEXT("R"),TEXT("视角复位"),false,D.Hot(H::Reset102));
    D.Hit(H::Reset102,X+747.,Bottom-29.,163.,56.);
    Ribbon(D,Right-334.,Bottom,TEXT("Esc"),TEXT("取消"),false,D.Hot(H::ClosePage));
    D.Hit(H::ClosePage,Right-362.,Bottom-29.,164.,56.);
    Ribbon(D,Right-147.,Bottom,TEXT("Enter"),TEXT("应用配置"),true);
    D.Hit(H::ConfirmPage,Right-172.,Bottom-31.,195.,60.);
}
