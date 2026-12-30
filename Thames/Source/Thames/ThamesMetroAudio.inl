// Private audio-thread state. Only a compact control frame crosses the existing sound lock.
// The city buses, outdoor rain, birds and water do not follow the passenger into the tunnel.
struct FRailCue
{
    float Volume=0,Speed=0,Drive=0,Hiss=0,Alert=0,Gate=0,Air=0;
};
struct FRailMix
{
    FRailCue Current;
    uint32 Bits=63914;
    double A=0,B=0,C=0,Joint=0,Alert=0,Pulse=0;
    float Low=0,Mid=0,Tick=0,Gate=0;
    void Render(float* Out,int CountFrames,float Hz,const FRailCue& Goal)
    {
        if(Goal.Air<=0.f&&Current.Air<.0001f){Current=FRailCue();return;}
        const float U=1.f/Hz;
        const auto Tone=[U](double& Phase,double F)->float
        {
            Phase+=F*U;
            if(Phase>1.)Phase-=1.;
            return FMath::Sin(float(Phase*UE_DOUBLE_TWO_PI));
        };
        for(int k=0;k<CountFrames;++k)
        {
            auto Smooth=[U](float& X,float Z,float Rate){X+=(Z-X)*U*Rate;};
            Smooth(Current.Air,Goal.Air,10.f);
            Smooth(Current.Volume,Goal.Volume,12.f);
            Smooth(Current.Drive,Goal.Drive,8.f);
            Smooth(Current.Speed,Goal.Speed,34.f);
            Smooth(Current.Hiss,Goal.Hiss,18.f);
            Smooth(Current.Alert,Goal.Alert,124.f);
            Smooth(Current.Gate,Goal.Gate,184.f);
            Bits=1664525u*Bits+1013904223u;
            const float Noise=float(Bits>>9)*(2.f/8388608.f)-1.f;
            Smooth(Low,Noise,1061.f);Smooth(Mid,Noise,5871.f);
            const float V=Current.Speed;
            const float H=Tone(A,45.+V*2.19);
            const float Motor=Tone(B,88.+V*19.42);
            const float Wire=Tone(C,187.+V*31.8);
            Joint+=V*U/16.8;
            if(Joint>=1.)Joint-=1.;
            const float Distance=float(Joint*16.8);
            Tick=FMath::Max(0.f,1.f-4.35f*FMath::Min(Distance,FMath::Abs(Distance-2.131f)));
            float Body=.0048f*Current.Air*Mid+(.035f*Low+.0047f*H)*Current.Air;
            Body+=Current.Volume*(V*.00092f*(H+5.4f*Low+.62f*Mid)+Tick*FMath::Min(V*.016f,.16f)*Low+
                Current.Drive*(.0066f*Motor+.0029f*Wire));
            const float Call=Tone(Alert,814.)*.041f*Current.Alert+Tone(Pulse,1350.)*.052f*Current.Gate;
            const float Air=Current.Hiss*(.015f*Noise+.038f*Mid+.014f*Low);
            Out[k*2]+=32768.f*(Body+Call+Air*.918f);
            Out[k*2+1]+=32768.f*(Body*.969f+Call*.948f+Air+.00281f*Mid*Current.Air);
        }
    }
};
