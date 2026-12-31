#include "ThamesPhone100.h"
#include "ThamesStreetGlass104.h"
#include "ThamesWalker.h"
#include "ThamesMetro.h"
#include "ThamesEvents96.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"

namespace ThamesPocket
{
    static bool InRange(const FThamesMetro* Rail)
    {
        return Rail&&Rail->Step==FThamesMetro::EStep::Car&&
            (Rail->Run==FThamesMetro::ERun::Opening||Rail->Run==FThamesMetro::ERun::At);
    }
}
void AThamesWalker::PocketState100(const TCHAR* Name)const
{
    if(!ThamesEvents96::Active())return;
    const auto& B=Pocket100;
    THAMES_EVENT96(Display,TEXT("PHONE100 %s time=%.3f open=%d app=%d home=%d star=%d card=%d roll=%d preview=%d badges=%d level=%d used=%d stop=%d code=%d pause=%d train=%d hub=%d st=%d run=%d seat=%d third=%d hand=%.3f view=%.2f,%.2f fov=%.1f"),
        Name,TestAge,int(B.Visible),int(B.App),B.HomeAt,UI.Stars.Num(),B.Site,B.Reel.Num(),int(B.Preview),B.Run.Completed,
        B.Run.Number,B.Run.Used,B.Run.Here(),B.Run.Save(),int(B.Suspend),RidingMetro()?int(Metro->Step):-1,
        RidingMetro()?Metro->Hub:-1,RidingMetro()?Metro->Stop:-1,RidingMetro()?int(Metro->Run):-1,
        RidingMetro()?int(Metro->Seated):0,int(Follow96()),B.Motion,Look.Yaw,Look.Pitch,double(GoalFov));
}
void AThamesWalker::PhoneOpen100(APlayerController* PC,bool Show)
{
    using EA=ThamesPocket::EApp;
    auto& B=Pocket100;
    if(Show==B.Visible)return;
    if(Show)
    {
        B.Facing=Look;B.Zoom=GoalFov;
        B.StreetView=Look;B.Orbit=false;B.Dragging=false;
        B.Deck=RidingMetro()&&Metro->Plan;
        if(RidingMetro()){Metro->Plan=false;Metro->MX=0.;Metro->MY=0.;Metro->Action=Metro->Fast=false;}
        B.Visible=true;B.Time=0.;B.Suspend=false;B.Message=0.;B.Pulse=0.;
        B.SeenArrival=ThamesPocket::InRange(Metro.Get());
        B.Traveling=RidingMetro()&&Metro->Run==FThamesMetro::ERun::Road;
        B.OnTrip=RidingMetro();
        if(!Cycling()){Speed=TravelDirection=FVector::ZeroVector;LatchedSpeed=0;}
        PocketRead100();
        PocketAsset104(true);
        PhonePage100(PC,Cycling()?EA::Music:EA::Dial);PocketState100(TEXT("open"));
    }
    else
    {
        if(B.Lens()){Look=B.Facing;GoalFov=float(B.Zoom);}
        if(B.Orbit&&!RidingMetro())Look=B.StreetView;
        B.Orbit=B.Dragging=false;
        if(RidingMetro())Metro->Plan=B.Deck;
        PocketRelease104();B.Local.DelayUntil=0.;B.Local.Aim={};B.Local.Auto=0.;
        B.Visible=false;B.Suspend=false;B.Message=0.;B.Pulse=0.;
        B.App=EA::Dial;B.Help=false;B.FromLens=false;
        UI.Deferred=0;UI.Begin();PointerMode(PC,false);
        PocketPreview100();
        PocketSave100();
        PocketState100(TEXT("close"));
    }
}
void AThamesWalker::PhonePage100(APlayerController* PC,ThamesPocket::EApp Page)
{
    using EA=ThamesPocket::EApp;
    auto& B=Pocket100;
    auto& L=B.Local;
    L.DelayUntil=0.;L.Credits=false;
    const bool WasLens=B.Lens();
    if(B.Lens()&&!ThamesPocket::IsLens(Page))
    {
        Look=B.Facing;GoalFov=float(B.Zoom);
    }
    else if(!B.Lens()&&ThamesPocket::IsLens(Page))
    {
        B.Facing=Look;B.Zoom=GoalFov;
        GoalFov=FMath::Clamp(GoalFov,48.f,82.f);
    }
    if(ThamesPocket::IsLens(Page)){
        if(!WasLens){L.Aim={};L.Auto=0.;L.LastAim=0.;L.Count=B.Time;}
        if(B.App==EA::Archive&&L.ReturnTo==1){Look=L.Pose;GoalFov=L.ShotFov;}
    }
    if(Page!=EA::Print&&Page!=EA::Archive&&(B.App==EA::Print||B.App==EA::Archive))PocketRelease104();
    if(Page==EA::Music){
        B.Music.Enter();
        THAMES_EVENT96(Display,TEXT("R107 open app ride=%d song=%d"),int(Cycling()),B.Music.Chosen+1);
    }
    if(Page==EA::Tiles&&!L.Tiles.Ready)L.Tiles.Start(FPlatformTime::Cycles()^++L.Shuffle);
    if(Page==EA::Pairs&&!L.Pairs.Ready)L.Pairs.Start(FPlatformTime::Cycles()^++L.Shuffle);
    if(Page==EA::Train&&!RidingMetro()&&Metro)
    {
        B.Gate=B.RailGoal!=-1?B.RailGoal:(
            FVector::DistSquared2D(Feet,Metro->Hubs[0].Gate.P)<=FVector::DistSquared2D(Feet,Metro->Hubs[1].Gate.P)?0:1);
    }
    if(Page==EA::Album&&B.App!=EA::Full)B.FromLens=B.Lens();
    if(Page==EA::Places)PocketStreet100(B.Stops.IsValidIndex(B.Place)?B.Stops[B.Place]:-1);
    if(Page==EA::Story&&Watching96>=0&&B.App!=EA::Album)B.Site=Watching96;
    B.App=Page;B.Change=0.;B.Message=0.;B.Help=false;B.Suspend=false;
    if(Page!=EA::Dial&&Page!=EA::Full&&Page!=EA::Print){
        for(int i=0;i<10;++i)if(ThamesPocket::Page104[i]==Page){B.HomeAt=i;break;}
        if(Page==EA::Places&&B.StarOnly)B.HomeAt=11;
    }
    if(Page==EA::Archive||Page==EA::Print)PocketAsset104();
    UI.Deferred=0;UI.Begin();PointerMode(PC,!B.Lens());
    PocketPreview100();
    PocketState100(TEXT("page"));
}
void AThamesWalker::PocketTick100(APlayerController* PC,float Delta)
{
    using EA=ThamesPocket::EApp;
    auto& B=Pocket100;
    if(!B.Visible&&B.Motion<=0.&&!B.Dirty)return;
    B.Motion=UI.bReduced100?(B.OnPage()?1.:0.):FMath::Clamp(B.Motion+Delta*(B.OnPage()?3.57:-4.32),0.,1.);
    B.Finger=FMath::Max(0.,B.Finger-Delta*5.8);
    B.Pulse=FMath::Max(0.,B.Pulse-Delta);
    B.Message=FMath::Max(0.,B.Message-Delta);
    B.Change+=Delta;B.Time+=Delta;
    if(B.Dirty&&(B.IdleSave-=Delta)<=0.)PocketSave100();
    if(!B.Visible)return;
    if((B.OnTrip&&!RidingMetro())||UI.bTitle||bWaiting||bFlying||bInAir||(Cycling()&&B.App!=EA::Music))
    {PhoneOpen100(PC,false);return;}
    const bool Car=RidingMetro()&&Metro->Step==FThamesMetro::EStep::Car;
    const bool At=ThamesPocket::InRange(Metro.Get());
    if(Car&&Metro->Run==FThamesMetro::ERun::Road)B.Traveling=true;
    if(At&&!B.SeenArrival&&B.Traveling)
    {
        B.Suspend=ThamesPocket::Game(B.App);B.Local.DelayUntil=0.;B.Help=false;B.Traveling=false;
        B.Message=0.;B.Finger=0.;
        PocketSave100();PocketState100(TEXT("arrive"));
    }
    if(!At&&B.Suspend){B.Suspend=false;PocketState100(TEXT("depart"));}
    B.SeenArrival=At;
    if(B.Lens()){
        PocketFocus104(Delta);
        if(B.Local.DelayUntil>0.&&B.Time>=B.Local.DelayUntil)PocketExpose104();
    }
    if(!B.Suspend&&B.App==EA::Pairs)B.Local.Pairs.Tick(Delta);
    if(!B.Suspend&&B.App==EA::Tiles)B.Local.Tiles.Pop=FMath::Max(0.f,B.Local.Tiles.Pop-Delta);
}
void AThamesWalker::PocketInput100(APlayerController* PC)
{
    namespace PH=ThamesPocket;
    using EA=ThamesPocket::EApp;
    auto& H=Pocket100;
    auto& L=H.Local;
    auto Key=[PC](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    SampleInterface(PC);
    int Code=UI.Deferred;UI.Deferred=0;
    if(Key(EKeys::LeftMouseButton)&&!H.Lens())Code=UI.Hover;
    if(Code)H.Finger=1.;
    if(!RidingMetro()&&!Cycling()&&Follow96()&&H.OnPage()&&H.App!=EA::Full&&H.App!=EA::Print)
    {
        if(Key(EKeys::LeftMouseButton)&&UI.bCursor&&UI.Pointer.X<UI.Size.X-504.)
        {H.Dragging=true;H.DragAt=UI.Pointer;}
        if(!PC->IsInputKeyDown(EKeys::LeftMouseButton)||!UI.bCursor)H.Dragging=false;
        if(H.Dragging)
        {
            const auto Move=UI.Pointer-H.DragAt;H.DragAt=UI.Pointer;
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw-Move.X*.34);
            Look.Pitch=FMath::Clamp(Look.Pitch-Move.Y*.22,-60.,31.);
            H.Orbit=true;
        }
    }
    else H.Dragging=false;
    if(RidingMetro()){Metro->MX=Metro->MY=0.;Metro->Action=Metro->Fast=false;}
    const bool At=PH::InRange(Metro.Get());
    if((Key(EKeys::E)||Code==PH::Stand)&&At)
    {
        H.Deck=false;PhoneOpen100(PC,false);Metro->bExitPhone100=true;
        PocketState100(TEXT("step_off"));return;
    }
    if(Key(EKeys::O)||Code==PH::Stow){PhoneOpen100(PC,false);return;}
    if(H.App==EA::Dial&&(Key(EKeys::J)||Code==PH::Music107)){
        PhonePage100(PC,EA::Music);return;
    }
    if(H.App==EA::Music){
        if(Code==PH::Back||Code==PH::Home||Key(EKeys::Escape)||Key(EKeys::RightMouseButton)){
            if(Cycling())PhoneOpen100(PC,false);
            else PhonePage100(PC,EA::Dial);
            return;
        }
        auto& Deck107=H.Music;
        const int Prev107=int(Key(EKeys::Left)||Key(EKeys::LeftBracket)||Code==PH::Prev);
        const int Next107=int(Key(EKeys::Right)||Key(EKeys::RightBracket)||Code==PH::Next);
        static const FKey Picks107[]={ EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight };
        int Pick107=(Code>=PH::Record107&&Code<PH::Record107+ThamesRadio107::Count)?Code-PH::Record107:INDEX_NONE;
        for(int J=0;J<ThamesRadio107::Count;++J)if(Key(Picks107[J]))Pick107=J;
        if(Pick107>=0)Deck107.Pick(Pick107);
        else if(Prev107!=Next107)Deck107.Skip(Next107-Prev107);
        else if(Code==PH::Random107||Key(EKeys::R))Deck107.Randomize();
        else if(Key(EKeys::P)||Key(EKeys::Enter)||Key(EKeys::SpaceBar)||Code==PH::Select){
            if(Deck107.bPlay)Deck107.bPlay=false;else Deck107.Enter();
        }else return;
        THAMES_EVENT96(Display,TEXT("R107 select app ride=%d song=%d play=%d shuffle=%d pos=%.3f"),
            int(Cycling()),Deck107.Chosen+1,int(Deck107.bPlay),int(Deck107.bShuffle),Deck107.Position);
        H.Finger=1.;
        return;
    }
    if(Key(EKeys::M)){H.Deck=false;PhoneOpen100(PC,false);ShowPlan(PC,true);return;}
    if(Key(EKeys::P)){H.Site=Watching96>=0?Watching96:H.Site;PhonePage100(PC,EA::Story);return;}
    if(Key(EKeys::Tab)||Code==PH::Apps+2){PhonePage100(PC,EA::Train);return;}
    if((Code==PH::Branch||Key(EKeys::T))&&RidingMetro())
    {
        if(Metro->Step!=FThamesMetro::EStep::Up&&Metro->Step!=FThamesMetro::EStep::Exit)
        {
            const int K=Metro->RideSpeed;
            Metro->RideSpeed=K==1?2:K==2?5:1;
            H.Tell(FString::Printf(TEXT("行车速度    × %d"),Metro->RideSpeed),1.2);
        }
        return;
    }
    const bool Confirm=Key(EKeys::Enter)||Key(EKeys::SpaceBar)||Code==PH::Select;
    if(Code==PH::Home){PhonePage100(PC,EA::Dial);return;}
    if(Key(EKeys::Escape)||Key(EKeys::RightMouseButton)||Code==PH::Back)
    {
        if(L.DelayUntil>0.){L.DelayUntil=0.;H.Tell(TEXT("已取消定时拍摄"));return;}
        if(L.Credits){L.Credits=false;return;}
        if(H.App==EA::Print){PhonePage100(PC,EA::Archive);return;}
        if(H.App==EA::Archive){
            PhonePage100(PC,L.ReturnTo==1?EA::Scan:L.ReturnTo==2?EA::Album:L.ReturnTo==3?EA::Places:EA::Dial);return;
        }
        if(H.Help){H.Help=false;return;}
        if(H.Suspend){H.Suspend=false;return;}
        if(H.App==EA::Dial){PhoneOpen100(PC,false);return;}
        PhonePage100(PC,H.App==EA::Full?EA::Album:H.App==EA::Album&&H.FromLens?EA::Finder:EA::Dial);
        return;
    }
    if(H.Suspend)
    {
        if(Confirm||Code==PH::Resume){H.Suspend=false;PocketState100(TEXT("resume"));}
        return;
    }
    if(Code==PH::Gallery){PhonePage100(PC,EA::Album);return;}
    if(Code==PH::Shoot){PhonePage100(PC,EA::Finder);return;}
    if(H.Lens())
    {
        if(PC->PlayerInput)
        {
            const float K=Options.Sensitivity*FMath::Clamp(Fov/76.f,.27f,1.42f);
            Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+PC->PlayerInput->GetRawKeyValue(EKeys::MouseX)*K);
            Look.Pitch=FMath::Clamp(Look.Pitch+PC->PlayerInput->GetRawKeyValue(EKeys::MouseY)*K,-86.,86.);
        }
        if(Key(EKeys::MouseScrollUp))GoalFov=FMath::Max(20.f,GoalFov-4.f);
        if(Key(EKeys::MouseScrollDown))GoalFov=FMath::Min(103.f,GoalFov+4.f);
        if(Key(EKeys::MiddleMouseButton)||Key(EKeys::One))GoalFov=72.f;
        if(Key(EKeys::Two))GoalFov=39.928f;
        if(Key(EKeys::Three))GoalFov=27.227f;
        if(Key(EKeys::Zero))GoalFov=92.151f;
        if(Key(EKeys::A)){PhonePage100(PC,EA::Album);return;}
        if(Key(EKeys::Q)||Key(EKeys::Seven)){PhonePage100(PC,H.App==EA::Scan?EA::Finder:EA::Scan);return;}
        if(Key(EKeys::G)){L.Lines=!L.Lines;H.Dirty=true;H.IdleSave=.53;PocketLog104(TEXT("grid"));return;}
        if(Key(EKeys::R)&&H.App==EA::Finder){
            L.Delay=L.Delay==0?3:L.Delay==3?5:0;L.DelayUntil=0.;
            H.Tell(L.Delay?FString::Printf(TEXT("%d 秒定时"),L.Delay):FString(TEXT("定时已关")),1.);return;
        }
        if((Key(EKeys::LeftMouseButton)||Key(EKeys::F7)||Confirm)&&!bPendingShot&&H.Change>.14){
            if(H.App==EA::Scan&&!Key(EKeys::F7)){
                PocketFocus104(0.f,true);
                if(L.Aim.Guide<0){
                    H.Tell(RidingMetro()?TEXT("车厢内可拍照，出站后再识景"):InRoom96()?TEXT("走到户外，再对准地标"):TEXT("没有匹配的实景照，换个角度试试"));
                }else PocketView104(PC,L.Aim.Guide,1);
            }
            else if(L.DelayUntil>0.){L.DelayUntil=0.;H.Tell(TEXT("已取消定时拍摄"));}
            else if(L.Delay>0&&H.App==EA::Finder){L.DelayUntil=H.Time+L.Delay;PocketLog104(TEXT("countdown"));}
            else PocketExpose104();
        }
        return;
    }
    static const FKey Numeric[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    int Digit=-1;
    for(int k=0;k<(H.App==EA::Dial?10:5);++k)if(Key(Numeric[k]))Digit=k;
    const bool Left=Key(EKeys::A)||Key(EKeys::Left)||Key(EKeys::MouseScrollUp)||Code==PH::Prev;
    const bool Right=Key(EKeys::D)||Key(EKeys::Right)||Key(EKeys::MouseScrollDown)||Code==PH::Next;
    const bool Up=Key(EKeys::W)||Key(EKeys::Up),Down=Key(EKeys::S)||Key(EKeys::Down);
    const int Direction=int(Right||Down)-int(Left||Up);
    if(Direction||Confirm||Digit!=-1)H.Finger=1.;
    auto Cycle=[Direction](int Value,int N){return (Value+N+Direction)%FMath::Max(1,N);};
    if(H.App==EA::Dial)
    {
        if(Code>=PH::Apps&&Code<PH::Apps+12)Digit=Code-PH::Apps;
        int Pos=PH::DeskSlot104(H.HomeAt);
        if(Up||Down)Pos=(Pos+(Up?8:4))%12;
        else if(Direction)Pos=Cycle(Pos,12);
        H.HomeAt=PH::Desk104[Pos];
        if(Digit!=-1||Confirm){
            const int Chosen=Digit<0?H.HomeAt:Digit;
            if(Chosen==10){H.Deck=false;PhoneOpen100(PC,false);ShowPlan(PC,true);return;}
            if(Chosen==9){
                const FVector Here=MapPosition();
                int Best=INDEX_NONE;double Dist=1.e20;
                for(const auto& R:PH::StreetPhotos104)if(const double Away=R.From(Here);Away<Dist){Best=R.Id;Dist=Away;}
                PocketView104(PC,Best,0);return;
            }
            if(Chosen==11||Chosen==3){H.StarOnly=Chosen==11;H.Stops.Reset();}
            PhonePage100(PC,PH::Page104[Chosen]);
        }
        return;
    }
    if(H.App==EA::Pairs){
        auto& Puzzle=L.Pairs;
        if(Code==PH::Send||Key(EKeys::R)||(Confirm&&Puzzle.Won())){Puzzle.Start(FPlatformTime::Cycles()^++L.Shuffle);return;}
        if(Up||Down)Puzzle.Cursor=(Puzzle.Cursor+(Up?8:4))%12;
        else if(Direction)Puzzle.Cursor=Cycle(Puzzle.Cursor,12);
        const int Chosen=Code>=PH::Pair104&&Code<PH::Pair104+12?Code-PH::Pair104:Confirm?Puzzle.Cursor:-1;
        if(Puzzle.Pick(Chosen)){
            if(Puzzle.Won()){H.Dirty=true;H.IdleSave=.5;}
            PocketLog104(Puzzle.Won()?TEXT("matched"):TEXT("turn"));
        }
        return;
    }
    if(H.App==EA::Tiles){
        auto& Puzzle=L.Tiles;
        if(Code==PH::Send||Key(EKeys::R)||(Confirm&&Puzzle.Finished)){Puzzle.Start(FPlatformTime::Cycles()^++L.Shuffle);return;}
        if(Code==PH::Reroll||Key(EKeys::BackSpace)){if(Puzzle.Reverse())PocketLog104(TEXT("undo"));return;}
        const int Which=Code>=PH::Arrow104&&Code<PH::Arrow104+4?Code-PH::Arrow104:Up?2:Down?3:Left?0:Right?1:-1;
        if(Puzzle.Move(Which)){H.Dirty=true;H.IdleSave=.71;PocketLog104(TEXT("slide"));}
        return;
    }
    if(H.App==EA::Archive||H.App==EA::Print){
        if(Key(EKeys::I)||Code==PH::Author104){
            if(H.App==EA::Print)PhonePage100(PC,EA::Archive);
            L.Credits=!L.Credits;return;
        }
        if(L.Credits){if(Confirm)L.Credits=false;return;}
        if(Key(EKeys::G)||Code==PH::Collect104){
            if(L.Seen.IsEmpty()){H.Tell(TEXT("先用识景对准一处地标，点按快门留下足迹"));return;}
            if(L.Stamps){PocketView104(PC,L.Selected,L.ReturnTo);return;}
            L.Stamps=true;L.Order.Reset();
            for(int32 K=L.Seen.Num()-1;K>=0;--K)L.Order.Add(L.Seen[K]);
            if(!L.Order.Contains(L.Selected)){
                L.Selected=L.Order[0];PocketRelease104();
            }
            PhonePage100(PC,EA::Archive);PocketLog104(TEXT("footprints"));return;
        }
        if(Code==PH::Map||Key(EKeys::R)){
            H.Deck=false;PhoneOpen100(PC,false);ShowPlan(PC,true);FocusPlace(L.Selected,true);return;
        }
        if(Key(EKeys::Q)||Code==PH::Go){PhonePage100(PC,EA::Scan);return;}
        if(Key(EKeys::F)||Code==PH::Pin){PocketPin100(L.Selected);return;}
        if(Direction&&!L.Order.IsEmpty()){
            L.Selected=L.Order[Cycle(L.Order.IndexOfByKey(L.Selected),L.Order.Num())];
            PocketRelease104();PocketAsset104();PocketLog104(TEXT("browse"));return;
        }
        if(Confirm)PhonePage100(PC,H.App==EA::Archive?EA::Print:EA::Archive);
        return;
    }
    if(H.App==EA::Album||H.App==EA::Full)
    {
        if(Key(EKeys::F7)){PhonePage100(PC,EA::Finder);return;}
        if(!H.Reel.IsValidIndex(H.Item))return;
        if(Code==PH::Link104||Key(EKeys::L)){
            if(const auto* Linked=L.Exif.Find(H.Reel[H.Item]))PocketView104(PC,*Linked,2);
            else H.Tell(TEXT("这张照片没有关联实景"));
            return;
        }
        if(Direction){H.Item=Cycle(H.Item,H.Reel.Num());PocketPreview100();return;}
        if(Code==PH::Go||Key(EKeys::G))
        {
            for(int j=0;j<H.Cards.Num();++j)if(H.Cards[j].Print==H.Reel[H.Item])
            {H.Site=j;PhonePage100(PC,EA::Story);return;}
            H.Tell(TEXT("这张是自由拍摄的照片"));return;
        }
        if(Confirm||Key(EKeys::R))PhonePage100(PC,H.App==EA::Album?EA::Full:EA::Album);
        return;
    }
    if(H.App==EA::Train)
    {
        if(!RidingMetro()&&Direction){H.Gate=H.Gate==1?0:1;return;}
        if(Confirm||Code==PH::Go)
        {
            if(RidingMetro()){H.Deck=true;PhoneOpen100(PC,false);return;}
            // The entrance transforms are resident, even when the underground art is streamed out.
            if(!Metro||H.Gate<0||H.Gate>1||Metro->Hubs[H.Gate].Gate.P.IsNearlyZero())
            {H.Tell(TEXT("暂时没有可用站口"));return;}
            H.RailGoal=H.Gate==H.RailGoal?-1:H.Gate;
            if(H.RailGoal!=-1){Watching96=INDEX_NONE;bLegends=true;}
            PocketState100(TEXT("entrance"));
            PhoneOpen100(PC,false);
            Notify(H.RailGoal<0?TEXT("已收起进站指引"):TEXT("罗盘指向闸机    ·    距离为直线距离"),2.);
        }
        return;
    }
    if(H.App==EA::Story)
    {
        if(Direction){H.Site=Cycle(H.Site,H.Cards.Num());PocketPreview100();return;}
        if(Code==PH::Go||Key(EKeys::G))
        {
            const int Found=H.Reel.IndexOfByKey(H.Cards[H.Site].Print);
            if(Found>=0){H.Item=Found;PhonePage100(PC,EA::Album);}
            else H.Tell(TEXT("这一页还没收录照片"));
            return;
        }
        if(Confirm||Key(EKeys::F))
        {
            Watching96=Watching96==H.Site?INDEX_NONE:H.Site;
            Desk96=H.Site;bLegends=true;H.Deck=false;
            PocketState100(TEXT("watch"));
            const bool Keep=RidingMetro();
            if(!Keep)PhoneOpen100(PC,false);
            const FString Text=Watching96<0?TEXT("已收起取景指引"):FString(TEXT("取景指引    /    "))+H.Cards[H.Site].ZH;
            if(Keep)H.Tell(Text);else Notify(Text,2.);
        }
        return;
    }
    if(H.App==EA::Places)
    {
        if(Key(EKeys::G)||Code==PH::Reroll)
        {
            H.StarOnly=!H.StarOnly;PocketStreet100();return;
        }
        if(!H.Stops.Num())return;
        if(Direction){H.Place=Cycle(H.Place,H.Stops.Num());return;}
        if(Code>=PH::Rows&&Code<PH::Rows+H.Stops.Num())H.Place=Code-PH::Rows;
        const int ID=H.Stops[H.Place];
        if(Code==PH::Link104||Key(EKeys::L)){PocketView104(PC,ID,3);return;}
        if(Confirm||Key(EKeys::F)||Code==PH::Pin){PocketPin100(ID);return;}
        if(Code==PH::Map||Key(EKeys::R))
        {
            H.Deck=false;
            PhoneOpen100(PC,false);ShowPlan(PC,true);FocusPlace(ID,true);return;
        }
        return;
    }
    if(H.App!=EA::Post)return;
    auto& Puzzle=H.Run;
    if(Key(EKeys::H)||Code==PH::Options){H.Help=!H.Help;return;}
    if(H.Help){if(Confirm)H.Help=false;return;}
    if(Direction){H.To=Puzzle.Next(H.To,Direction);return;}
    if(Key(EKeys::G)||Code==PH::Hint)
    {
        const int Suggested=Puzzle.Hint();
        if(Suggested>=0){H.To=Suggested;H.Tell(FString(TEXT("试试    /    "))+PH::StopName(Suggested));}
        else if(Puzzle.Won())H.Tell(TEXT("投递成功，按回车开启下一封"));
        else H.Tell(TEXT("这条路不通，可退回上一站"));
        return;
    }
    if(Key(EKeys::BackSpace)||Code==PH::Reroll)
    {
        if(!Puzzle.Back())return;
    }
    else if(Key(EKeys::R)||Code==PH::Send)Puzzle.Used=0;
    else if(Confirm&&Puzzle.Won())
    {
        Puzzle.Number=(Puzzle.Number+1)%ThamesPost100::Count;
        Puzzle.Used=0;
    }
    else
    {
        if(Code>=PH::Rows&&Code<PH::Rows+5)Digit=Code-PH::Rows;
        if(Digit<0&&!Confirm)return;
        const int Dest=Digit>=0?Digit:H.To;
        if(!Puzzle.Choose(Dest))
        {
            H.Tell(Puzzle.Used>=Puzzle.Card().Legs||Puzzle.Next(Puzzle.Here(),1)==Puzzle.Here()?
                   TEXT("余票不合适，请退回上一站"):TEXT("按车票站数走，换线须停维多利亚"));
            return;
        }
    }
    H.To=Puzzle.Next(Puzzle.Here(),1);
    H.Dirty=true;H.IdleSave=.52;H.Message=0.;H.Finger=1.;
    PocketState100(Puzzle.Won()?TEXT("posted"):TEXT("move"));
}
namespace ThamesPost100 {
static_assert(Valid(0),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(1),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(2),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(3),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(4),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(5),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(6),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(7),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(8),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(9),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(10),"Every ticket must have one solution and restore at every station.");
static_assert(Valid(11),"Every ticket must have one solution and restore at every station.");
}
