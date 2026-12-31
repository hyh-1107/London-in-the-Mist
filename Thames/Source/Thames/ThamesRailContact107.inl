namespace ThamesCircuit96
{
    namespace Edge107
    {
        static FIntPoint Cell(FVector P){return {int32(FMath::FloorToInt(P.X*.001)),int32(FMath::FloorToInt(P.Y*.001))};}
        static FVector Flat(const FVector& A){return FVector(A.X,A.Y,0.);}
        // Translating segment against a stationary capsule. Test both ends
        // of both segments. This includes the free ends of branch barriers.
        static void Cast(const FVector& Dot,const FVector& Move,
                         const FVector& P,const FVector& Q,double Radius,
                         bool Invert,const FEdge107& Edge,double Shoe,double Crown,int32 Part,FTouch107& Best)
        {
            const FVector Axis=Flat(Q-P);
            const double Len=Axis.Size2D();
            if(Len<.001)return;
            const FVector Tangent=Axis/Len;
            const FVector Left(-Tangent.Y,Tangent.X,0.);
            const FVector Delta=Flat(Dot-P);
            const double Along=Delta|Tangent;
            const double Advance=Move|Tangent;
            const double Dist=Delta|Left;
            const double Rate=Move|Left;
            const auto Hit=[&](double T,FVector Normal,double U) {
                if(T<0.||T>Best.T||((Move|Normal)>=-.0001))return;
                const double Z=Invert?Dot.Z:FMath::Lerp(P.Z,Q.Z,FMath::Clamp(U/Len,0.,1.));
                if(Shoe>Z+Edge.High||Crown<Z-2.)return;
                Best.T=T;Best.Normal=Invert?-Normal:Normal;Best.Id=Edge.Tag;Best.Part=Part;
            };
            if(FMath::Abs(Rate)>1.e-6&&Dist*Rate<=0.){
                const double Sign=Rate>0.?-1.:1.;
                const double T=FMath::Max(0.,(Sign*Radius-Dist)/Rate);
                const double U=Along+Advance*T;
                if(T<=Best.T&&U>=0.&&U<=Len)Hit(T,Left*Sign,U);
            }
            if(Invert)return;  // end/end contacts already tested in the forward pair
            const double Den=Move.SizeSquared2D();
            if(Den<1.e-9)return;
            for(double U:{0.,Len}){
                const FVector V=Delta-U*Tangent;
                const double S=V|Move;
                if(S>=0.)continue;
                const double D=S*S-Den*(V.SizeSquared2D()-Radius*Radius);
                if(D<0.)continue;
                const double T=FMath::Max(0.,(-S-FMath::Sqrt(D))/Den);
                if(T>Best.T)continue;
                const double X=Along+Advance*T;
                if(U==0.?X>.001:X<Len-.001)continue;
                Hit(T,(V+Move*T).GetSafeNormal2D(),U);
            }
        }
    }
    void FRails107::Add(FVector A,FVector B,double Half,double High,int32 Tag)
    {
        if(!Tag||FVector::DistSquared2D(A,B)<.01)return;
        const int32 Index=Segments.Add({A,B,Half,High,Tag});
        const FVector Extra(Half+128.);
        const auto Lo=Edge107::Cell(A.ComponentMin(B)-Extra),Hi=Edge107::Cell(A.ComponentMax(B)+Extra);
        for(int X=Lo.X;X<=Hi.X;++X)for(int Y=Lo.Y;Y<=Hi.Y;++Y)Cells.FindOrAdd(FIntPoint(X,Y)).Add(Index);
    }
    FTouch107 FRails107::Sweep(const FVector& At,const FVector& Dir,const FVector& Travel,int Model)const
    {
        FTouch107 Hit;
        const auto Move=Edge107::Flat(Travel);
        if(Move.SizeSquared2D()<1.e-8)return Hit;
        const auto& B=ThamesCycles102::Item(Model);
        const FVector Side(-Dir.Y,Dir.X,0.);
        const auto Start=Edge107::Cell(At),End=Edge107::Cell(At+Move);
        const double LowX=FMath::Min(At.X,At.X+Move.X)-123.,HighX=FMath::Max(At.X,At.X+Move.X)+123.;
        const double LowY=FMath::Min(At.Y,At.Y+Move.Y)-123.,HighY=FMath::Max(At.Y,At.Y+Move.Y)+123.;
        for(int X=FMath::Min(Start.X,End.X);X<=FMath::Max(Start.X,End.X);++X)
        for(int Y=FMath::Min(Start.Y,End.Y);Y<=FMath::Max(Start.Y,End.Y);++Y){
            const auto* Bucket=Cells.Find(FIntPoint(X,Y));
            if(!Bucket)continue;
            for(int32 K:*Bucket){
                const auto& E=Segments[K];
                if(FMath::Max(E.A.X,E.B.X)+E.Half<LowX||FMath::Min(E.A.X,E.B.X)-E.Half>HighX||
                   FMath::Max(E.A.Y,E.B.Y)+E.Half<LowY||FMath::Min(E.A.Y,E.B.Y)-E.Half>HighY||
                   FMath::Max(E.A.Z,E.B.Z)+E.High<At.Z||FMath::Min(E.A.Z,E.B.Z)>At.Z+135.)continue;
                const auto Test=[&](const FVector& A,const FVector& Z,double R,double Floor,double Top,int Part){
                    if(FMath::Max(E.A.Z,E.B.Z)+E.High<At.Z+Floor||FMath::Min(E.A.Z,E.B.Z)>At.Z+Top+2.)return;
                    const double Radius=R+E.Half;
                    for(const FVector& P:{A,Z})Edge107::Cast(P,Move,E.A,E.B,Radius,false,E,At.Z+Floor,At.Z+Top,Part,Hit);
                    for(const FVector& P:{E.A,E.B})Edge107::Cast(P,-Move,A,Z,Radius,true,E,At.Z+Floor,At.Z+Top,Part,Hit);
                };
                // Hub and rim dimensions share the garage's table, in cm.
                const double Front=B.Front*.965,Rear=B.Back*.965;
                Test(At+Dir*(Rear-B.BackR*.965+2.7),At+Dir*(Front+B.FrontR*.965-2.7),2.7,0.,2.*B.FrontR,1);
                Test(At-Dir*12.,At+Dir*17.,14.,15.,65.,2);
                const FVector Bar=At+Dir*(Model==4?32.8:37.6);
                const double Rise=Model==4?103.:105.+B.SeatRise;
                Test(Bar-Side*20.,Bar+Side*20.,3.3,Rise-5.5,Rise+5.5,3);
                if(Model==4){
                    for(double Sign:{-1.,1.}){
                        const auto Hub=At+Dir*Rear+Side*(Sign*20.);
                        Test(Hub-Dir*11.,Hub+Dir*11.,3.5,0.,30.,4);
                    }
                }
            }
        }
        return Hit;
    }
}
