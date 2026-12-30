#include "ThamesHabitat104.h"
#include "ThamesCivic104.h"
#include "ThamesLife.h"
#include "ThamesGrove104.inl"
#include "ThamesEvents96.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Serialization/MemoryReader.h"

namespace Wetland104
{
    constexpr double Side=4400.;
    static FIntPoint Cell(const FVector& V){return FIntPoint(FMath::FloorToInt(V.X/Side),FMath::FloorToInt(V.Y/Side));}
    static double Fold(double T){return T-FMath::FloorToDouble(T);}
    static double Ease(double A,double B,double S){return FMath::SmoothStep(A,B,S);}
    static double Sin(double T){return FMath::Sin(T);}
    static double Cos(double T){return FMath::Cos(T);}
    static double Wave(double Cycles){return Sin(UE_DOUBLE_TWO_PI*Cycles);}
    // Same units, axes, bank mask and phase as the visible TH_Tide surface.
    // The course is fixed in plan. Sampling that phase makes small waterfowl
    // follow crests instead of bobbing on an unrelated oscillator.
    static double TideHeight104(const FVector& P,double Seconds)
    {
        const double E=P.Y*.01,N=P.X*.01;
        const double Mask=FMath::Clamp(FMath::Min(FMath::Min(E+287.,360.-E),FMath::Min(N+910.,468.-N))*.043,0.,1.);
        if(Mask<1.e-5)return 0.;
        const double T=Seconds+1./24.,Twist=.42*Sin(E*.24+N*.135);
        return Mask*(4.7*Sin((E*.378143+N*.925747-1.334*T)*.37445+Twist)
                    +2.7*Sin((E*.803288-N*.59559-.66*T)*.75456+Twist)
                    +2.1*Sin((-E*.46373+N*.885984-.873*T)*.93598+Twist));
    }
    static double Bell(double A,double B,double C,double D,double T){return Ease(A,B,T)*(1.-Ease(C,D,T));}
    static double Yaw(const FVector& U){return FMath::RadiansToDegrees(FMath::Atan2(U.Y,U.X));}
    static double Clockwise(double H,double T,double MaxStep){return H+FMath::Clamp(FMath::FindDeltaAngleDegrees(H,T),-MaxStep,MaxStep);}
    struct FWildlifeBatch104
    {
        FThamesLife& City;
        int32 Start=0,Key=0,Pieces=0;
        double D=0.;
        void Draw(int32 Index,int32 ID,const FVector& P,const FQuat& R,const FVector& Scale)
        {
            auto& C=City.Companies[Start+Index];
            C.bPavement=true;
            C.PavementNearest=FMath::Min(D,C.PavementNearest);
            C.Selection.Add(4000000+Key*32+ID);
            C.Current.Emplace(R,P,Scale);
            ++Pieces;
        }
        void Draw(int32 Index,int32 ID,const FVector& P,const FQuat& R,double Scale)
        {Draw(Index,ID,P,R,FVector(Scale));}
        void Line(int32 ID,const FVector& P,const FVector& Q)
        {
            const FVector U=Q-P;
            if(U.SizeSquared()<.2)return;
            Draw(MLead,ID,P,U.Rotation().Quaternion(),FVector(U.Size()*.01,1.,1.));
        }
    };
}
bool FThamesHabitat104::Open(FThamesLife& Life)
{
    using namespace Wetland104;
    bStudy=FParse::Param(FCommandLine::Get(),TEXT("THNature104"));
    FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Nature104.bin"));
#if WITH_EDITOR
    File=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../build/City104/Nature104.bin"));
#endif
    FPaths::NormalizeFilename(File);
    TUniquePtr<IFileHandle> Handle(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*File));
    if(!Handle||Handle->Size()<64||Handle->Size()>8*1024*1024)return false;
    TArray<uint8> Bytes;Bytes.SetNumUninitialized(int32(Handle->Size()));
    if(!Handle->Read(Bytes.GetData(),Bytes.Num()))return false;
    FMemoryReader Data(Bytes);
    char Magic[4]={};Data.Serialize(Magic,4);
    int32 Version=0,Count=0,N=0;Data<<Version<<Count<<N;
    if(FMemory::Memcmp(Magic,"W104",4)!=0||Version!=1||Count<1||Count>24000||N<Count||N>260000||
        32+20*Count+12*N!=Data.TotalSize())return false;
    uint8 Hash[16]={};Data.Serialize(Hash,16);
    Route.Reserve(N);Animals.Reserve(Count);
    for(int32 K=0;K<Count;K++)
    {
        FSpot A;
        uint8 Size=0;uint16 Pad=0;
        float Speed=0,Phase=0,Twist=0,H=0;
        Data<<A.Kind<<Size<<Pad<<Speed<<Phase<<Twist<<H;
        if(Data.IsError()||Size<1||Size>62||A.Kind>=NumVisits||Route.Num()+Size>N||
           !FMath::IsFinite(Speed+Phase+Twist+H)||Speed<=.36f||Speed>600.f||Phase<0.f||Phase>1.f||H<.41f||H>1.56f||
           ((A.Kind>=VSquirrel && A.Kind!=VRedAdmiral)&&Size<2))return false;
        A.Start=Phase;A.Period=Speed;A.Angle=Twist;A.Magnitude=H;A.First=Route.Num();A.N=Size;
        for(int32 I=0;I<A.N;++I){
            FVector3f P;Data<<P.X<<P.Y<<P.Z;
            if(Data.IsError()||P.ContainsNaN()||P.SizeSquared()>2.e12f)return false;
            A.Centre+=FVector(P);Route.Add(P);
        }
        A.Centre/=double(A.N);
        for(int32 I=A.First;I<Route.Num();I++)A.Radius=FMath::Max(A.Radius,FVector::Distance(A.Centre,FVector(Route[I])));
        if(A.Radius>3800.)return false;
        A.Tag=K;
        Index.FindOrAdd(Cell(A.Centre)).Add(Animals.Add(A));
    }
    if(Data.IsError()||Route.Num()!=N||Data.Tell()!=Data.TotalSize())return false;
    First=Life.Companies.Num();
    static_assert(UE_ARRAY_COUNT(AssetKey)==NumPieces);
    for(int32 I=0;I<NumPieces;++I)
    {
        auto& C=Life.Companies.AddDefaulted_GetRef();
        C.Id=AssetKey[I];
        C.Model=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Thames/StreetThings104/")+C.Id+TEXT(".")+C.Id));
        C.bGull=(I==MGull);
    }
    bActive=true;
    THAMES_EVENT96(Display,TEXT("HABITAT104 loaded=%d marks=%d regions=%d species=%d parts=%d city=%02X%02X%02X%02X"),
        Count,N,Index.Num(),int32(NumVisits),int32(NumPieces),Hash[0],Hash[1],Hash[2],Hash[3]);
    return true;
}
void FThamesHabitat104::Scan(const FVector& Eye)
{
    using namespace Wetland104;
    Nearby.Reset();
    FIntPoint At=Cell(Eye);
    for(int32 X=-3;X<=3;++X)for(int32 Y=-3;Y<=3;++Y)
        if(const auto* Lot=Index.Find(At+FIntPoint(X,Y)))Nearby.Append(*Lot);
    EyeLast=Eye;Cache=Clock+.53;
}
FVector FThamesHabitat104::Position(const FSpot& A,double T)const
{
    if(A.N==1)return A.Centre;
    const double At=FMath::Clamp(T,0.,1.)*(A.N-1);
    const int32 K=FMath::Min(A.N-2,FMath::FloorToInt(At));
    return FMath::Lerp(FVector(Route[A.First+K]),FVector(Route[A.First+K+1]),At-double(K));
}
namespace Wetland104
{
    // Each limb pitches about its own shoulder/hip. On the stance interval
    // the toe remains at ground level. The opposite diagonal does the work.
    static void Trot(FWildlifeBatch104& Batch,int32 Base,const FVector& Ground,double Heading,double Size,
                     double Step,double Amount,double Clock,double Alert,double Sniff)
    {
        const bool S=Base==MSquirrelBody;
        const double Pulse=Cos(Step*2.-.35);
        const double Bound=S?FMath::Max(0.,Sin(Step)):0.;
        const double Height=S?4.4*Bound*Amount:(.78-.62*Pulse)*Amount;
        const double Rock=S?7.2*Amount*Sin(Step+.91):1.85*Amount*Sin(Step*2.);
        const FQuat Facing=FRotator(0.,Heading,0.).Quaternion();
        const FQuat Spine=Facing*FRotator(Rock-Sniff*10.5,0.,Amount*1.6*Sin(Step)).Quaternion();
        const FVector Root=Ground+FVector::UpVector*((Height+.13*Sin(Clock*3.11))*Size);
        auto Along=[&](FVector T){return Root+Spine.RotateVector(T*Size);};
        Batch.Draw(Base,0,Root,Spine,Size);
        const double Look=Sin(Clock*.879)*17.+Alert*Sin(Clock*4.)*5.;
        const double Dip=5.8*Sin(Clock*1.776)-Sniff*42.+Alert*10.;
        const FQuat Head=Spine*FRotator(Dip,Look,4.2*Sin(Clock*2.1)).Quaternion();
        Batch.Draw(Base+1,1,Along(S?FVector(6.,0.,13.95):FVector(29.,0.,45.1)),Head,Size);
        const double Tilt=S?44.*Amount+7.*Sin(Clock*4.75):Base==MFoxBody?8.1-5.8*Amount:-31.-6.8*Sin(Clock*3.65);
        const double Wag=S?14.*Sin(Clock*4.23):Base==MFoxBody?13.*Cos(Step):22.*Sin(Clock*7.2);
        Batch.Draw(Base+2,2,Along(S?FVector(-9.3,0.,10.39):FVector(-29.,0.,32.)),Spine*FRotator(Tilt,Wag,0.).Quaternion(),Size);
        for(int32 N=0;N<4;++N){
            const double SideSign=N%2?-1.:1.;
            const bool Back=N>1;
            const double Phase=Step+UE_DOUBLE_PI*(Back?1.:0.)+(S?.126:UE_DOUBLE_PI)*(N%2);
            const double Swing=Sin(Phase)*Amount;
            const double Raise=FMath::Max(0.,Cos(Phase))*Amount;
            const double Reach=Swing*(S?33.:23.);
            const double H=S?7.:32.;
            const double Lift=Raise*(S?2.15:4.1);
            const double Z=H*Cos(FMath::DegreesToRadians(Reach))+Lift+(S?Height:0.);
            const FVector Limb(Back?(S?-6.8:-21.):(S?4.5:16.),SideSign*(S?3.07:7.55),Z);
            const FQuat Paw=Facing*FRotator(Reach,0.,0.).Quaternion();
            Batch.Draw(Base+(Back?4:3),3+N,Ground+Facing.RotateVector(Limb*Size),Paw,Size);
        }
    }
    static void Plant(FWildlifeBatch104& B,const FThamesHabitat104::FSpot& A,double Time,double Wind,
                      double Wake)
    {
        const double Spin=A.Angle;
        const double Gust=Time*.745+.000811*A.Centre.X+.000411*A.Centre.Y;
        const double Slow=Sin(Gust)+.463*Sin(Gust*1.721);
        const double Jitter=Wave(A.Start+Time/A.Period);
        const double Bend=FMath::Clamp(Wind*(.86+Slow*.67+Jitter*.332)+Wake*8.,-.91,15.);
        const FQuat Q=FRotator(0.,Spin,0.).Quaternion();
        const FQuat Tilt=FRotator(-Bend,0.,Bend*.441+.636*Jitter).Quaternion();
        static const int32 Guide[]={MSpire,MLeaf,MClover,MBroom,MDaffodil,MHawthorn};
        B.Draw(Guide[A.Kind],0,A.Centre,Tilt*Q,A.Magnitude);
    }
    static void Air(FWildlifeBatch104& B,int32 Base,const FVector& Centre,const FQuat& Q,double Scale,double Wing)
    {
        B.Draw(Base,0,Centre,Q,Scale);
        const bool Moth=Base==MRedAdmiral;
        for(int32 Lim=0;Lim<2;++Lim){
            const double D=Lim?1.:-1.;
            const FVector Attach=Moth?FVector(.023,D*.092,.04):FVector(.5,D*3.23,2.17);
            B.Draw(Base+1,1+Lim,Centre+Q.RotateVector(Attach*Scale),Q*FRotator(0.,0.,-D*Wing).Quaternion(),FVector(Scale,-D*Scale,Scale));
        }
    }
    static void Pigeon(FWildlifeBatch104& B,const FVector& Floor,double Heading,double Scale,double T,double Step,double Speed,double Startle,double Gaze)
    {
        const double Flight=Ease(.087,.37,Startle);
        const double Bob=Speed*Sin(Step*2.)*.58;
        const FQuat R=FRotator(4.9*Flight+Speed*2.7*Sin(Step),Heading,0.).Quaternion();
        const FVector P=Floor+FVector::UpVector*(Startle*189.+Bob);
        B.Draw(MWoodPigeon,0,P,R,Scale);
        const double Nod=Bell(.11,.18,.27,.32,Fold(T*.28))*(1.-Flight)*(1.-Speed);
        const FVector Head=FVector(4.5+Gaze*.7+Nod*4.2,0.,12.-Nod*4.);
        B.Draw(MWoodPigeonHead,1,P+R.RotateVector(Head*Scale),R*FRotator(Gaze*8.-Nod*83.,Gaze*22.,0.).Quaternion(),Scale);
        for(int32 Limb=0;Limb<2;++Limb){
            const double D=Limb==0?-1.:1.;
            const double Offset=Step+Limb*UE_DOUBLE_PI;
            const FVector Feet=FVector(Speed*Sin(Offset)*2.53-Flight*4.,D*2.68,5.1+FMath::Max(0.,Speed*Cos(Offset)*1.92)+Flight*1.37);
            B.Draw(MWoodPigeonFoot,2+Limb,P+R.RotateVector(Feet*Scale),R*FRotator(-Flight*69.,0.,0.).Quaternion(),Scale);
            if(Flight>.027){
                const double Flap=4.+Wave(T*5.74)*56.;
                B.Draw(MWoodPigeonWing,4+Limb,P+R.RotateVector(FVector(1.,D*3.44,10.95)*Scale),
                    R*FRotator(0.,0.,-D*Flap).Quaternion(),FVector(Scale,-D*Scale,Scale)*Flight);
            }
        }
    }
}

void FThamesHabitat104::Tick(FThamesLife& Life,const FVector& Eye,double Dt)
{
    using namespace Wetland104;
    if(!bActive||!Life.Settings||Life.Settings->bNoLife)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Thames_CityWildlife);
    const double Delta=FMath::Clamp(Dt,0.,.16);
    Clock+=Delta;
    if(Cache<Clock||FVector::DistSquared(Eye,EyeLast)>815.*815.)Scan(Eye);
    const bool Survey=bStudy&&Watch<=Clock;
    if(Survey)Watch=Clock+.47;
    const bool Show=Life.Settings->Shows95(2);
    const bool Rain=Life.Settings->Weather==5;
    const bool Late=Rain||Life.Settings->Weather==4;
    const double Wind=Rain?5.13:Life.Settings->Weather==2?2.71:1.96;
    FWildlifeBatch104 Batch{Life,First};
    int32 Field=0,AnimalsOnFoot=0,OverWater=0,Companions=0,Startled=0;
    const int32 AnimalsMax=Life.Settings->Quality?69:46;
    for(int32 K:Nearby)
    {
        FSpot& A=Animals[K];
        const bool Root=A.Kind<=VHawthorn;
        const bool Flight=A.Kind==VGull;
        const bool Floating=A.Kind==VDuck||A.Kind==VHen||A.Kind==VSwan;
        const bool Blade=A.Kind==VRedAdmiral;
        const bool Fox=A.Kind==VFox;
        const double Radius=(Root?2930.:Blade?1770.:Flight?9170.:Floating?7510.:Fox?4800.:3850.);
        const double D2=FVector::DistSquared(A.Centre,Eye);
        const double Active=FMath::Min(9960.,Radius+A.Radius+(A.bDrawn?441.:0.));
        if(D2>Active*Active||(!Root&&(!Show||(Fox&&!Late)||(!Fox&&Late&&(Blade||A.Kind==VSquirrel))||(Rain&&A.Kind==VWoodPigeon)))){
            A.bDrawn=false;continue;
        }
        if(!Root&&(AnimalsOnFoot+OverWater)>=AnimalsMax)continue;
        Batch.Key=A.Tag;Batch.D=D2;
        const double Gap=Clock-A.Gate;
        const bool FirstSeen=Gap>1.21||!A.bNear;
        A.bDrawn=true;A.bNear=true;A.Gate=Clock;
        const double Local=Clock+A.Start*13.;
        const double T=Fold(A.Start+Clock/A.Period);
        const double B=T*UE_DOUBLE_TWO_PI;
        const double S=A.Magnitude;
        const double Guest=(Life.bVisitor&&FMath::Abs(Life.Visitor.Z-A.Centre.Z)<286.?
            FVector::Dist2D(Life.Visitor,A.Centre):1.e9);
        FVector At=A.Centre;
        double Speed=0.;
        if(Root){
            const double Bend=1.-Ease(29.,83.,Guest);
            A.Panic=FMath::FInterpTo(A.Panic,Bend,Delta,Bend>A.Panic?7.32:3.12);
            const double Fade=1.-Ease(Radius-421.,Radius+421.,FMath::Sqrt(D2));
            if(Fade<.02)continue;
            if(Fade>=.999)Plant(Batch,A,Clock,Wind,A.Panic);
            else{
                FSpot Edge=A;Edge.Magnitude*=Fade;Plant(Batch,Edge,Clock,Wind,A.Panic);
            }
            ++Field;
        }
        else if(Blade)
        {
            const double Fly=FMath::Max((1.-Ease(51.,116.,Guest)),Bell(.11,.248,.78,.935,T));
            At+=FVector(58.*Sin(B),42.*Sin(B*2.),61.+13.*Wave(Local*.663))*Fly;
            Speed=Fly*56.;
            Air(Batch,MRedAdmiral,At,FRotator(9.+Sin(Local*2.)*5.,A.Angle+89.*Sin(B),32.*Cos(B*1.7)).Quaternion(),
                S,42.+(10.+28.*Fly)*Wave(7.62*Local));
            ++AnimalsOnFoot;
        }
        else if(Flight)
        {
            At=Position(A,T);
            if(FVector::DistSquared(At,Eye)>FMath::Square(10000.)){A.bDrawn=false;continue;}
            const FVector Left=Position(A,Fold(T-.015)),Right=Position(A,Fold(T+.015));
            const FVector Tangent=Right-Left;
            const double Bank=FMath::FindDeltaAngleDegrees(Yaw(At-Left),Yaw(Right-At));
            FRotator Rotation=Tangent.Rotation();Rotation.Roll=FMath::Clamp(Bank*1.65,-32.,32.);
            const double Wing=6.3+5.*Sin(B*2.)+36.*Wave(Local*2.93)*Bell(.1,.23,.62,.69,Fold(Local*.21));
            Air(Batch,MGull,At,Rotation.Quaternion(),S,Wing);
            Speed=Tangent.Size()/(A.Period*.03);++OverWater;
        }
        else if(Floating)
        {
            const bool White=A.Kind==VSwan;
            const int32 Base=White?MSwan:A.Kind==VDuck?MDuck:MHen;
            const double U=.5-.5*Cos(B);
            At=Position(A,U);
            if(FVector::DistSquared(At,Eye)>FMath::Square(10000.)){A.bDrawn=false;continue;}
            const double Angle=Yaw(Position(A,.96)-Position(A,.04))+180.*Ease(-.19,.19,-Sin(B));
            const double Tide=.00754*At.X+.00237*At.Y;
            At.Z+=TideHeight104(At,Life.Seconds)-(White?1.23:.91)+.28*Sin(Local*2.27+Tide);
            const FQuat Q=FRotator(1.34*Cos(Local*2.2),Angle+5.3*Sin(1.7*Local),1.53*Sin(Tide*.8+Local*1.7)).Quaternion();
            if(FVector::DistSquared(At,Eye)>FMath::Square(10000.)){A.bDrawn=false;continue;}
            Batch.Draw(Base,0,At,Q,S);
            const double Drink=Bell(.067,.123,.245,.341,Fold(.141*Local));
            FQuat Look=FRotator(-Drink*(White?79.:66.)+3.37*Cos(Local*2.),37.*Sin(Local*.614)+8.*Sin(Local*1.71),2.77*Sin(Local*.84)).Quaternion();
            const FVector Neck=White?FVector(28.,0.,20.91):FVector(11.4,0.,11.6);
            Batch.Draw(Base+1,1,At+Q.RotateVector(Neck*S),Q*Look,S);
            Speed=(2.*A.Radius*UE_DOUBLE_PI/A.Period)*FMath::Abs(Sin(B));
            ++OverWater;
        }
        else
        {
            const bool Bird=A.Kind==VWoodPigeon;
            const FVector Start=Position(A,0.),End=Position(A,1.);
            const double Run=FMath::Max(1.,FVector::Distance(Start,End));
            auto Patrol=[](double Now)->double{
                return Now<.5?Ease(.065,.414,Now):1.-Ease(.565,.914,Now);};
            if(FirstSeen){
                A.Travel=Patrol(T);A.Heading=Yaw((T<.5?1.:-1.)*(End-Start));
                A.Panic=0.;A.Stride=0.;A.Turn=A.Travel>.5?0.:1.;
            }
            const double Radius2=Fox?585.:Bird?264.:331.;
            const bool Approaching=Life.bVisitor&&FVector::DistSquared(Position(A,A.Travel),Life.Visitor)<FMath::Square(Radius2);
            if(Approaching&&A.Panic<.062){
                A.Turn=(FVector::DistSquared(Life.Visitor,Start)>FVector::DistSquared(Life.Visitor,End))?0.:1.;
                A.Panic=1.;
            }
            if(A.Panic>0.)A.Panic=FMath::Max(0.,A.Panic-Delta/(Bird?3.12:4.76));
            const double FlightWeight=Bell(.041,.21,.827,.997,A.Panic);
            const double Target=FMath::Lerp(Patrol(T),A.Turn,Ease(0.,.26,A.Panic));
            const double Diff=Target-A.Travel;
            const double Stride=Fox?73.:Bird?16.4:32.7;
            const double Max=Fox?228.:Bird?74.:162.;
            const double Desired=FMath::Abs(Diff)*Run>1.51?Yaw((Diff>0.?1.:-1.)*(End-Start)):A.Heading;
            A.Heading=Clockwise(A.Heading,Desired,(Bird?488.:364.)*Delta);
            const double Top=Max*Delta*(1.+FlightWeight*(Bird?4.38:.82));
            const double Extent=FMath::Abs(FMath::FindDeltaAngleDegrees(A.Heading,Desired))<35.?Top/Run:0.;
            const double Hop=FMath::Clamp(Diff,-Extent,Extent);
            A.Travel=FMath::Clamp(A.Travel+Hop,0.,1.);
            Speed=Delta>.00001?FMath::Abs(Hop)*Run/Delta:0.;
            A.Foot=FMath::Fmod(A.Foot+UE_DOUBLE_TWO_PI*FMath::Abs(Hop)*Run/Stride,UE_DOUBLE_TWO_PI);
            A.Stride=FMath::FInterpTo(A.Stride,Ease(3.1,Max*.74,Speed),Delta,11.);
            At=Position(A,A.Travel);
            if(FVector::DistSquared(At,Eye)>FMath::Square(10000.)){A.bDrawn=false;continue;}
            if(Bird)Pigeon(Batch,At,A.Heading,S,Local,A.Foot,A.Stride,FlightWeight,Sin(Local*2.31));
            else Trot(Batch,Fox?MFoxBody:MSquirrelBody,At,A.Heading,S,A.Foot,A.Stride,Local,FlightWeight,
                (1.-A.Stride)*Bell(.37,.44,.70,.84,Fold(Local*.28))*(Fox?.761:.41));
            if(A.Panic>.1)++Startled;
            ++AnimalsOnFoot;
        }
        if(Life.bRange104)Life.NatureMax104=FMath::Max(Life.NatureMax104,FVector::DistSquared(At,Eye));
        if(Survey&&!Root&&FVector::DistSquared(At,Eye)<FMath::Square(4900.))
            THAMES_EVENT96(Display,TEXT("WILD104 t=%.2f key=%d name=%s world=%.1f,%.1f,%.1f gait=%.3f speed=%.1f startled=%.2f"),
                Clock,K,TreeName[A.Kind],At.X,At.Y,At.Z,A.Foot,Speed,A.Panic);
    }

    ++Cycle;
    if(Show&&Life.Quarter104&&Life.Settings->Shows95(0))
    {
        auto& Q=*Life.Quarter104;
        for(const auto& Person:Q.Ensemble){
            if(!Person.bLive||!Q.Schedule.IsValidIndex(Person.Last))continue;
            const auto& C=Q.Schedule[Person.Last];
            if(C.Job!=City104::Act::DogWalk)continue;
            FLead& L=Leads.FindOrAdd(Person.Last);
            const bool New=(L.Frame!=Cycle-1||L.Frame==0);
            L.Frame=Cycle;
            const double Mood=Clock+C.Offset*30.;
            const double Size=(C.Seed&1)?.913:1.023;
            const FQuat Heading=FRotator(0.,Person.Yaw,0.).Quaternion();
            FVector Where=Person.Position+Heading.RotateVector(FVector(58.+11.*Sin(Mood*1.683),68.+4.3*Sin(Mood*1.16),.0));
            // The leash ends at the animated palm and the ferrule behind the
            // collar. Lag the dog into a turn instead of dragging it sideways.
            if(New||FVector::Dist2D(L.Feet,Where)>281.){L.Feet=Where;L.Spin=Person.Yaw;}
            const FVector Prev=L.Feet;
            L.Feet=FMath::VInterpConstantTo(Prev,Where,Delta,248.);
            const double Covered=FVector::Dist2D(Prev,L.Feet);
            const double Step=Delta>.0001?Covered/Delta:0.;
            const double Amount=Ease(6.,147.,Step);
            if(L.Feet.ContainsNaN()||FVector::DistSquared(Eye,L.Feet)>FMath::Square(7400.))continue;
            if(Life.bRange104)Life.NatureMax104=FMath::Max(Life.NatureMax104,FVector::DistSquared(Eye,L.Feet));
            L.Spin=Clockwise(L.Spin,Step>26.?Yaw(L.Feet-Prev):Person.Yaw,Delta*317.);
            L.Stride=FMath::Fmod(L.Stride+UE_DOUBLE_TWO_PI*Covered/(87.*Size),UE_DOUBLE_TWO_PI);
            const int32 Base=(C.Seed&1)?MCollieBody:MHoundBody;
            const double Sniff=(1.-Amount)*Ease(.18,.75,Cos(.63*Mood));
            Batch.D=FVector::DistSquared(Eye,L.Feet);Batch.Key=Animals.Num()+Person.Last;
            Trot(Batch,Base,L.Feet,L.Spin,Size,L.Stride,Amount,Mood,.0,Sniff);
            const FVector Hook=L.Feet+FRotator(-Sniff*10.5,L.Spin,.0).RotateVector(FVector(19.,0.,50.1)*Size);
            const FVector Handle=Person.Socket.GetLocation();
            if(FVector::DistSquared(Handle,Hook)<260.*260.){
                const double Loose=FMath::Lerp(17.,5.,Amount);
                FVector Before=Handle;
                for(int32 J=1;J<=4;J++){
                    double A=.25*J;
                    FVector Next=FMath::Lerp(Handle,Hook,A)-FVector::UpVector*(4.*A*(1.-A)*Loose);
                    Batch.Line(7+J,Before,Next);
                    Before=Next;
                }
            }
            if(Survey)
                THAMES_EVENT96(Display,TEXT("WILD104 t=%.2f key=%d name=%s world=%.1f,%.1f,%.1f gait=%.3f speed=%.1f lead=%.1f"),
                    Clock,Batch.Key,(C.Seed&1)?TEXT("Collie"):TEXT("Hound"),L.Feet.X,L.Feet.Y,L.Feet.Z,L.Stride,Step,FVector::Distance(Handle,Hook));
            ++Companions;
        }
    }
    if(Cycle>50000000){Leads.Empty();Cycle=1;}
    if(Survey){
        int32 Performed=0,ReadyParts=0;
        for(int32 I=First;I<First+NumPieces;++I){
            auto& C=Life.Companies[I];
            if(!C.Selection.IsEmpty()&&C.Group.IsValid()){++ReadyParts;Performed+=C.Selection.Num();}
        }
        THAMES_EVENT96(Display,TEXT("HABITAT104 t=%.3f planting=%d land=%d water=%d dogs=%d alarm=%d groups=%d visible=%d pieces=%d wildlife=%d rain=%d"),
                Clock,Field,AnimalsOnFoot,OverWater,Companions,Startled,ReadyParts,Performed,Batch.Pieces,int32(Show),int32(Rain));
    }
}
