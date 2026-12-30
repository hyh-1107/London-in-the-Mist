if(P->Metro&&P->Metro->Active())
{
    namespace Rail=ThamesJourney100;
    namespace Guide=ThamesPress100;
    const auto& Trip=*P->Metro;
    const Rail::FSlip Q(Trip);
    const bool Large=Trip.Plan;
    const double Width=Large?837.:698.,Height=Large?234.:101.;
    const double L=(D.X-Width)*.5,R=L+Width,Top=D.Y-Height-23.;
    const double RailY=Top+(Large?113.:55.),Margin=Large?92.:21.;
    auto Ax=[&](double K){return L+Margin+(Width-2.*Margin)*K*.25;};
    const uint32 Navy=Guide::Navy,Paper=Guide::Parchment,Gold=Guide::Gold;
    D.Box(L,Top,Width,Height,Guide::Deep,.966f);
    D.Box(L,Top,4.,Height,Q.Colour);
    const double BadgeY=Top+(Large?36.:28.);
    // Head of the timetable. The enamel line belongs to the actual train being boarded.
    D.Line(L+24,BadgeY-10,L+24,BadgeY+11,Q.Colour,2.8);
    for(int J:{-1,1}){D.Dot(L+24,BadgeY+J*11,4.3,Q.Colour);D.Dot(L+24,BadgeY+J*11,2,Guide::Deep);}
    D.Print(Q.Line,L+41,BadgeY-8,15.8,Q.Colour,0,true);
    D.Print(Q.Direction,L+41,BadgeY+11,13.7,Guide::Oat);
    D.Line(L+148,BadgeY-13,L+148,BadgeY+13,Guide::Line);
    const double Advance=D.Print(Q.Stage,L+168,BadgeY,15,Q.Link||Q.Doors?Gold:Guide::Cold,0,true).X;
    const double StationX=L+181+Advance;
    const double Len=D.Print(Rail::Names[Q.Target],StationX,BadgeY-1,Large?25:21,Paper,0,true,false,170).X;
    const auto RightStart=StationX+Len+11.;
    D.Print(Large?FString(TEXT("往   "))+Q.To:FString(Rail::English[Q.Target]),RightStart,BadgeY+2,15.1,
            Large?Q.Colour:Guide::Oat,0,false,false,FMath::Max(59.,R-162.-RightStart));
    D.Print(Trip.Timing(),R-22,BadgeY,16,Gold,2,true,false,137.);
    if(Large)
    {
        D.Box(L+4,Top+69,Width-4,115,Paper);
        D.Print(TEXT("换线"),Ax(2),RailY-25,13.5,Guide::Teal,1,true);
        D.Print(TEXT("维多利亚线"),(Ax(0)+Ax(1))*.5,RailY-23,14,0x14618D,1,true);
        D.Print(TEXT("区域线"),(Ax(3)+Ax(4))*.5,RailY-23,14,0x08715F,1,true);
    }
    for(int J=0;J<4;++J)
    {
        const uint32 Tint=Large?(J<2?0x086DAB:0x00856B):(J<2?Rail::Victoria:Rail::District);
        const double A=Ax(J),B=Ax(J+1),Tip=Ax(FMath::Clamp(Q.Position,double(J),double(J+1)));
        D.Line(A,RailY,B,RailY,Tint,Large?5.f:2.f,.24f);
        if(Q.Outbound?Tip<B:Tip>A)D.Line(Q.Outbound?Tip:A,RailY,Q.Outbound?B:Tip,RailY,Tint,Large?4.8:2.);
        if(Large&&!Q.Exit){
            const double K=Ax(J+.5),Way100=Q.Outbound?1.:-1.;
            D.Line(K-4.*Way100,RailY-4.,K+3.*Way100,RailY,Paper,1.7);
            D.Line(K-4.*Way100,RailY+4.,K+3.*Way100,RailY,Paper,1.7);
        }
    }
    const uint32 Bg=Large?Paper:Guide::Deep;
    for(int J=0;J<5;++J)
    {
        const bool Active=J==Q.Target;
        const double Radius=Large?(J==2?9.2:6.9):(J==2?4.6:3.3);
        D.Dot(Ax(J),RailY,Radius+1.25,Bg);
        D.Dot(Ax(J),RailY,Radius,Large?Guide::Navy:J<2?Rail::Victoria:J>2?Rail::District:Paper);
        D.Dot(Ax(J),RailY,Radius*(J==2?.62:.5),Bg);
        if(Large)
        {
            D.Print(Rail::Names[J],Ax(J),RailY+27.,17.6,Active?Navy:0x294C54,1,Active,false,151.);
            D.Print(Rail::English[J],Ax(J),RailY+48.,13.6,Active?Navy:0x50636D,1,Active,false,146.);
            if(Active)D.Box(Ax(J)-30.,Top+180,60,4.,0xD78B18);
        }
    }
    const double Pin=Large?7.7:5.4;
    D.Dot(Ax(Q.Position),RailY,Pin+2.6,Navy);D.Dot(Ax(Q.Position),RailY,Pin,Gold);
    D.Dot(Ax(Q.Position),RailY,Pin*.42,Navy);
    const double Row=Top+Height-(Large?24.:21.);
    FString Status=Trip.Status();double X=L+20.;
    if(Status.RemoveFromStart(TEXT("E  "))){
        D.Box(X,Row-12,26,24,Gold);D.Print(TEXT("E"),X+13,Row,14,Navy,1,true);X+=36.;
    }
    D.Print(Status,X,Row,15.8,Paper,0,false,false,R-X-(Q.Exit?175.:263.));
    if(!Q.Exit)Guide::Foot(D,R-245,Row,TEXT("T"),*FString::Printf(TEXT("%d×"),Trip.RideSpeed));
    Guide::Foot(D,R-170,Row,TEXT("Tab"),Large?TEXT("收起"):TEXT("线路"));
    Guide::Foot(D,R-73,Row,TEXT("M"),TEXT("地图"));
    return;
}
