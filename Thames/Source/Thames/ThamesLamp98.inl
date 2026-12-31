// Only included by ThamesRaceFrame98.cpp. Material is soft-loaded with bicycle assets.
struct FTube
{
    FVector Origin;
    TArray<FVector> V;
    TArray<FColor> Color;
    TArray<FVector2D> UV,Timing;
    TArray<int32> Tri;
    explicit FTube(FVector Base):Origin(Base){}
    void Beam(FVector A,FVector B,FVector Face,double Width,FColor Light,float Phase=0.,float Strength=1.f)
    {
        const FVector Side=((B-A)^Face).GetSafeNormal()*Width;
        if(Side.IsNearlyZero())return;
        const int First=V.Num();
        V.Append({A-Side-Origin,A+Side-Origin,B+Side-Origin,B-Side-Origin});
        UV.Append({FVector2D(0,-1),FVector2D(0,1),FVector2D(1,1),FVector2D(1,-1)});
        for(int n=0;n<4;++n){Timing.Emplace(Phase,Strength);Color.Add(Light);}
        Tri.Append({First,First+1,First+2,First,First+2,First+3});
    }
    void Build(UProceduralMeshComponent* Kit,const ThamesCircuit96::FCircuit& C,const FThamesLife& Life)
    {
        using namespace ThamesCircuit96;
        const FSoftObjectPath Path(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98"));
        auto* Glow=Cast<UMaterialInterface>(Path.ResolveObject());
        if(!Glow)return;
        const auto& R=C.Meta();
        const FVector Up=FVector::UpVector;
        const FColor Amber(255,136,24),Blue(32,126,252);
    for(const auto& P:C.Fx.Marks){
        const bool Board=P.Kind==EGift98::Ramp;
        if(P.Kind!=EGift98::Strip&&!Board)continue;
        const FVector Y=(Up^P.Dir);
        const FColor Dye=P.Cut||Board?Amber:P.Branch?FColor(153,83,247):Blue;
        const int N=Board?3:P.Cut?2:P.Branch?3:4;
        const double Pitch=2.*P.Radius/N;
        auto Pt=[&](double Q,double S){return P.At+P.Dir*Q+Y*S+Up*(3.5+P.Slope*Q+P.Cross106*S+(Board?(Q/P.Radius+1.)*15.5:0.));};
        for(double Sign:{-1.,1.}){
            for(int i=0;i<N;++i){
                const double Q=-P.Radius+i*Pitch;
                Beam(Pt(Q+36.,104.*Sign),Pt(Q+104.,24.*Sign),Up,17.,Dye,i*1.75f,.75f);
                Beam(Pt(Q+63.,104.*Sign),Pt(Q+131.,24.*Sign),Up,6.,Dye,i*1.75f,.61f);
                Beam(Pt(Q+2.,120.*Sign),Pt(Q+Pitch*.74,120.*Sign),Up,6.,Dye,i*1.15f,.82f);
                Beam(Pt(Q+Pitch*.78,120.*Sign),Pt(Q+Pitch*.91,120.*Sign),Up,5.,FColor(230,238,255),i,.71f);
            }
        }
    }
    // Route selection and lane paint belong to the rider's dynamic guide, not to the pads.
    if(R.Split())
        {
            const FVector A=R.Cut.Sample(R.Toe)+Up*1.9;
            const FVector B=R.Cut.Sample(R.Lip)+Up*1.9;
            const FVector Side=(Up^(B-A)).GetSafeNormal()*R.Width*.47;
            for(double S:{-1.,1.})Beam(A+Side*S,B+Side*S,Up,12.,Amber,.5f,.92f);
            Beam(B-Side,B+Side,Up,14.,Amber);
            if(R.Pier)
            {
                FVector O=R.Cut.Sample(R.Lip+572.),P=R.Cut.Sample(R.Edge);O.Z=P.Z=R.Roof+2.4;
                const FVector Y=(Up^(P-O)).GetSafeNormal()*R.Width*.50;
                for(double S:{-1.,1.})Beam(O+Y*S,P+Y*S,Up,12.,Amber);
            }
        }
        Flush99(Kit);
    }
    void Flush99(UProceduralMeshComponent* Kit){
        const FSoftObjectPath Asset99(TEXT("/Game/Thames/Surfaces/M_Ribbon98.M_Ribbon98"));
        auto* Glow=Cast<UMaterialInterface>(Asset99.ResolveObject());
        if(!Glow)return;
        if(Tri.Num()<3)return;
        Kit->SetMaterial(1,Glow);
        Kit->CreateMeshSection(1,V,Tri,TArray<FVector>(),UV,Timing,TArray<FVector2D>(),TArray<FVector2D>(),Color,TArray<FProcMeshTangent>(),false);
    }
};