FString FThamesMetro::Prompt()const
{
    int32 Id=0;FVector P;
    if(!Near(Id,P))return FString();
    if(Failed)return TEXT("站内设施暂不可用");
    if(FMath::Abs(P.X)>2.645||P.Y< -3.36)return TEXT("地铁入口    ·    靠近进站闸机");
    if(!Ready)return TEXT("站内设施准备中");
    return Id?TEXT("E    刷卡进站    ·    区域线西行    经维多利亚站换线"):TEXT("E    刷卡进站    ·    维多利亚线北行");
}
FString FThamesMetro::Caption()const
{
    if(Step==EStep::Link)return TEXT("维多利亚   /   Victoria");
    const int32 Index=Run==ERun::Road?Stop+Direction:Stop;
    return FString::Printf(TEXT("%s   /   %s"),Station[Hub][Index],StationEN[Hub][Index]);
}
FString FThamesMetro::Timing()const
{
    // The same local simulation clock drives the service and the panel. It freezes on the city map.
    auto SecondsLeft=[](double Remaining){return FMath::Max(1,FMath::CeilToInt(Remaining));};
    if(Step==EStep::Link)
        return FString::Printf(TEXT("换乘通道   %d m"),SecondsLeft(Middle-Offset));
    if(Step==EStep::Up||Step==EStep::Exit)return TEXT("出口   Way out");
    if(Step==EStep::Down||Step==EStep::Paid||Step==EStep::Tap)return TEXT("前往站台");
    if(Step==EStep::Enter)return TEXT("正在上车");
    if(Step==EStep::Leave)return TEXT("正在下车");
    if(Run==ERun::Road)
        return FString::Printf(TEXT("约 %d 秒到站"),SecondsLeft(TravelRemaining()));
    if(Run==ERun::Approach)
        return FString::Printf(TEXT("约 %d 秒进站"),SecondsLeft(ApproachTime-Clock));
    if(Run==ERun::Opening)return TEXT("正在开门");
    if(Run==ERun::At)
    {
        if(Stop+Direction<0||Stop+Direction>2)return Stop==2?TEXT("本站换乘"):TEXT("地面出口");
        return FString::Printf(TEXT("%d 秒后关门"),SecondsLeft(DwellSeconds()-Clock));
    }
    if(Run==ERun::Closing)return TEXT("正在关门");
    return TEXT("候车");
}
FString FThamesMetro::GuideTo(double TargetX,double TargetY,const TCHAR* Target)const
{
    const double DX=TargetX-X,DY=TargetY-Y;
    const double Angle=FRotator::NormalizeAxis(FMath::RadiansToDegrees(FMath::Atan2(DX,DY))-Aim());
    const TCHAR* Way=FMath::Abs(Angle)<27.?TEXT("前方"):FMath::Abs(Angle)>153.?TEXT("身后"):
        Angle<0.?(Angle< -117.?TEXT("左后方"):Angle< -63.?TEXT("左侧"):TEXT("左前方")):
                 (Angle>117.?TEXT("右后方"):Angle>63.?TEXT("右侧"):TEXT("右前方"));
    return FString::Printf(TEXT("%s    %s  %.1f m"),Target,Way,FMath::Sqrt(DX*DX+DY*DY));
}
FString FThamesMetro::Status()const
{
    const bool End=Stop+Direction<0||Stop+Direction>2;
    if(Step==EStep::Tap)return TEXT("已进站   ·   沿 Trains 标志前往站台");
    if(Step==EStep::Paid)return TEXT("W  走上扶梯    ·    返回闸机可出站");
    if(Step==EStep::Down)return TEXT("扶梯下行    ·    按住 W 加快步伐，到底后直行");
    if(Step==EStep::Exit)return Hub?TEXT("已出闸    ·    沿楼梯直行至桥街"):TEXT("已出闸    ·    沿 Way out 标志上楼");
    if(Step==EStep::Up)return Y<=1.61?TEXT("正在确认出口通行"):TEXT("扶梯上行    ·    按住 W 加快步伐");
    if(Step==EStep::Link)
        return Hub?TEXT("转乘维多利亚线南行，往沃克斯豪尔    ·    W 加快步伐"):TEXT("转乘区域线东行，往威斯敏斯特    ·    W 加快步伐");
    if(Step==EStep::Enter)return TEXT("注意站台间隙    ·    上车后可沿过道走动");
    if(Step==EStep::Leave)return Stop==2?TEXT("请从站台中部进入换乘通道"):Stop==0?TEXT("请从站台中部前往出口"):TEXT("已下车    ·    留意身后车门");
    int32 Car,K;double U;
    const double Centre=Slot(X,Car,K,U),OffsetX=FMath::Abs(Centre-X);
    const bool Narrow=!Hub&&FMath::Abs(Hubs[Hub].Holes[K])>6.;
    if(Step==EStep::Platform)
    {
        const bool TowardsHall=FMath::Abs(Aim())>103.;
        if(Stop!=1&&(End||TowardsHall||Y<Wall(Hub)-.18))
        {
            const TCHAR* Way=Stop==2?(Hub?TEXT("换乘维多利亚线"):TEXT("换乘区域线")):TEXT("出口  Way out");
            if(FMath::Abs(X)>2.20)return GuideTo(0.,FMath::Max(Y,Wall(Hub)+1.08),Way);
            if(TowardsHall)return FString::Printf(TEXT("向前走    ·    %s"),Way);
            if(End||Y<Wall(Hub)-.18)return GuideTo(0.,Apron,Way);
        }
        if(Run==ERun::Approach)return TEXT("请在黄线后候车    ·    列车停稳后再上车");
        if(Run==ERun::Opening)return TEXT("请先下后上");
        if(Run==ERun::Closing)return TEXT("请勿靠近车门    ·    等候下一班车");
        if(Run==ERun::At&&!End)
        {
            if(OffsetX<2.379&&Y>=Edge(Hub)-1.99)
                return FString::Printf(TEXT("E  上车    ·    下一站  %s"),Station[Hub][Stop+Direction]);
            return GuideTo(Centre,Edge(Hub)-.85,TEXT("最近的车门"));
        }
        return TEXT("请在站台等候下一班车");
    }
    if(Run==ERun::Opening)return TEXT("列车已停稳    ·    请留意站台间隙");
    if(Run==ERun::Closing)return TEXT("请站稳扶好");
    if(Seated)return Run==ERun::At&&End?TEXT("E  起身    ·    请前往车门下车"):TEXT("E  起身    ·    O  手机    ·    鼠标环视");
    if(SeatLevel>.025)return TEXT("正在起身");
    if(Run==ERun::At)
    {
        if(OffsetX<(Narrow?.77:1.19))
        {
            if(End)return Stop==0?TEXT("E  下车    ·    前往地面出口"):Hub?TEXT("E  下车    ·    换乘维多利亚线南行"):TEXT("E  下车    ·    换乘区域线东行");
            return TEXT("E  下车    ·    留在车上继续乘坐");
        }
        if(End)return GuideTo(Centre,0.,TEXT("沿过道走到车门旁"));
    }
    if(Run==ERun::Road&&Section-Rolling<145.)
    {
        if(Stop+Direction==2)return Hub?TEXT("到站后换乘维多利亚线南行"):TEXT("到站后换乘区域线东行");
        if(Stop+Direction==0)return TEXT("即将抵达地面出口站    ·    请准备下车");
    }
    if(OffsetX>1.171&&FMath::Abs(U)<6.196)return TEXT("靠近座椅按 E 就座    ·    移动可起身");
    return TEXT("WASD  走动    ·    E  就座    ·    O  手机");
}
FString FThamesMetro::Data()const
{
    FString RailRow=FString::Printf(TEXT("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.2f,%.2f,%d,%d,%d,%.4f,%.4f,%.2f,%.2f,%.2f,%.3f,%d,%d"),
        int(Step),int(Run),Hub,Stop,Direction,X,Y,Z,Eye.Y*.01,Eye.X*.01,Eye.Z*.01,Aim(),Turn,
        int(Ready),int(Failed),int(Seated),Door,Wing,Velocity,Rolling,Section,Progress(),Lamps.Num(),SubgradeFaces.Num());
    if(FParse::Param(FCommandLine::Get(),TEXT("THWayAudit")))
    {
        const FVector Marker=Walker->MapPosition();
        RailRow+=FString::Printf(TEXT(",%d,%d,%d,%d,%.3f,%.3f,%.2f,%.2f,%.3f,%d,%d"),
            int(Walker->bAtlas),int(Plan),int(Walker->UI.bMini),RideSpeed,TrainRate(),TravelRemaining(),
            Marker.Y*.01,Marker.X*.01,Clock,int(Below),Lane);
    }
    return RailRow;
}

