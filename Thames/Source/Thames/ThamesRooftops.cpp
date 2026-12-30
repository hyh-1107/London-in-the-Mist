#include "ThamesWalker.h"
#include "ThamesBanks.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Query the top of the visible, full-sized mesh where World Partition's
// dedicated pedestrian hull is missing. No boxes around the entire building.
struct FThamesRooftops
{
    struct FCell {int32 X,Y,Offset,Size;};
    struct FFace {FVector3f A,B,C;};
    static_assert(sizeof(FCell)==16&&sizeof(FFace)==36);
    TArray<uint8> Buffer;
    TFuture<TArray<uint8>> Ticket;
    int32 Width=0,N=0,Refs=0,Count=0;
    FThamesRooftops()
    {
        const FString Source=FPaths::ProjectContentDir()/TEXT("Survey/ThamesRoof89.bin");
        Ticket=Async(EAsyncExecution::ThreadPool,[Source]()
        {
            TArray<uint8> Bytes;FFileHelper::LoadFileToArray(Bytes,*Source);return Bytes;
        });
    }
    bool Pending()
    {
        if(!Ticket.IsValid())return false;
        if(!Ticket.IsReady())return true;
        Buffer=Ticket.Get();
        if(Buffer.Num()>=20&&FMemory::Memcmp(Buffer.GetData(),"RF89",4)==0)
        {
            int32 Header[4];FMemory::Memcpy(Header,Buffer.GetData()+4,16);
            Width=Header[0];N=Header[1];Refs=Header[2];Count=Header[3];
            if(Width!=1600||N<=0||Refs<=0||Count<=0||20+16LL*N+4LL*Refs+36LL*Count!=Buffer.Num())N=0;
        }
        return false;
    }
    bool Surface(const FVector& P,double Top,double Bottom,double& Z)const
    {
        if(N<=0)return false;
        const int X=FMath::FloorToInt(P.X/Width),Y=FMath::FloorToInt(P.Y/Width);
        const auto* Cells=reinterpret_cast<const FCell*>(Buffer.GetData()+20);
        int L=0,H=N;
        while(L<H)
        {
            const int I=(L+H)/2;
            if(Cells[I].X<X||(Cells[I].X==X&&Cells[I].Y<Y))L=I+1;
            else H=I;
        }
        if(L>=N||Cells[L].X!=X||Cells[L].Y!=Y)return false;
        const FCell& K=Cells[L];
        if(K.Offset<0||K.Size<=0||K.Offset>Refs-K.Size)return false;
        const int32* Index=reinterpret_cast<const int32*>(Cells+N);
        const FFace* Faces=reinterpret_cast<const FFace*>(Index+Refs);
        bool Ok=false;
        for(int I=0;I<K.Size;++I)
        {
            const int32 J=Index[K.Offset+I];
            if(J<0||J>=Count)continue;
            const FFace& F=Faces[J];
            const FVector3f U=F.B-F.A,V=F.C-F.A;
            const double X0=P.X-F.A.X,Y0=P.Y-F.A.Y;
            const double Det=double(U.X)*V.Y-double(U.Y)*V.X;
            if(FMath::Abs(Det)<1.)continue;
            const double S=(X0*V.Y-Y0*V.X)/Det;
            if(S<-.00001||S>1.00001)continue;
            const double T=(Y0*U.X-X0*U.Y)/Det;
            if(T<-.00001||T+S>1.00001)continue;
            const double Here=F.A.Z+S*U.Z+T*V.Z;
            if(Here>=Bottom&&Here<=Top&&(!Ok||Here>Z)){Ok=true;Z=Here;}
        }
        return Ok;
    }
};

void AThamesWalker::WarmRooftops()
{
    if(!Rooftops)Rooftops=MakeShared<FThamesRooftops>();
    Rooftops->Pending();
}
bool AThamesWalker::RoofPoint(const FVector& P,double Top,double Bottom,double& Z)const
{
    if(Top<=Bottom)return false;
    const bool Mesh=Rooftops&&Rooftops->Surface(P,Top,Bottom,Z);
    FHitResult Hit;
    if(Ray(FVector(P.X,P.Y,Top),FVector(P.X,P.Y,Mesh?Z:Bottom),Hit)&&Hit.ImpactNormal.Z>.69)
    {
        Z=Hit.ImpactPoint.Z;return true;
    }
    return Mesh;
}
bool AThamesWalker::RoofSupport(const FVector& At,double Top,double Bottom,FVector& Point) const
{
    double Z=0.;
    if(!RoofPoint(At,Top,Bottom,Z))return false;
    // Use a stable footprint only for the initial landing from flight.
    for(const FVector& Delta:{FVector(14.,0,0),FVector(-14.,0,0),FVector(0,14.,0),FVector(0,-14.,0)})
    {
        double Height=0.;
        if(!RoofPoint(At+Delta,Z+18.5,Z-18.5,Height))return false;
    }
    Point=FVector(At.X,At.Y,Z);
    return true;
}
// Voluntary flight uses full triangle contacts in ThamesContact100. The legacy
// rooftop proxy remains available only to authored course landings.
