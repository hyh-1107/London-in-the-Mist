// Local only. Route samples are immutable timetable data, never ticking actors.
// Each broad-phase query visits nearby cells, then a cheap point-in-time lookup.
// No steering, braking, dispatch, occupants, wheels or transforms for a sleeping run.
namespace ThamesStreets
{
static constexpr double Tile104=7800.;
static FIntPoint StreetCell104(const FVector& P)
{
    return FIntPoint(FMath::FloorToInt(P.X/Tile104),FMath::FloorToInt(P.Y/Tile104));
}
static bool Available104(const FThamesLife& Life,const Run& R)
{
    if(!Life.Settings->Shows95(R.Tag))return false;
    if(R.Tag!=1)return true;
    if(Life.Settings->bIsolateCars)return false;
    return !Life.ClosedRoad96||(!R.bLimited104&&Life.ClosedRoad96!=3&&Life.ClosedRoad96!=(R.Stop>=0?1:2));
}
}
void FThamesLife::BuildCatchment104()
{
    RouteCells104.Reset();Active104.Reset();Consider104.Reset();Signs104.Reset();
    Seen104.Reset();Seen104.SetNumZeroed(Runs95.Num());Stamp104=0;Schedule104=-1;
    Probes104=0;DispatchDue104=-1.;Clock104=-1.;PeopleDue104=0.;
    for(int32 Index=0;Index<Runs95.Num();++Index)
    {
        auto& R=Runs95[Index];
        R.Range104.Init();
        FIntPoint Prev(MAX_int32,MAX_int32);
        for(const auto& Point:R.Course)
        {
            const FVector P=FVector(Point);
            R.Range104+=P;
            const auto Key=ThamesStreets::StreetCell104(P);
            if(Key==Prev)continue;
            Prev=Key;
            auto& Part=RouteCells104.FindOrAdd(Key);
            if(Part.IsEmpty()||Part.Last()!=Index)Part.Add(Index);
        }
        if(R.Frame>=0)Signs104.Add(Index);
        R.Sleep104(0.,true);
    }
}
FTransform FThamesLife::ObserveService104(int32 Index)const
{
    const auto& R=Runs95[Index];
    if(R.bAwake104)return R.Body;
    return ThamesStreets::Pose(R,ThamesStreets::Depart104(R,Seconds).Distance,Seconds);
}
void FThamesLife::Dispatch104(const FVector& Eye,double Delta)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_StreetCatchment);
    using namespace ThamesStreets;
    Motors104.Reset();TrafficView104.Reset();
    Watch104=FVector::ZeroVector;Sight104=Eye;
    if(Host.IsValid()){
        if(auto* W=Host->GetWorld()){
            if(auto* PC=W->GetFirstPlayerController())if(PC->PlayerCameraManager)
                Watch104=PC->PlayerCameraManager->GetCameraRotation().Vector();
        }
    }
    const int32 Mask=int32(Settings->Activity95)|(ClosedRoad96<<8)|(int32(Settings->bIsolateCars)<<16);
    const bool Jump=Clock104>=0.&&(Seconds<Clock104-.01||Seconds-Clock104>FMath::Clamp(Delta,0.,.15)+.84);
    const bool Changed=Schedule104!=Mask;
    const bool Query=Changed||Jump||Seconds>=DispatchDue104||FVector::DistSquared(LastWatch104,Eye)>FMath::Square(670.);
    Clock104=Seconds;
    // Remove before drive/yield even on the frame of a map jump or a settings change.
    for(int32 K=Active104.Num()-1;K>=0;--K){
        auto& R=Runs95[Active104[K]];
        if(!R.bAwake104||Jump||(Changed&&!Available104(*this,R))||
            FVector::DistSquared(R.Body.GetLocation(),Eye)>FMath::Square(R.Limit104())){
            if(R.bAwake104)R.Sleep104(Seconds,Jump||Changed);
            Active104.RemoveAt(K,1,EAllowShrinking::No);
        }
    }
    if(Query)
    {
        LastWatch104=Eye;DispatchDue104=Seconds+.23;Schedule104=Mask;
        Consider104.Reset();Probes104=0;
        if(++Stamp104==0){FMemory::Memzero(Seen104.GetData(),Seen104.Num()*sizeof(uint32));++Stamp104;}
        const auto Centre=StreetCell104(Eye);
        // 7 cells reach 546 m, including segment gaps and the outer wake band for vessels.
        for(int32 DX=-7;DX<=7;++DX)for(int32 DY=-7;DY<=7;++DY){
            const auto* Cell=RouteCells104.Find(Centre+FIntPoint(DX,DY));
            if(!Cell)continue;
            for(int32 Index:*Cell){
                if(Seen104[Index]==Stamp104)continue;
                Seen104[Index]=Stamp104;
                auto& R=Runs95[Index];
                if(R.bAwake104||!Available104(*this,R))continue;
                const double Wake=R.Horizon104()+5410.;
                if(R.Range104.ComputeSquaredDistanceToPoint(Eye)>FMath::Square(Wake+190.))continue;
                Consider104.Add(Index);
                ++Probes104;
                if(Jump)R.Phase104=0.;
                const auto At=Sample(R,Depart104(R,Seconds).Distance);
                if(FVector::DistSquared(At,Eye)>FMath::Square(Wake))continue;
                R.bAwake104=true;
                Active104.Add(Index);
            }
        }
    }
    // Deterministic precedence for traffic and stable instance order after swap removals.
    if(Query)Active104.Sort();
    for(int32 N:Active104)if(Runs95[N].Tag==1)Motors104.Add(N);
}
