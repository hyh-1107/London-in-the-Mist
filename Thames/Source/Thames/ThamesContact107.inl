// The render set and the static query tree are separate. Do not edit the mapped file:
// a release and every normal street query keep using the same original triangle tree.
void AThamesWalker::RaceContacts107(uint8 Active)
{
    struct FPlaced107 {uint32 Row; const char* Mesh; int32 X,Y,Z; uint8 Bits; int32 Radius;};
    static const FPlaced107 Sites[]={
#include "ThamesDeckSites107.inl"
    };
    Unpark107=-1.f;
    if(!Active&&RoadMask107){
        // Do not put the car back over a player who stopped exactly where it parked.
        for(const auto& S:Sites)if((RoadMask107&S.Bits)&&FMath::Abs(Feet.Z-S.Z)<(S.Radius>500?505.:265.)&&
            FVector::DistSquared2D(Feet,FVector(S.X,S.Y,S.Z))<double(S.Radius*S.Radius)){
            Unpark107=.32f;
            return;
        }
    }
    RoadMask107=Active;
    if(Active)Chart100();
    if(Deck100&&Deck100->Index.root){
        auto& View107=Deck100->Index;
        auto& DeckBits107=Deck100->Parking107;
        if(Active&&!View107.parking107){
            DeckBits107.SetNumZeroed(View107.head->ni);
            int32 Matches=0;
            for(const auto& S:Sites){
                if(S.Row>=View107.head->ni)continue;
                const auto& P=View107.sites[S.Row];
                const auto& At=P.x.loc;
                if(P.model>=View107.head->nm||FCStringAnsi::Strncmp(View107.models[P.model].id,S.Mesh,32)!=0||
                   !FVector(At.x,At.y,At.z).Equals(FVector(S.X,S.Y,S.Z),2.))continue;
                DeckBits107[S.Row]=S.Bits;
                ++Matches;
            }
            View107.parking107=DeckBits107.GetData();
            THAMES_EVENT96(Display,TEXT("R107 atlas matches=%d expected=%d"),Matches,int32(UE_ARRAY_COUNT(Sites)));
        }
        View107.race107=Active;
        if(bBatch&&FParse::Param(FCommandLine::Get(),TEXT("THWheelAudit"))){
            auto Street=View107;
            Street.race107=0;
            int32 Count107=0,Old107=0,Changed107=0,Stale107=0;
            for(const auto& S:Sites)if(S.Bits&Active){
                ++Count107;
                const ThamesDeck::V O={float(S.X),float(S.Y),float(S.Z+540)};
                ThamesDeck::Touch A,B;
                if(Street.Trace(O,{0,0,-720},A)&&View107.Closed107(A.instance)){
                    ++Old107;
                    const bool Trace107=View107.Trace(O,{0,0,-720},B);
                    if(Trace107&&View107.Closed107(B.instance))++Stale107;
                    if(!Trace107||A.instance!=B.instance)++Changed107;
                }
            }
            THAMES_EVENT96(Display,TEXT("R107 atlas mask=%u poses=%d hit=%d changed=%d stale=%d"),uint32(Active),Count107,Old107,Changed107,Stale107);
        }
    }
    if(auto* Rules107=GetWorld()->GetSubsystem<UThamesMeadow>())Rules107->SetRaceStreets107(Active);
}
