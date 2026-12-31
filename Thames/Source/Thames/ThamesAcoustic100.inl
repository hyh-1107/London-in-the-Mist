// Runs on the game thread after this frame's actual instanced people and services have been submitted.
// A small field derived from the same local streets as the walking map, plus direct segment tests for cover.
struct FAcoustic100
{
    struct FPeer
    {
        FVector P=FVector::ZeroVector;
        double Clock=0.,Advance=0.,Close=0.;
        FVector Velocity=FVector::ZeroVector;
        int32 Step=0;
    };
    TMap<int32,FPeer> People;
    TArray<FVector2f> Shore;
    TArray<uint16> Mark;
    TArray<int32> Starts;
    int32 W=0,H=0;float East=0,North=0,Grid=1;
    float FootGain=1,BirdPan=0,BirdGain=0,LastLeaf=0,DoorTime=0;
    double Age=0,At=0,Report=0;
    FVector Last=FVector(0,0,-1.e7);
    ThamesAudio::FWater100 Water;
    ThamesAudio::FGain Scene[10];
    int32 Room=-1,Announce=-1,By=0,Near=0,Buddy=0,Tone=0;
    float Wall=1,Talk=0,Tilt=0,Traffic=0,Surface=0,Direct=0,Veil=0;
    bool bTrace=false,WasIn=false;
    void Start()
    {
        bTrace=ThamesEvents96::Active()&&FParse::Param(FCommandLine::Get(),TEXT("THListen100"));
        FString P=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Paces.bin"));
        FPaths::NormalizeFilename(P);
        // Read once. Avoid millions of UE file calls for individual scan lines.
        TUniquePtr<IFileHandle> Stream(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*P));
        if(!Stream||Stream->Size()<256||Stream->Size()>64*1024*1024)return;
        TArray<uint8> Bytes;Bytes.SetNumUninitialized(int32(Stream->Size()));
        if(!Stream->Read(Bytes.GetData(),Bytes.Num())||FMemory::Memcmp(Bytes.GetData(),"WWA1",4))return;
        const uint8* B=Bytes.GetData();const uint8* End=B+Bytes.Num();B+=4;
        auto Get=[&](auto& X){FMemory::Memcpy(&X,B,sizeof(X));B+=sizeof(X);};
        int Count=0;
        Get(W);Get(H);Get(Count);Get(East);Get(North);Get(Grid);
        if(W<=0||H<=0||W>8192||H>16384||Grid<=0||Count<4||Count>8192||End-B<8*Count)return;
        Shore.SetNumUninitialized(Count);FMemory::Memcpy(Shore.GetData(),B,Count*8);B+=Count*8;
        Mark.Reserve(int((End-B)/2));Starts.Reserve(H+1);
        for(int y=0;y<H;++y){
            if(End-B<2)return;
            uint16 N;Get(N);
            if(N==0||N>W||End-B<2*N)return;
            int Base=Mark.Num();Starts.Add(Base);Mark.AddUninitialized(N);
            FMemory::Memcpy(Mark.GetData()+Base,B,N*2);B+=N*2;
        }
        Starts.Add(Mark.Num());
        THAMES_EVENT96(Display,TEXT("EAR100 bank=%d field=%d"),Shore.Num(),Mark.Num());
    }
    int Ground(const FVector& P)const
    {
        if(P.Z>1600.||Starts.Num()!=H+1)return 0;
        int x=FMath::FloorToInt((P.Y*.01-East)/Grid),y=FMath::FloorToInt((P.X*.01-North)/Grid);
        if(x<0||x>=W||y<0||y>=H)return 0;
        int A=Starts[y],B=Starts[y+1];
        while(A+1<B){int M=(A+B)>>1;if((Mark[M]>>3)<=x)A=M;else B=M;}
        return Mark[A]&7;
    }
    struct FTexture
    {
        float Level,Pitch,Colour;
    };
    static FTexture Shoe(int Id,float Wet)
    {
        static constexpr FTexture Types[]={{.822f,1.061f,.57f},{.86f,1.073f,.64f},{.921f,1.145f,.79f},
            {.53f,.892f,.26f},{.83f,1.147f,.705f},{.76f,.821f,.59f},{.88f,1.156f,.88f},{.79f,1.061f,.68f}};
        FTexture X=Types[Id&7];
        X.Pitch*=1.f-.056f*Wet;X.Colour*=1.f-.144f*Wet;
        return X;
    }
    // Same east/north metre axes as the seven fixed spans. Proximity merely
    // extends the upward probe for the high spans. An actual hit above the
    // listener is required, and no bridge tail is sent from floors or trains.
    int32 Arch103=0;
    static int32 UnderSpan103(const FVector& P)
    {
        const double E=P.Y*.01,N=P.X*.01;
        if(P.Z>1660.||P.Z<72.)return 0;
        if(N>311. && N<744. && FMath::Abs((E-173.04)*.8612584+(N-714.94)*.50816727)<14.72)return 1;
        if(N>145. && N<383.){
            const double Lateral=(E+107.8)*.42109297+(N-305.52)*.90701748;
            if(FMath::Abs(Lateral-23.86)<16.3)return 2;
            if(FMath::Abs(Lateral-49.15)<3.79)return 3;
            if(FMath::Abs(Lateral+.28)<3.79)return 4;
        }
        if(E>-211. && E<143. && FMath::Abs(N+338.32+(E+37.)*.0184)<14.92)return 5;
        if(E>-239. && E<35. && FMath::Abs((E+222.446)*.14035+(N+1023.221)*.9901)<12.44)return 6;
        if(E>-494. && E<-238. && FMath::Abs((E+471.51)*.571115+(N+1746.15)*.82087)<13.61)return 7;
        return 0;
    }
    FVector Current(const FVector& P)const
    {
        const FVector2D Eye(P.Y*.01,P.X*.01);
        double D=DBL_MAX;FVector2D Out(0.,0.);
        bool Over=false;
        for(int32 j=1;j<Shore.Num();++j){
            FVector2D A(Shore[j-1]),B(Shore[j]);
            if((A.Y>Eye.Y)!=(B.Y>Eye.Y)&&Eye.X<(B.X-A.X)*(Eye.Y-A.Y)/(B.Y-A.Y)+A.X)Over=!Over;
            auto AB=B-A;
            auto Q=A+AB*FMath::Clamp(((Eye-A)|AB)/FMath::Max(1.e-5,AB.SizeSquared()),0.,1.);
            double dd=(Q-Eye).SizeSquared();
            if(dd<D){D=dd;Out=Q;}
        }
        if(Over)return FVector(P.X,P.Y,122.);
        return D<1.e8?FVector(Out.Y*100.,Out.X*100.,122.):FVector(0,0,-1.e7);
    }
    void Listen(AThamesWalker* Pawn,const FThamesLife& Life,const FVector& P,const FRotator& R,const FThamesMetro* Trip,float Dt,int Weather,int Audio,int Voice,ThamesAudio::FListening& Mix)
    {
        using namespace ThamesAudio;
        if(!Pawn)return;
        Mix.Riding.volume=Pawn->Options.CycleVolume105*.01f;
        using ERun=FThamesMetro::ERun;
        using EStep=FThamesMetro::EStep;
        const bool Rail=Trip&&Trip->Active();
        const bool Room96=!Rail&&Pawn->Interior96();
        const bool View=!Rail&&!Pawn->bCamera&&!Pawn->bTour&&!Pawn->bFlying&&!Pawn->Riding();
        const FVector Feet=View?Pawn->Feet:P-FVector(0,0,156);
        const FVector Ear=View?Feet+FVector(0,0,156):P;
        Age+=Dt;
        const bool Cut=FVector::DistSquared(Ear,Last)>1800.*1800.||WasIn!=Rail;
        Water.bTransit=Rail;
        const bool Passenger=Rail&&(Trip->Step==EStep::Car||Trip->Step==EStep::Enter);
        const bool Next=Passenger&&Trip->Run==ERun::Road;
        const int Aim=Passenger?Trip->Stop+(Next?Trip->Direction:0):-1;
        const bool Call=Next?Trip->Section>0&&Trip->Rolling>.53*Trip->Section:Passenger&&Trip->Run==ERun::Opening&&Trip->Clock>.35;
        if(!Passenger||Trip->Run==ERun::Closing)Announce=-1;
        if(Call&&Aim>=0&&Aim<=2&&!Trip->IsPaused()){
            const int32 Id=(Aim==2?2:Trip->Hub==0?Aim:3+Aim)+(Next?0:5);
            if(Announce!=Id){
                Announce=Water.Line=Id;++Water.Say;
                if(bTrace)THAMES_EVENT96(Display,TEXT("PA100 t=%.3f line=%d voice=%d hub=%d to=%d"),Age,Id,Voice,Trip->Hub,Aim);
            }
        }
        if(Age>=At||Cut){
            const float Step=float(FMath::Clamp(Age-(At-.096),.01,.25));
            At=Age+.096;Last=Ear;WasIn=Rail;
            const FVector Side=FRotationMatrix(R).GetUnitAxis(EAxis::Y);
            auto Pan=[&](const FVector& Q){return float(FVector::DotProduct(Side,(Q-Ear).GetSafeNormal()));};
            auto Level=[&](int Id,float V,float X=0.f,float Pitch=1.f,float LP=1.f)
            {
                X=FMath::Clamp(X,-.905f,.905f);
                Scene[Id]={V*FMath::Sqrt(1.f-X),V*FMath::Sqrt(1.f+X),Pitch,LP};
            };
            for(auto& Layer:Scene)Layer=FGain{};
            FVector Q=FVector::ZeroVector,N=FVector::UpVector;int Type=0;
            const float Wet=FMath::Clamp(Life.PooledWater,0.f,1.f);
            const float Drops=FMath::Clamp(Life.DropActivity,0.f,1.f);
            Room=-1;float Open=0,Closest=580.f*580.f;
            if(!Rail){
                for(int32 i=0;i<Life.Shops.Num();++i){
                    const auto& Shop=Life.Shops[i];
                    if(FVector::DistSquared(Feet,Shop.Threshold.GetLocation())>FMath::Square(FMath::Max(1200.,Shop.Depth+560.)))continue;
                    const FVector Rel=Shop.Threshold.InverseTransformPosition(Feet);
                    if(FMath::Abs(Rel.Z)>92.)continue;
                    if(Rel.X>14&&Rel.X<Shop.Depth+76&&FMath::Abs(Rel.Y)<FMath::Max(180.,Shop.Width*.5+126.)){Room=i;Open=float(Shop.Amount);}
                    if(Rel.SizeSquared2D()<Closest){
                        Closest=float(Rel.SizeSquared2D());
                        const float Leaf=float(Shop.Amount);
                        if(By==i&&!Cut&&FMath::Abs(Leaf-LastLeaf)>.005f)DoorTime=1.f-FMath::SmoothStep(120.f,580.f,FMath::Sqrt(Closest));
                        By=i;LastLeaf=Leaf;
                    }
                }
            }
            if(Closest>=580.f*580.f)By=-1;
            DoorTime=Cut?0.f:FMath::Max(0.f,DoorTime-6.4f*Step);Water.Door=DoorTime;
            const bool Inside=Room>=0||Room96;
            Tone=Rail?7:Inside?5:Ground(Feet);
            const FTexture T=Shoe(Tone,Inside||Rail?0:Wet);
            Water.FootRate=T.Pitch;Water.FootTone=T.Colour;FootGain=T.Level*(Inside?.824f:.864f);
            const float Outside=Inside?.126f+.38f*Open:1.f;
            const FVector River=Current(Ear);
            float DistRiver=float((River-Ear).Size()*.01);
            const int32 Span103=(!Rail&&!Inside&&DistRiver<28.f)?UnderSpan103(Ear):0;
            bool Cover=!Rail&&Pawn->Cast100(Ear+FVector(0,0,10.),Ear+FVector(0,0,Span103?1740.:1140.),Q,N,Type,22,-1.);
            Arch103=Cover?Span103:0;
            constexpr float ArchSend103[]={0.f,.81f,.96f,.35f,.35f,.8f,.64f,.73f};
            Water.Vault103=ArchSend103[Arch103]*(1.f-FMath::SmoothStep(13.f,28.f,DistRiver));
            if(Arch103)Water.Echo103=FMath::Clamp(float((Q.Z-Ear.Z)*(.02/343.)),.006f,.071f);
            const float Shelter=Cover?.43f:1.f;
            Water.Enclosure=Rail?0.f:Inside?1.f:Cover?.48f:0.f;
            Water.Air=Rail?0.f:Outside*Shelter*(.44f+.72f*FMath::SmoothStep(1480.f,9970.f,float(Ear.Z))+(Weather==5?.27f:0.f));
            Water.Bank=Rail?0.f:Outside*(1.f-FMath::SmoothStep(5.f,64.f,DistRiver));
            Water.Pan=.49f*Pan(River);
            // Test walls, windows and substantial visible opaque surfaces. Do not let underfoot slabs occlude their own sources.
            auto Shield=[&](const FVector& To){
                const FVector V=To-Ear;double Len=V.Size();if(Len<116.)return 1.f;
                FVector U=V/Len;
                if(!Pawn->Cast100(Ear+U*16,To-U*FMath::Min(64.,Len*.41),Q,N,Type,22,-1.))return 1.f;
                return Type==4?.42f:.166f;
            };
            if(Water.Bank>.005f&&DistRiver>4.1f)Water.Bank*=FMath::Lerp(.35f,1.f,Shield(River+FVector(0,0,160)));
            Water.Bank*=Cover?.72f:1.f;
            const float Exposure=Outside*Shelter;
            if(!Rail)Level(4,Drops*Exposure*1.017f,.0f,1.f,Inside?.117f:Cover?.411f:1.f);
            Surface=Level100(4);Veil=Exposure;
            const bool StopVoices=Rail||Cut||Life.ClosedRoad96!=0;
            struct FMan
            {
                FVector P;float D,X,Power,Motion;int32 Who;
            };
            TArray<FMan,TInlineAllocator<32>> Heard;
            float Best=FLT_MAX,Seagull=1000000.f;BirdGain=BirdPan=Traffic=Direct=0.f;Wall=1.f;
            Near=Buddy=0;
            if(StopVoices){People.Reset();Talk=Tilt=0.f;}
            float Distances[3]={3500,11600,9600},LR[3]={},Speed[3]={};
            FVector Source[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
            auto Candidate=[&](int k,const FVector& Position,float Velocity){
                float D=float(FVector::Dist(Ear,Position));
                if(D<Distances[k]){Distances[k]=D;LR[k]=Pan(Position);Source[k]=Position;Speed[k]=Velocity;}
            };
            if(!Rail){
                for(int32 Index104:Life.TrafficView104){
                    const auto& Run=Life.Runs95[Index104];
                    if(!Run.bShowing||Run.Width<65.)continue;
                    Candidate(Run.Tag==3?1:0,Run.Body.GetLocation()+FVector(0,0,98.),float(Run.Speed)*.01f);
                }
                int Fired=0;
                auto Resident=[&](int32 Key,const FVector& Pos,float D,float Carry){
                        auto& A=People.FindOrAdd(Key);
                        const float Distance=float((A.P-Pos).Size2D());
                        const double Time=Age-A.Clock;
                        const bool Moving=Time>.012&&Time<.28&&Distance<96.&&Distance>1.7;
                        if(Time>.28||Distance>=96.){A.Advance=double((Key*71)%59);A.Velocity=FVector::ZeroVector;A.Close=0;}
                        else if(Time>.012) A.Velocity=FMath::Lerp(A.Velocity,(Pos-A.P)/Time,.575);
                        A.Clock=Age;A.P=Pos;
                        const float X=Pan(Pos+FVector(0,0,115));
                        const float Block=Shield(Pos+FVector(0,0,127.));
                        const float d=FMath::Sqrt(D);
                        const float Power=(1.f-FMath::SmoothStep(126.f,1410.f,d))*Block*Carry;
                        if(D<Best){Best=D;Direct=X;Wall=Block;}
                        if(Moving)A.Advance+=Distance;
                        const float SpeedNow=Moving?float(Distance/Time):0.f;
                        if(Moving&&A.Advance>62.+double(Key%13)){
                            A.Advance=FMath::Fmod(A.Advance,62.+double(Key%13));++A.Step;
                            if(Power>.022f&&Fired<3&&d<1070.f){
                                auto& Contact=Water.Gait[(Water.Serial++)%4];
                                int Code=Ground(Pos);
                                FTexture G=Shoe(Code,Wet);
                                const float Lateral=FMath::Clamp(X,-.94f,.94f);
                                const float Peak=G.Level*.51f*Power*(1.f-FMath::SmoothStep(90.f,1100.f,d))*(1.f-.113f*Fired);
                                Contact={Peak*FMath::Sqrt(1.f-Lateral),Peak*FMath::Sqrt(1.f+Lateral),
                                   G.Pitch*(.881f+.021f*float(Key%9)+.023f*float(A.Step%4)),G.Colour*Block,
                                   (A.Step*5+Key)%12};
                                ++Fired;
                            }
                        }
                        if(Power>.014f)Heard.Add({Pos,d,X,Power,SpeedNow,Key});
                };
                if(Life.Quarter104){
                    for(const auto& Voice104:Life.Quarter104->Hearing){
                        if(Heard.Num()>=32)break;
                        const float D=float(FVector::DistSquared(Voice104.Pos,Ear));
                        if(D>1460.f*1460.f||FMath::Abs(Voice104.Pos.Z-Feet.Z)>246.)continue;
                        const int32 Shop104=Voice104.Cue/10000==1?Voice104.Cue%10000:INDEX_NONE;
                        float Carry=Outside;
                        if(Shop104>=0){
                            if(!Life.Shops.IsValidIndex(Shop104))continue;
                            if(Room>=0&&Room!=Shop104)continue;
                            Carry=Room==Shop104?.86f:.035f+.29f*float(Life.Shops[Shop104].Amount);
                        }
                        if(Carry<.05f)continue;
                        Resident(4000000+int32(Voice104.ID),Voice104.Pos,D,Carry*(Voice104.Weight==2?.91f:.69f));
                    }
                }
                for(const auto& Group:Life.Companies){
                    if(!Group.Group.IsValid()||Group.Last.IsEmpty()||Group.Last.Num()!=Group.Previous.Num())continue;
                    if(!Group.bPavement&&!Group.bVehicle&&!Group.bRail&&!Group.bWater&&!Group.bGull)continue;
                    for(int j=0;j<Group.Last.Num();++j){
                        int Key=Group.Last[j];
                        const auto& Pos=Group.Previous[j].GetLocation();
                        float D=float(FVector::DistSquared(Ear,Pos));
                        if(Group.bGull&&D<Seagull*Seagull){Seagull=FMath::Sqrt(D);BirdPan=Pan(Pos);}
                        if(Key>=0&&Key<1000000&&Group.Members.IsValidIndex(Key)&&Group.Members[Key].Track>=0){
                            if(Group.bRail)Candidate(2,Pos,12.f);else if(Group.bWater)Candidate(1,Pos,3.f);else if(Group.bVehicle)Candidate(0,Pos,5.f);
                        }
                        // Selection IDs in [1M,2M) belong to the actual moving people, independent of umbrella mesh.
                        if(!Group.bPavement||Key<1000000||Key>=2000000||D>FMath::Square(1460.f)||Heard.Num()>=32)continue;
                        Resident(Key,Pos,D,Outside);
                    }
                }
                for(auto I=People.CreateIterator();I;++I)if(Age-I.Value().Clock>.6)I.RemoveCurrent();
                BirdGain=(1.f-FMath::SmoothStep(1100.f,7800.f,Seagull))*Outside;
                // Voices require a real pair at conversational distance. A lone walker only has stride sound.
                float Sum=0,Weight=0;
                Near=Heard.Num();
                for(int i=0;i<Near;++i){
                    const auto& a=Heard[i];bool Paired=false;
                    auto& Walker=People.FindChecked(a.Who);
                    for(int j=0;j<Near;++j)if(i!=j&&FVector::DistSquared(a.P,Heard[j].P)<FMath::Square(316.)){
                        const auto& Other=People.FindChecked(Heard[j].Who);
                        if(FVector::DistSquared2D(Walker.Velocity,Other.Velocity)<FMath::Square(96.)){Paired=true;break;}
                    }
                    Walker.Close=Paired?FMath::Min(2.,Walker.Close+Step):0.;
                    if(Walker.Close<.795)continue;
                    ++Buddy;
                    float V=a.Power*FMath::Clamp(1.25f-a.Motion*.0026f,.51f,1.18f);
                    Sum+=V;Weight+=V*a.X;
                }
                if(Sum>.01f)Tilt=FMath::Lerp(Tilt,Weight/Sum,.55f);
                float Target=Buddy>1?(.041f+.36f*(1.f-FMath::Exp(-.41f*Sum)))*FMath::Min(1.f,Sum):0.f;
                // A sparse assembly is not a continuous conversation.
                Target*=.731f+.17f*FMath::Sin(float(Age*.737))+.095f*FMath::Cos(float(Age*1.273));
                Talk=FMath::Lerp(Talk,Target,1.f-FMath::Exp(-Step*(Target>Talk?3.2f:5.2f)));
                if(Talk<.0006f)Talk=0;
                Level(5,Talk,Tilt*.922f,.961f+.021f*FMath::Sin(float(Age*.477)),.079f*Wall+.026f);
                for(int j=0;j<3;++j){
                    const float Factor=1.f-FMath::SmoothStep(j==0?245.f:930.f,j==0?3500.f:j==1?11600.f:9600.f,Distances[j]);
                    if(Factor<=.001f)continue;
                    const float Muffle=Shield(Source[j])*Outside;
                    const float Roll=FMath::Clamp(Speed[j]*.0833f,0.f,1.f),Loudness=Factor*Muffle;
                    const float Offset=LR[j]*.87f;
                    if(j==0){
                        Traffic=Loudness;
                        Level(6,Loudness*(.22f+.54f*Roll),Offset,.803f+.421f*Roll,.54f*Muffle);
                        Level(9,Loudness*Roll*Wet*.734f,Offset,.893f+.273f*Roll,.874f*Muffle);
                    }else if(j==1)Level(7,Loudness*(.479f+.37f*Roll),Offset,.832f+.36f*Roll,.68f*Muffle);
                    else Level(8,Loudness*.533f,Offset,1.f,.78f*Muffle);
                }
            }
        }
        Mix.Env=Water;
        for(int j=0;j<10;++j)Mix.Loops[j]=Scene[j];
        const float Score107=Audio==1&&!Pawn->Ride96.Active()?.86f:0.f;
        Mix.Loops[10]=FGain{Score107,Score107,1.f};
        if(bTrace&&Age>=Report){
            Report=Age+.147;
            if(Arch103)THAMES_EVENT96(Display,TEXT("ARCH103 %.3f %d %.3f %.5f %.2f %.2f %.2f"),
                Age,Arch103,Water.Vault103,Water.Echo103,Ear.Y,Ear.X,Ear.Z);
            THAMES_EVENT96(Display,TEXT("EAR100 %.3f %d %d %d %.5f %.3f %.3f %.3f %.4f %.4f %.3f %.3f %.3f %.3f %.3f %.3f %d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %d"),
                Age,Near,Buddy,Water.Serial,Talk,Tilt,Direct,Wall,Traffic,Level100(9),Level100(7),Level100(8),Water.Bank,Water.Air,Surface,Water.Door,
                Room,Tone,int(Rail),Ear.X,Ear.Y,Ear.Z,Trip?Trip->Velocity:0.,Trip?Trip->Door:0.,Veil,Voice);
        }
    }
    float Level100(int J)const{return .5f*(Scene[J].Left+Scene[J].Right);}
};
