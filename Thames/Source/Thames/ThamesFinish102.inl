// Kilometre-scale ribbons are deliberately excluded. Bicycle hardware is
// measured in cm, in rider space: X forward, Y right, Z up. The existing
// bicycle's cooked PBR palette provides varnish, steel, brass and rubber.
// One extra section is shared by the *local* rider's actuated parts.
enum EMetal102 : int { Ink102=12,Carbon102=19,Alu102=20,Enamel102=21,Anodised102=10,Cherry102=22,Forest102=18 };
struct FFittings
{
    static constexpr int Budget=544;
    TArray<FVector> V,N;
    TArray<FVector2D> UV,Key,Finish;
    TArray<FProcMeshTangent> Frames;
    TArray<int32> I;
    bool Full=false;
    void Begin(){
        V.Reset(Budget*4);N.Reset(Budget*4);UV.Reset(Budget*4);Key.Reset(Budget*4);Finish.Reset(Budget*4);
        Frames.Reset(Budget*4);Full=false;
    }
    void Face(FVector A,FVector B,FVector C,FVector D,const FVector& Axis,int Coat)
    {
        if(V.Num()>=Budget*4){Full=true;return;}
        FVector U=(B-A).GetSafeNormal(),W=(U^(D-A)).GetSafeNormal();
        if(W.IsNearlyZero())return;
        if((W|Axis)<0.){Swap(B,D);U=(B-A).GetSafeNormal();W=-W;}
        const FVector Perp=W^U;
        const double Shift=V.Num()*.0031;
        for(const FVector& P:{A,B,C,D}){
            V.Add(P);N.Add(W);Frames.Emplace(U,false);
            UV.Emplace(((P-A)|U)*.01+Shift,((P-A)|Perp)*.01);
            Key.Emplace(80.5/512.,-Coat-.074);Finish.Emplace(.9375,1.);
        }
    }
    // Chamfer with a distinct rolled lip on the outer face. Winding is fixed
    // per quad so mirrored mechanisms receive the same highlight.
    void Inset(FVector Mid,FVector U,FVector V0,FVector Rim,int Coat,int Trim,double Offset=.84)
    {
        const FVector A=Mid-U-V0,B=Mid+U-V0,C=Mid+U+V0,D=Mid-U+V0;
        const FVector O=Mid+Rim,P=U*Offset,Q=V0*Offset;
        const FVector J=O-P-Q,K=O+P-Q,L=O+P+Q,M=O-P+Q;
        Face(J,K,L,M,Rim,Coat);
        Face(A,B,K,J,-V0+Rim,Trim);Face(B,C,L,K,U+Rim,Trim);
        Face(C,D,M,L,V0+Rim,Trim);Face(D,A,J,M,-U+Rim,Trim);
        Face(A,B,C,D,-Rim,Ink102);
    }
    void Rod(FVector A,FVector B,double RA,double RB,int Coat,int Seg=7,bool Tip=false)
    {
        const FVector D=(B-A).GetSafeNormal();
        if(D.IsNearlyZero()||RA+RB<.01)return;
        const FVector Ax=(D^(FMath::Abs(D.Z)<.96?FVector::UpVector:FVector::RightVector)).GetSafeNormal();
        const FVector Ay=D^Ax;
        FVector L=Ax;
        for(int J=1;J<=Seg;++J){
            const double T=2.*UE_DOUBLE_PI*J/Seg;
            const FVector R=Ax*FMath::Cos(T)+Ay*FMath::Sin(T);
            Face(A+L*RA,B+L*RB,B+R*RB,A+R*RA,L+R,Coat);
            if(Tip)Face(B,B+L*RB,B+R*RB,B+R*RB,D,Coat);
            L=R;
        }
    }
    void Cowl(FVector O,FVector X,FVector Y,double R0,double R1,double A0,double A1,double H,int Seg,int Tone,int Border)
    {
        const FVector D=(X^Y).GetSafeNormal();
        auto P=[&](double U){return X*FMath::Cos(U)+Y*FMath::Sin(U);};
        auto L=P(A0);
        for(int J=1;J<=Seg;++J){
            const auto R=P(FMath::Lerp(A0,A1,J/double(Seg)));
            const auto A=O+L*R0,B=O+L*R1,C=O+R*R1,E=O+R*R0;
            const auto Z=D*H;
            Face(A+Z,B+Z,C+Z,E+Z,Z,Tone);
            Face(A,B,C,E,-Z,Carbon102);
            Face(B,C,C+Z,B+Z,L+R,Border);Face(A,E,E+Z,A+Z,-L-R,Border);
            if(J==1)Face(A,B,B+Z,A+Z,L^D,Border);
            if(J==Seg)Face(E,C,C+Z,E+Z,D^R,Border);
            L=R;
        }
    }
    void Flush(UProceduralMeshComponent& P,UStaticMesh* Skin){
        if(!Skin||V.IsEmpty()){
            if(P.GetNumSections()>1&&P.IsMeshSectionVisible(1))P.SetMeshSectionVisible(1,false);
            return;
        }
        V.SetNumZeroed(Budget*4);N.SetNumZeroed(Budget*4);UV.SetNumZeroed(Budget*4);
        Key.SetNumZeroed(Budget*4);Finish.SetNumZeroed(Budget*4);Frames.SetNum(Budget*4);
        if(P.GetNumSections()<2){
            if(!I.Num()){
                I.Reserve(Budget*6);
                for(int J=0;J<Budget*4;J+=4)I.Append({J,J+2,J+1,J,J+3,J+2});
            }
            P.SetMaterial(1,Skin->GetMaterial(0));P.CreateMeshSection(1,V,I,N,UV,Key,Finish,{},{},Frames,false);
        }else{
            P.UpdateMeshSection(1,V,N,UV,Key,Finish,{},{},Frames);
            if(!P.IsMeshSectionVisible(1))P.SetMeshSectionVisible(1,true);
        }
    }
};
