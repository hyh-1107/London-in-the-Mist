// Centralised traversal. A traveller never changes vehicle while the doors are moving.
double FThamesMetro::Slot(double AtX,int32& CarIndex,int32& K,double& LocalX)const
{
    const FHub& U=Hubs[Hub];
    CarIndex=FMath::Clamp(FMath::RoundToInt((AtX-Bias(Hub))/U.Pitch)+3,0,U.Count-1);
    LocalX=AtX-((CarIndex-3)*U.Pitch+Bias(Hub));
    K=0;
    for(int32 J=1;J<U.Holes.Num();++J)
        if(FMath::Abs(LocalX-U.Holes[J])<FMath::Abs(LocalX-U.Holes[K]))K=J;
    return AtX-LocalX+U.Holes[K];
}
void FThamesMetro::Alight()
{
    int32 Car,K;double U;
    bExitPhone100=false;
    GoalX=Slot(X,Car,K,U);
    GoalY=Edge(Hub)-1.12;
    Clock=0.;Chime=0.;Run=ERun::At;Door=1.;Seated=false;
    Enter(EStep::Leave);
}
void FThamesMetro::AtPlatform(double dt)
{
    const auto M=Motion(dt);
    const auto& U=Hubs[Hub];
    const double EdgeY=Edge(Hub);
    const double WallY=Wall(Hub);
    double End=Hub?55.5:70.;
    double TX=FMath::Clamp(X+M.X,-End,End);
    double TY=FMath::Min(EdgeY-.29,Y+M.Y);
    // Platform, portal, stairs and the bench footprints are separate walking bands.
    if(Y<WallY+.34)TX=FMath::Clamp(TX,-2.424,2.424);
    if(FMath::Abs(TX)>2.424)
    {
        double Limit=WallY+.49;
        double B=FMath::Fmod(FMath::Abs(TX),24.);
        if(FMath::Abs(B-12.)<1.37)Limit=WallY+1.025;
        if(Y<Limit-.01&&TY<Limit)TX=X;
        TY=FMath::Max(TY,Limit);
    }
    X=TX;Y=FMath::Max(TY,Apron+(Stop==1?.612:.027));
    if(Stop!=1&&Y<Apron+.336&&(Action||M.Y<-.0001))
    {
        Run=ERun::Off;Door=Rolling=Velocity=0.;GoalX=0;
        if(Stop==0)
        {
            // Up escalator is parallel to the two downward lanes.
            GoalX=-1.712;Offset=0.;Enter(EStep::Up);
        }
        else
        {
            Other=1-Hub;Offset=0.;
            Enter(EStep::Link);
        }
        return;
    }
    int32 Car,K;double LocalX;
    double Centre=Slot(X,Car,K,LocalX);
    const bool Small=!Hub&&FMath::Abs(U.Holes[K])>6.;
    if(Run==ERun::At&&Stop+Direction>=0&&Stop+Direction<=2&&Y>=EdgeY-1.99&&FMath::Abs(X-Centre)<(Action?2.379:Small?.665:1.123))
    {
        const bool Through=Y>EdgeY-.34&&M.Y>.0001&&FMath::Abs(X-Centre)<(Small?.255:.613);
        if(Action||Through)
        {
            Stand=Car;
            GoalX=Centre;GoalY=-.596;
            Clock=0.;Enter(EStep::Enter);
        }
    }
}
void FThamesMetro::InCar(double dt)
{
    int32 I,K;double LocalX;
    const auto& U=Hubs[Hub];
    double Centre=Slot(X,I,K,LocalX);
    const bool MiddleDoor=Hub||FMath::Abs(U.Holes[K])<6.;
    const bool Unload=Run==ERun::At&&FMath::Abs(X-Centre)<(MiddleDoor?1.19:.77);
    // One press while reading: get up and walk to the closest doorway, using the normal aisle constraints.
    if(bExitPhone100){
        if((Run!=ERun::At&&Run!=ERun::Opening)||FMath::Abs(MX)+FMath::Abs(MY)>.1)bExitPhone100=false;
        else{
            if(Seated){Seated=false;Action=false;return;}
            if(SeatLevel>.025)return;
            if(Unload&&FMath::Abs(X-Centre)<.48){Alight();return;}
            Action=false;
        }
    }
    if(Seated)
    {
        if(Action||FMath::Abs(MX)+FMath::Abs(MY)>.1){Seated=false;Action=false;}
        return;
    }
    if(SeatLevel>.025)return;
    if(Action&&Unload){Alight();return;}
    if(Action&&FMath::Abs(X-Centre)>1.171&&FMath::Abs(LocalX)<6.196)
    {
        // Find the actual nearest cushion in a bench bay, including the short bays of the 2009 stock.
        double Target=0.;double Dist=999.;
        for(int32 j=1;j<U.Holes.Num();++j)
        {
            const double a=U.Holes[j-1]+(!Hub&&FMath::Abs(U.Holes[j-1])>6.?.4:U.Half)+.129;
            const double b=U.Holes[j]-(!Hub&&FMath::Abs(U.Holes[j])>6.?.4:U.Half)-.129;
            const int32 Count=int32((b-a)/.465);
            for(int32 k=0;k<Count;++k)
            {
                double p=.5*(a+b)+.465*(k-.5*(Count-1));
                if(FMath::Abs(p-LocalX)<Dist){Dist=FMath::Abs(p-LocalX);Target=p;}
            }
        }
        if(Dist<.451)
        {
            SeatSide=FMath::Abs(Y)>.159?(Y<0?-1:1):(FMath::Abs(Aim())>90.?-1:1);
            FromX=X;FromY=Y;GoalX=X-LocalX+Target;GoalY=SeatSide*(U.Width*.5-.413);
            Seated=true;return;
        }
    }
    auto M=Motion(dt);
    if(bExitPhone100){
        M=FVector2D(FMath::Clamp(Centre-X,-1.74*dt,1.74*dt),0.);
        Aim(M.X>.001?101.:M.X<-.001?-101.:180.,dt*163.);
    }
    const double Limit=Hub?.5*U.Pitch+(U.Count/2)*U.Pitch-.331:.5*U.Pitch-.311;
    const double Base=Hub?0.:Bias(Hub)+(Stand-3)*U.Pitch;
    double TX=Base+FMath::Clamp(X+M.X-Base,-Limit,Limit);
    double TY=Y+M.Y;
    Centre=Slot(TX,I,K,LocalX);
    const bool Narrow=!Hub&&FMath::Abs(U.Holes[K])>6.;
    const bool Clear=FMath::Abs(TX-Centre)<(Narrow?.281:.636);
    const bool Passage=Hub&&FMath::Abs(LocalX)>U.Pitch*.5-.51;
    const double Side=Passage?.424:Clear?(Hub?1.113:1.006):(Hub?.544:.434);
    if(FMath::Abs(Y)>Side+.018&&FMath::Abs(TY)>=Side)
    {
        // Ease into the aisle alongside the curved grab pole instead of clipping through the seat.
        if(FMath::Abs(M.X)<.0001)return;
        TY=Sweep(Y,0.,dt*1.765);TX=X;
    }
    else TY=FMath::Clamp(TY,-Side,Side);
    const double Dist=TX-Centre;
    if(!Narrow&&FMath::Abs(Dist)<.164&&FMath::Abs(TY)<(Hub?.16:.237))
    {
        if(FMath::Abs(M.X)>.001&&FMath::Abs(M.Y)<.001)
        {
            TY=FMath::Sign(Y==0.?-1.:Y)*(Hub?.174:.251);
        }
        else
        {
            const double b=FMath::Sign(Dist==0.?1.:Dist);
            TX=Centre+.176*b;
        }
    }
    X=TX;Y=TY;Stand=I;
    if(Unload&&Y<-.89&&M.Y<-.0001&&Clear)Alight();
}
void FThamesMetro::Slide(double dt)
{
    // Smooth interpolated opening and closure. The train remains interlocked throughout the step.
    const bool ToCar=Step==EStep::Enter;
    const double Time=(ToCar?.28:.224)+FMath::Abs(GoalX-FromX)*.258+FMath::Abs(GoalY-FromY)*.463;
    const double T=Sat(Timer/Time);
    X=Cubic(FromX,GoalX,T*2.03);
    Y=Cubic(FromY,GoalY,(T-.178)/.822);
    if(!ToCar&&FromY>.018&&Y>-.53)
    {
        const double Way=FromX>GoalX?1.:-1.;
        const double Around=.257*Ease(T/.173)*Ease((Y+.53)/.36);
        if(FMath::Abs(X-GoalX)<Around)X=GoalX+Way*Around;
    }
    if(T>=1.)
    {
        Clock=0.;
        Enter(ToCar?EStep::Car:EStep::Platform);
    }
}
void FThamesMetro::LeaveForTravel()
{
    if(!Active())return;
    // Never wait for or teleport through the old ticket hall. The caller owns the new destination.
    Enter(EStep::Street);
    Run=ERun::Off;Other=-1;Plan=false;RideSpeed=1;Seated=HoldSeat=Fast=Action=false;
    SeatLevel=Wing=Door=Chime=GateBeep=Clock=Offset=Section=Rolling=Velocity=0.;
    MX=MY=Hand=Rest=Pace=Tread=Dip=Rate=Turn=0.;
    Walker->bFirst=true;
    if(Ready){Arrange();Lights();}
    Subgrade(false);
}
void FThamesMetro::CloseTrip()
{
    FVector P;
    if(!HasFloor(Hub,P))return;
    auto& W=*Walker;
    W.Feet=W.Body=W.LastGood=P;
    W.SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
    W.CurrentEye=P.Z+W.EyeHeight;
    W.Look.Yaw=FRotator::NormalizeAxis(Aim()+Hubs[Hub].Gate.A);
    W.AvatarYaw=W.Look.Yaw;W.LastGoodView=W.Look;
    W.bFirst=true;W.Speed=W.TravelDirection=FVector::ZeroVector;
    W.Lead=W.Trail=W.CameraPosition=P+FVector(0,0,W.EyeHeight);
    W.Notify(Hub?TEXT("威斯敏斯特站    ·    沿 Way out 上楼到桥街"):TEXT("沃克斯豪尔站    ·    沿 Way out 出站"));
    Run=ERun::Off;Wing=0.;Door=0.;Velocity=0.;Other=-1;RideSpeed=1;Enter(EStep::Street);
}

bool FThamesMetro::IsPaused()const{return Walker->bHelp||Walker->bAtlas||Walker->UI.bTitle||Walker->LensDial>=0;}
void FThamesMetro::Sim(double Seconds)
{
    if(!Active()||!Ready)return;
    if(Step!=EStep::Car)bExitPhone100=false;
    if(IsPaused())
    {Action=false;MX=MY=0.;return;}
    const double Duration=Seconds;
    double Travelled=0.;
    while(Seconds>0.000001&&Active())
    {
        const double dt=FMath::Min(Seconds,.019);
        Seconds-=dt;
        GateBeep=FMath::Max(0.,GateBeep-dt);Chime=FMath::Max(0.,Chime-dt);
        Timer+=dt;
        const FHub& U=Hubs[Hub];
        if(Run!=ERun::Off)TrainTime(dt);
        const FVector2D Start(X,Y);
        const auto Before=Step;
        switch(Step)
        {
        case EStep::Tap:
            {
                const double Length=1.38+.38*FMath::Abs(FromY);
                X=Cubic(FromX,GoalX,Timer/.519);
                Y=Cubic(FromY,1.355,(Timer-.284)/Length);
                Wing=Ease(Timer/.452)*(1.-Ease((Timer-Length-.182)/.496));
                Aim(0.,dt*157.);
                if(Timer>=Length+.68){Wing=0.;Enter(EStep::Paid);}
                break;
            }
        case EStep::Paid:
            {
                const auto M=Motion(dt);
                X=FMath::Clamp(X+M.X,-2.306,2.306);
                Y=FMath::Clamp(Y+M.Y,1.169,1.739);
                if((Action&&FMath::Abs(Aim())>105.)||(Y<=1.17&&M.Y<0.))
                {
                    Lane=FMath::Clamp(FMath::RoundToInt(X/GateSpacing)+2,0,4);
                    GoalX=(Lane-2)*GateSpacing;GateBeep=.193;
                    Enter(EStep::Exit);
                }
                else if(Action||Y>1.699)
                {
                    GoalX=X>.969?1.712:0.;
                    Enter(EStep::Down);
                }
                break;
            }
        case EStep::Down:
            {
                const double Landing=U.Start+U.Run+Toe;
                const double Speed=MY>0?(Fast?3.53:2.16):1.02;
                const double Span=.33+.32*FMath::Abs(GoalX-FromX);
                X=Cubic(FromX,GoalX,Timer/Span);
                Y+=Speed*dt*Ease((Timer-Span*.75)/.42);
                Z=-U.Rise*Sat((Y-U.Start)/U.Run);
                if(FMath::Abs(Aim())<61.)
                {
                    if(Y<U.Start+2.17&&Y>U.Start-1.7&&Walker->Look.Pitch> -27.&&Walker->Look.Pitch<12.)
                        Walker->Look.Pitch=Sweep(Walker->Look.Pitch,-27.,dt*39.);
                    if(Y>Landing-3.161&&Walker->Look.Pitch> -32.&&Walker->Look.Pitch< -4.)
                        Walker->Look.Pitch=Sweep(Walker->Look.Pitch,-4.,dt*34.);
                }
                if(Y>Landing-3.307&&Run==ERun::Off)StopAt(0,true);
                if(Y>=Landing){Y=Apron+Y-Landing;Z=0.;Enter(EStep::Platform);}
                break;
            }
        case EStep::Platform:
            AtPlatform(dt);
            break;
        case EStep::Leave:
        case EStep::Enter:
            if(Step==EStep::Leave)Aim(180.,dt*154.);
            Slide(dt);break;
        case EStep::Car:
            {
                InCar(dt);
                if(Step!=EStep::Car)break;
                if(Seated||SeatLevel>0.)
                {
                    SeatLevel=Sweep(SeatLevel,Seated?1.:0.,dt*1.929);
                    X=Cubic(FromX,GoalX,SeatLevel);Y=Cubic(FromY,GoalY,SeatLevel);
                    if(Seated&&SeatLevel<1.)Aim(SeatSide<0?0.:180.,dt*361.);
                }
                break;
            }
        case EStep::Link:
            {
                const double Speed=FMath::Abs(MY)>.5?(Fast?3.49:2.24):1.085;
                Offset+=Speed*dt;
                X=Cubic(FromX,0.,Offset/3.069);
                Y=Cubic(FromY,Apron,Offset/.887)-Offset;
                Z=(Hub?-1.:1.)*Rise*Sat((Offset-5.)/(Middle-10.));
                if(Offset<3.255)Aim(180.,dt*153.);
                if(Offset>1.61&&Offset<5.83&&FMath::Abs(Aim())>128.&&FMath::Abs(Walker->Look.Pitch)<24.)
                    Walker->Look.Pitch=Sweep(Walker->Look.Pitch,Hub?-23.:21.,dt*35.);
                if(Offset>30.717&&Offset<34.125&&FMath::Abs(Walker->Look.Pitch)<25.)
                    Walker->Look.Pitch=Sweep(Walker->Look.Pitch,-3.,dt*35.);
                if(Offset>=Middle)
                {
                    Hub=Other;Other=-1;
                    X=-X;Y=Apron+Offset-Middle;Z=0.;
                    Walker->Look.Yaw=FRotator::NormalizeAxis(Aim()+180.);
                    StopAt(2,false);Enter(EStep::Platform);
                }
                break;
            }
        case EStep::Up:
            {
                if(Offset<2.9)Aim(180.,dt*174.);
                const double Span=.207+.379*FMath::Abs(GoalX-FromX);
                const double Speed=FMath::Abs(MY)>.5?(Fast?3.53:2.16):1.01;
                Offset+=Speed*dt*Ease((Timer-.719*Span)/.35);
                X=Cubic(FromX,GoalX,Timer/Span);
                Y=U.Start+U.Run+Toe-Offset;
                Z=-U.Rise*Sat((Y-U.Start)/U.Run);
                if(Offset>1.4&&Offset<3.726&&FMath::Abs(Aim())>131.&&Walker->Look.Pitch<13.&&Walker->Look.Pitch>-22.)
                    Walker->Look.Pitch=Sweep(Walker->Look.Pitch,13.,dt*37.);
                if(Y<5.426&&Walker->Look.Pitch<19.&&Walker->Look.Pitch> -5.)
                    Walker->Look.Pitch=Sweep(Walker->Look.Pitch,-5.,dt*24.);
                if(Y<1.599)
                {
                    Y=1.599;
                    FVector Floor;
                    // At Westminster lane 0 points straight at the Bridge Street column.
                    // Lane 1 follows the existing clear stair run without changing collision.
                    Lane=Hub==1?1:0;GoalX=(Lane-2)*GateSpacing;
                    if(HasFloor(Hub,Floor)){GateBeep=.189;Enter(EStep::Exit);}
                    else{Offset=U.Start+U.Run+Toe-Y;GoalX=-1.712;}
                }
                break;
            }
        case EStep::Exit:
            {
                Aim(180.,dt*162.);
                X=Cubic(FromX,GoalX,Timer/.461);
                Y=Cubic(FromY,-1.848,(Timer-.266)/1.677);
                Wing=Ease(Timer/.42)*(1.-Ease((Timer-1.826)/.519));
                if(Timer>2.345)CloseTrip();
                break;
            }
        default:break;
        }
        if(Step==Before&&(!Seated&&SeatLevel<.01))
            Travelled+=FVector2D::Distance(Start,FVector2D(X,Y));
        Action=false;
    }
    Pace=Duration>0.?FMath::Clamp(100.*Travelled/Duration,0.,362.):0.;
    if(Active())SetCamera(Travelled);
    else{MX=MY=0.;Plan=false;Walker->bFirst=true;}
    Arrange();Lights();
}
void FThamesMetro::SetCamera(double Distance)
{
    const auto& U=Hubs[Hub];
    const FFrame* Frame=&U.Gate;
    if(Step==EStep::Platform||Step==EStep::Link)Frame=&U.Stations[Stop];
    if(Step==EStep::Car||Step==EStep::Leave||Step==EStep::Enter)Frame=&CabFrame;
    bool Walk=Step==EStep::Platform||Step==EStep::Car||Step==EStep::Tap||Step==EStep::Paid||Step==EStep::Exit;
    if(Walk)Tread+=FMath::Min(.34,Distance)*7.621;
    const double Height=Walker->EyeHeight*.01-Ease(SeatLevel)*.502;
    const double Joint=Step==EStep::Car?Sat(Velocity/Travel):0.;
    Dip=FMath::Lerp(Dip,Walk&&Distance>.001?.011:0.,.163);
    const double Shift=Joint*.0087*FMath::Sin(.183*Rolling);
    const double Bounce=Joint*.004*FMath::Sin(1.046*Rolling)+Dip*FMath::Sin(Tread);
    Eye=Frame->Place(X,Y+Shift,Z+Height+Bounce);
    Turn=Frame->A;
}


// An entering train can span up to 76 m on either side of the reference door. The station
// transition stays in the straight, enclosed part of the bore, outside the passenger's view.
bool FThamesMetro::Track(int32 Index)const
{
    if(!Active())return Index==0;
    if(Step==EStep::Link)return Index==2;
    if(Run!=ERun::Road)return Index==Stop;
    if(Rolling<165.)return Index==Stop;
    if(Section-Rolling<165.)return Index==Stop+Direction;
    return false;
}
void FThamesMetro::Subgrade(bool Enable)
{
    // Only the local passenger inside a closed Tube must not see submerged landscape
    // skirts and overlapping tide tiles. Keep the actual river and collision in the world.
    // Refresh the view list once the second exit district has streamed in.
    if(!Walker)return;
    const int Area=Active()?Hub*10+(Stop==0?1:0):100;
    if(Enable==Below&&(!Below||Area==LastKind))return;
    auto* PC=Cast<APlayerController>(Walker->GetController());
    if(!PC)return;
    if(Below)
    {
        for(const auto& K:SubgradeFaces)PC->HiddenPrimitiveComponents.RemoveSingleSwap(K);
        SubgradeFaces.Reset();
    }
    if(Enable)
    {
        static const FName Ground(TEXT("Base")),Water(TEXT("Water")),Backdrop(TEXT("Horizon")),Rain(TEXT("Drops"));
        for(TActorIterator<AThamesDistrict> It(Walker->GetWorld());It;++It)
        {
            if(It->Layer!=Ground&&It->Layer!=Water&&It->Layer!=Backdrop&&It->Layer!=Rain)continue;
            TInlineComponentArray<UStaticMeshComponent*> Visible;
            It->GetComponents(Visible);
            for(UStaticMeshComponent* Part:Visible)
            {
                const FBox Box=Part->Bounds.GetBox();
                if(It->Layer==Ground&&(Box.Min.Z> -224.||Box.Max.X< -236000.||Box.Min.X>0.||Box.Max.Y< -210000.||Box.Min.Y>19000.))continue;
                if(It->Layer==Backdrop)
                {
                    if(Box.Max.Z>212.||Box.Min.Z< -245.)continue;
                    bool Tide=false;
                    for(int j=0;j<Part->GetNumMaterials();++j)
                        if(auto* Material=Part->GetMaterial(j))Tide|=Material->GetName().Contains(TEXT("Tide"));
                    if(!Tide)continue;
                }
                if((It->Layer==Rain||It->Layer==Water)&&
                    Box.ComputeSquaredDistanceToPoint(Hubs[0].Gate.P)>31800.*31800.&&
                    Box.ComputeSquaredDistanceToPoint(Hubs[1].Gate.P)>31800.*31800.)continue;
                TWeakObjectPtr<UPrimitiveComponent> Key(Part);
                if(!PC->HiddenPrimitiveComponents.Contains(Key))
                {
                    PC->HiddenPrimitiveComponents.Add(Key);
                    SubgradeFaces.Add(Key);
                }
            }
        }
    }
    Below=Enable;LastKind=Area;
}
void FThamesMetro::Arrange()
{
    Subgrade(true);
    auto Show=[](const FNode& N,bool On)
    {
        if(auto* C=N.Get())if(C->IsVisible()!=On)C->SetVisibility(On,true);
    };
    for(int L=0;L<2;++L)
    {
        bool Here=Active()&&Hub==L;
        const bool Change=Step==EStep::Link;
        const bool Running=Here&&Run!=ERun::Off&&Run!=ERun::Gap;
        const bool Between=Here&&Run==ERun::Road&&Rolling>=165.&&Section-Rolling>=165.;
        int32 Platform=-1;
        for(int j=0;j<3;++j)
        {
            bool On=(!Active()||Here||Change)&&Track(j);
            Show(Rooms[L][j],On);
            if(On)Platform=j;
        }
        for(int j=0;j<2;++j)
        {
            bool On=Here&&!Change&&Platform>=0&&j==(Direction<0?1:0);
            if(On)Boards[L][j]->SetWorldTransform(Hubs[L].Stations[Platform].Transform());
            Show(Boards[L][j],On);
        }
        if(Between)
        {
            const double Phase=Rolling-Section*Ease((Rolling/Section-.3)/.4);
            const double Fit=FMath::Fmod(Section,12.);
            // Do not reverse the sleeper pattern at mid-section. Trim only a fractional 12 m
            // pitch, accumulating the tiny phase correction over the long dark middle section.
            const double Corrected=Rolling-Fit*((Rolling-Phase)/Section);
            Bore[L]->SetWorldTransform(CabFrame.Transform(-RunAxis(L)*Direction*FMath::Fmod(Corrected,12.)));
        }
        Show(Bore[L],Between);
        if(Running)
        {
            Train[L]->SetWorldTransform(CabFrame.Transform());
            for(int s=0;s<2;++s)
                Doors[L][s]->SetRelativeTransform(Local((s?.824:-.824)*Door,-.016*Door));
        }
        Show(Train[L],Running);
        if(!Here&&Active())continue;
        for(int j=0;j<5;++j)for(int s=0;s<2;++s)
        {
            const double Extra=Here&&j==Lane?Wing*.338:0.;
            Blades[L][j][s]->SetRelativeTransform(Local((j-2)*GateSpacing+(s?1.:-1.)*(.176+Extra)));
        }
    }
    Show(Transfer,Step==EStep::Link||(Active()&&Track(2)));
}
void FThamesMetro::Light(int32 i,const FVector& P,float Watts,float Radius,const FLinearColor& Colour)
{
    if(i>=Lamps.Num())Lamps.SetNum(i+1);
    auto* Bulb=Lamps[i].Get();
    if(!Bulb)
    {
        Bulb=NewObject<UPointLightComponent>(Walker,NAME_None,RF_Transient);
        Bulb->SetMobility(EComponentMobility::Movable);
        Bulb->SetAbsolute(true,true,true);
        Bulb->SetIntensityUnits(ELightUnits::Lumens);
        Bulb->SetCastShadows(false);Bulb->SetSourceRadius(19.f);
        Bulb->SetVolumetricScatteringIntensity(0.f);Bulb->SetSpecularScale(.28f);
        Bulb->SetWorldLocation(P);
        Bulb->SetIntensity(Watts);Bulb->SetAttenuationRadius(Radius);Bulb->SetLightColor(Colour,false);
        Bulb->RegisterComponent();Nodes.Add(Bulb);Lamps[i]=Bulb;
    }
    else
    {
        if(!Bulb->GetComponentLocation().Equals(P,.127))Bulb->SetWorldLocation(P);
        if(!FMath::IsNearlyEqual(Bulb->AttenuationRadius,Radius))Bulb->SetAttenuationRadius(Radius);
        if(!FMath::IsNearlyEqual(Bulb->Intensity,Watts,.068f))Bulb->SetIntensity(Watts);
        if(Bulb->LightColor!=Colour.ToFColor(false))Bulb->SetLightColor(Colour,false);
        if(!Bulb->IsVisible())Bulb->SetVisibility(true);
    }
}
void FThamesMetro::Lights()
{
    int n=0;
    const FLinearColor Cool(.871f,.947f,1.f),Ivory(1.f,.953f,.868f),Pearl(.946f,1.f,.973f);
    const auto& U=Hubs[Hub];
    const float Intensity=Walker->Options.Weather==5?.61f:Walker->Options.Weather==4?.776f:1.f;
    auto Add=[&](const FVector& P,float W,float R,const FLinearColor& C)
    {
        const float Cross=float(FVector::Distance(Eye,P));
        const float Weight=float(Ease(1.47-Cross/1670.f));
        if(Weight>.023f&&n<24)Light(n++,P,W*Weight*Intensity,R,C);
    };
    // All fixtures have a fixed origin in their own carriage, platform or overbridge.
    if(Active())
    {
        if(Step==EStep::Car||Step==EStep::Leave||Step==EStep::Enter||Step==EStep::Platform)
        {
            if(Run!=ERun::Off&&Run!=ERun::Gap)
            {
                const double NearX=CabFrame.Project(Eye).X;
                const double Space=U.Pitch/6.;
                const int Nearest=FMath::RoundToInt((NearX-Bias(Hub))/Space);
                for(int j=Nearest-4;j<=Nearest+4;++j)
                {
                    const double Along=Bias(Hub)+Space*j;
                    Add(CabFrame.Place(Along,0.,Hub?2.012:1.871),Hub?137.f:102.f,342.f,Pearl);
                }
            }
        }
        if(Step==EStep::Link||(Track(2)&&Active()))
        {
            for(int j=0;j<10;++j)
            {
                double T=1.657+3.62*j;
                Add(Hubs[0].Stations[2].Place(0.,Apron-T,Rise*Sat((T-5.)/26.)+2.366),271.f,575.f,Cool);
            }
        }
        if(Step==EStep::Up||Step==EStep::Down||Step==EStep::Exit||Step==EStep::Paid||Step==EStep::Tap)
        {
            const double End=U.Start+U.Run;
            for(int j=0;j<10;++j)
            {
                if(j*3.5>U.Run)break;
                const double D=End-.67-3.5*j;
                Add(U.Gate.Place(0.,D,-U.Rise*Sat((D-U.Start)/U.Run)+(Hub?2.623:2.24)),206.f,514.f,Ivory);
            }
        }
        for(int i=0;i<3;++i)
        {
            if(!Track(i))continue;
            const FFrame& St=U.Stations[i];
            const double NearX=St.Project(Eye).X;
            if(FMath::Abs(NearX)>108.)continue;
            for(double T:{-8.726,-5.562})Add(St.Place(0.,T,2.315),221.f,566.f,Pearl);
            const int K=FMath::RoundToInt(NearX/4.);
            for(int j=K-5;j<=K+5;++j)
            {
                if(FMath::Abs(j)>19)continue;
                const double D=4.*j;
                Add(St.Place(D,Hub?-3.122:-3.016,2.324),Hub?423.f:335.f,614.f,Cool);
            }
            for(int j=K-5;j<=K+5;++j)
            {
                if(FMath::Abs(j)>19||j%2)continue;
                Add(St.Place(4.*j,Hub?6.93:1.055,Hub?2.695:2.322),Hub?715.f:214.f,Hub?869.f:612.f,Ivory);
            }
        }
    }
    for(int j=n;j<Lamps.Num();++j)if(auto* C=Lamps[j].Get())if(C->IsVisible())C->SetVisibility(false);
}

