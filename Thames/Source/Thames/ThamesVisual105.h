#pragma once

// No renderer dependency. The same resolved settings feed the UI, world,
// streamed foliage, light pool and console. -1 follows the old profile.
// Never write display resolution, DLSS, frame pacing or accessibility here.
struct FThamesVisual105
{
    enum Channel : int {
        Bounce,Glass,Sun,Lamps,Contact,Mist,Tree,Turf,Blade,Model,Texture,Glow,Sharp,N
    };
    static constexpr int Limit(int K){return K==Blade?1:K==Mist||K==Glow?4:3;}
    struct View {
        int Tier=0;
        int Steps[N]{};
        int operator[](int K) const {return Steps[K];}
        int Match() const;
        int Pool() const {return (*this)[Lamps]==3?4:(*this)[Lamps]==0?1:2;}
        int GrassEnd() const {
            constexpr int Distance[]={2230,3260,5500,12200};
            return Distance[(*this)[Turf]];
        }
        int CanopyEnd() const {
            constexpr int Distance[]={1620,2460,7200,10700};
            return Distance[(*this)[Tree]];
        }
        int Pixel() const {
            constexpr int Size[]={24,24,20,16,8};
            return Size[(*this)[Mist]];
        }
        int Layers() const {
            constexpr int Size[]={48,48,56,64,96};
            return Size[(*this)[Mist]];
        }
        int MiB() const {
            constexpr int Size[]={1216,1536,1536,1856};
            return Size[(*this)[Texture]];
        }
        float Bias() const {
            constexpr float Values[]={1.26f,.95f,.52f,-1.f};
            return Values[(*this)[Sun]];
        }
        float Edge() const {
            constexpr float Values[]={1.54f,1.31f,1.16f,.68f};
            return Values[(*this)[Model]];
        }
        int Filter() const {
            constexpr int Samples[]={4,8,16,16};
            return Samples[(*this)[Texture]];
        }
        float Detail() const {
            constexpr float Gain[]={0.f,.23f,.35f,.52f};
            return Gain[(*this)[Sharp]];
        }
    };

    int Stored[N]{};
    bool Use105=false;  // Explicit new preset. Preserve the historical defaults on old profiles.
    FThamesVisual105(){Clear();}
    void Clear(){for(int& V:Stored)V=-1;}
    void SetStored(int K,int V){if(K>=0&&K<N)Stored[K]=(V>=0&&V<=Limit(K))?V:-1;}
    bool Any() const {for(int V:Stored)if(V>=0)return true;return false;}
    static int Recipe(int Tier){return Tier==0?0:Tier==1?1:2;}

    View Read(int Photo,int Walk,int Method) const {
        const int Base=Photo?3:Walk==2?0:Walk==1?1:2;
        const int Mode=Method<0?(Photo?2:0):Method;
        // The fallback values reproduce the 104 renderer, including the common
        // walk texture budget, when the player has not changed these controls.
        View Out;
        Out.Tier=Base;
        for(int& V:Out.Steps)V=Base;
        Out.Steps[Bounce]=!Mode?0:Base?Base:1;
        Out.Steps[Glass]=Mode==2?(Base==3?3:2):Base?1:0;
        Out.Steps[Contact]=Base;
        Out.Steps[Mist]=Base+1;
        Out.Steps[Blade]=int(Base>=2);
        Out.Steps[Glow]=Use105?Base+1:Photo?4:3;
        Out.Steps[Sharp]=Photo?1:2;
        if(!Use105&&!Photo){Out.Steps[Model]=2;Out.Steps[Texture]=2;}
        for(int I=0;I<N;I++)
            if(Stored[I]>=0&&Stored[I]<=Limit(I))Out.Steps[I]=Stored[I];
        // An old L hotkey or explicit command line remains authoritative.
        if(!Mode)Out.Steps[Bounce]=0;
        else if(!Out.Steps[Bounce])Out.Steps[Bounce]=1;
        if(Mode==2){if(Out.Steps[Glass]<2)Out.Steps[Glass]=2;}
        else if(Out.Steps[Glass]>1)Out.Steps[Glass]=1;
        return Out;
    }
    void Choose(int I,int& Photo,int& Walk,int& Method){
        if(I<0||I>3)return;
        Clear();Use105=true;
        Photo=I==3?1:0;Walk=I==3?0:2-I;Method=Recipe(I);
    }
    void Edit(int K,int V,int Photo,int Walk,int& Method){
        if(K<0||K>=N||V<0||V>Limit(K))return;
        auto Old=Read(Photo,Walk,Method);
        if(Old[K]==V)return;
        // UE software Lumen requires a diffuse scene for scene reflections.
        // Changing a dependent control only touches the necessary companion.
        if(K==Bounce||K==Glass){
            int Diffuse=K==Bounce?V:Old[Bounce], Specular=K==Glass?V:Old[Glass];
            if(!Diffuse&&Specular>=2){
                if(K==Glass)Diffuse=1;
                else Specular=1;
            }
            Method=Specular>=2?2:Diffuse?1:0;
            Stored[Bounce]=Stored[Glass]=-1;
            const auto Base=Read(Photo,Walk,Method);
            if(Diffuse!=Base[Bounce])Stored[Bounce]=Diffuse;
            if(Specular!=Base[Glass])Stored[Glass]=Specular;
        }else{
            Stored[K]=-1;
            if(Read(Photo,Walk,Method)[K]!=V)Stored[K]=V;
        }
    }
    void MethodChanged(){Stored[Bounce]=Stored[Glass]=-1;}
};

inline int FThamesVisual105::View::Match() const
{
    FThamesVisual105 Control;
    int Photo=0,Walk=0,Method=0;
    Control.Choose(Tier,Photo,Walk,Method);
    const auto Recipe105=Control.Read(Photo,Walk,Method);
    for(int I=0;I<N;++I)if(Steps[I]!=Recipe105[I])return -1;
    return Tier;
}
