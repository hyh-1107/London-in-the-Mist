// Called only from the procedural audio callback, all positions already reduced on the game thread.
struct FHeel100
{
    float L=0,R=0,Pitch=1,Colour=1;
    int32 Id=0;
};
struct FWater100
{
    float Air=0,Enclosure=0,Bank=0,Pan=0,Door=0;
    float FootTone=.82f,FootRate=1.f;
    float Vault103=0.f,Echo103=.027f;
    FHeel100 Gait[4];
    int32 Serial=0,Say=0,Line=-1;
    bool bTransit=false,bFreeze=false;
};
struct FTide100
{
    TSharedPtr<FThamesCall100,ESPMode::ThreadSafe> PA;
    float Slice=0,Gust=0,Low=0,Weather=0,Lap[2]={},Crest[2]={},Hull[2]={};
    float Air=0,Room=0,Bank=0,Pan=0,Door=0,Drive=0;
    float Comb[2][4096]={};int Cursor=0;
    float Wet103=0.f,Time103=.027f,Return103[2]={};
    float Bed[2]={},Duck=1;
    int32 Said=0,Line=-1;double At=0;
    uint32 Rand=177791u;
    float White(){
        Rand=1664525u*Rand+1013904223u;
        return float(Rand>>8)*(1.f/8388608.f)-1.f;
    }
    void PublicAddress(const FWater100& In)
    {
        if(!In.bTransit){Line=-1;At=0;}
        if(In.Say!=Said){
            Said=In.Say;
            Line=In.bTransit?In.Line:-1;At=0;
        }
        if(Line>=0 && PA && PA->Ready.load(std::memory_order_acquire)>0 && int32(At)+1>=PA->Lines[Line].Num())Line=-1;
    }
    void Render(float* Out,int N,float Hz,const FWater100& In,const FRailCue& Rail)
    {
        const TArray<float>* Talk=Line>=0&&PA&&PA->Ready.load(std::memory_order_acquire)>0?&PA->Lines[Line]:nullptr;
        const float Target=In.bFreeze?.039f:Talk?.33f:Rail.Alert>.1f||Rail.Gate>.1f?.56f:1.f;
        const float R=1.f-FMath::Exp(-1.f/(Hz*(Duck>Target?.043f:.33f)));
        const float A=1.f-FMath::Exp(-6.45f/Hz);
        const float Slow=1.f-FMath::Exp(-1.86f/Hz);
        const float Tick=1.f/Hz;
        const float ToRate=48000.f/Hz;
        const float Lp=FMath::Min(1.f,.021f*ToRate),Hi=FMath::Min(1.f,.123f*ToRate);
        const int Delay=FMath::Clamp(FMath::RoundToInt(.042f*Hz),64,4000);
        for(int k=0;k<N;++k){
            Air+=A*(In.Air-Air);Room+=A*(In.Enclosure-Room);Bank+=A*(In.Bank-Bank);
            Pan+=A*(In.Pan-Pan);Door+=A*(In.Door-Door);
            Wet103+=A*1.72f*(In.Vault103-Wet103);
            Time103+=((Wet103<.001f)?1.f:A*.86f)*(In.Echo103-Time103);
            Duck+=R*(Target-Duck);
            const float Q=White();
            Gust+=Slow*(Q-Gust);
            Weather+=.00131f*ToRate*(Q-Weather);
            Low+=Lp*(Q-Low);
            // Smoothed broad gusts. No idling traffic, beds of people or prerecorded footfalls.
            const float Flare=FMath::Clamp(Gust*44.f+.73f,.37f,1.42f);
            const float Wind=Air*(Low-Weather)*Flare*1630.f;
            Slice-=Tick;
            if(Slice<0.f){
                Slice=.295f+(White()+1.f)*1.777f;
                Drive=FMath::Min(1.f,Drive+Bank*(.51f+White()*.31f));
            }
            Drive-=(1.945f*Tick)*Drive;
            float Voice=0;
            if(Talk&&!In.bFreeze){
                int I=int(At);
                if(I+1<Talk->Num()){
                    Voice=FMath::Lerp((*Talk)[I],(*Talk)[I+1],float(At-I));
                    At+=22050./Hz;
                }
            }
            for(int C=0;C<2;++C){
                const float V=White();
                Bed[C]+=.051f*ToRate*(V-Bed[C]);
                Lap[C]+=Hi*(V-Lap[C]);
                Hull[C]+=Lp*(Lap[C]-Hull[C]);
                Crest[C]+=A*1.72f*(Drive-Crest[C]);
                const float Current=(Hull[C]*1830.f+(Lap[C]-Hull[C])*442.f)*Bank;
                const float Splash=Crest[C]*(Lap[C]*1320.f+(V-Lap[C])*137.f);
                const float Environment=Wind+Bed[C]*(Air*118.f+Room*115.f)+(Current+Splash)*(1.f+(C?Pan:-Pan));
                const float Mechanism=Door*(Bed[C]*1710.f+Hull[C]*1420.f);
                const int j=k*2+C;
                const int DelayRead=(Cursor-Delay+4096+C*97)&4095;
                float Early=Comb[C][DelayRead];
                const float Mix=Out[j]+Environment+Mechanism;
                Comb[C][Cursor]=Mix+Early*.11f;
                // Read-only height-dependent return from the existing delay.
                // No new loops or feedback on empty banks; leave PA dry.
                float Vault=0.f;
                if(Wet103>.0005f && !In.bTransit){
                    const float Path=FMath::Clamp(Time103*Hz+float(C*47),3.f,4093.f);
                    const int Back=int(Path);
                    const float Tap=FMath::Lerp(Comb[C][(Cursor-Back+4096)&4095],
                        Comb[C][(Cursor-Back+4095)&4095],Path-float(Back));
                    Return103[C]+=FMath::Min(.72f,.251f*ToRate)*(Tap-Return103[C]);
                    Vault=Return103[C]*Wet103*.153f;
                }else Return103[C]=0.f;
                Out[j]=(Mix+Room*Early*.185f+Vault)*Duck+Voice*(C?.974f:1.f);
            }
            Cursor=(Cursor+1)&4095;
        }
    }
};
