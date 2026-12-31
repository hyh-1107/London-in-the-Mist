// Contacts only. The character graph owns cadence, stride and support height.
// Run on the game thread after the final IK and before the audio snapshot.
struct FBoots107
{
    struct FFoot {
        float Height=0.f,High=0.f;
        bool Ready=false;
    } Foot[2];
    float Last=1.f,Clock=0.f,Recent=0.f,Flight=0.f,Platform=0.f,Pending=0.f;
    bool LastLanding=false;
    int32 Index=0,Clip=-1,Side=0,Source=0;
    int32 Previous[3]={-1,-1,-1};
    float Rate=1.f,Strength=0.f,Colour=1.f;
    bool Inspect=false;
    uint32 State=17011237u;
    uint32 Roll(){
        State=1664525u*State+1013904223u;
        return State>>8;
    }
    void Mark(int32 Shoe,float Speed,const FWater100& Environment,float Volume,int32 Material,bool Landing){
        const float Run=FMath::SmoothStep(169.f,352.f,Speed);
        // Independent sample groups keep a sprint from sounding like a sped-up walk.
        const int Group=Material==3?2:(Run>.51f||Landing?1:0);
        static constexpr int32 Walk[]={0,1,2,4,5,8,12,14},Sprint[]={3,6,7,9,10,11,13,15};
        const int Range=Group==2?7:8;
        int Pick=int(Roll()%Range);
        if(Previous[Group]==Pick)Pick=(Pick+1+int(Roll()%(Range-1)))%Range;
        Previous[Group]=Pick;
        Clip=Group==2?16+Pick:(Group==0?Walk[Pick]:Sprint[Pick]);
        Side=Shoe;
        Rate=(.950f+.001f*float(Roll()%67)+.026f*Run)*Environment.FootRate;
        Strength=Volume*(Landing?1.26f:FMath::Clamp(.25f+Speed*.00303f,.38f,1.15f))*(.944f+.001f*float(Roll()%106));
        Colour=Environment.FootTone;
        Last=0.f;LastLanding=Landing;++Index;
    }
    void Sense(const FThamesRig& Rig,float Speed,float Delta,bool Air,bool Inhibit,bool Rail,const FWater100& Environment,float Volume,int32 Material){
        Clock+=Delta;Last+=Delta;
        const int32 Input=Rig.SoleSource107;
        const bool Ground=!Inhibit&&!Rail&&!Air&&Rig.bMeasureFeet;
        if(!Inhibit&&!Rail&&Air)Flight+=Delta;
        // The physics capsule can land before the animation plants a shoe.
        // Wait for that first plant, including stationary landings, but never
        // leave an impact armed across a view change, teleport or missing rig.
        if(!Ground||Delta>.15f)Pending=0.f;
        else if(Flight>.14f)Pending=.18f;
        const bool Land=Pending>0.f&&(Input==0||FMath::Min(Rig.Sole107[0],Rig.Sole107[1])<=.50f||Delta>=Pending);
        Pending=Land?0.f:FMath::Max(0.f,Pending-Delta);
        if(!Air||Inhibit||Rail)Flight=0.f;
        const bool Valid=Ground&&Speed>6.f&&Input!=0&&Delta>0.f&&Delta<=.15f;
        Recent=FMath::Max(Speed,Recent-Delta*1020.f);
        const int Old=Index;
        if(!Valid||Input!=Source){
            for(auto& F:Foot)F={};
            Source=Valid?Input:0;
            if(!Valid)Recent=0.f;
        }
        if(Land&&Last>.085f){
            for(auto& F:Foot)F={};
            Mark(Input!=0&&Rig.Sole107[1]<Rig.Sole107[0]?1:0,Speed,Environment,Volume,Material,true);
        }
        if(Valid&&!Land&&Pending<=0.f){
            // Hysteresis excludes weight shifts, normal tilt and the last frames
            // of stopping, yet each foot can re-arm separately when backstepping.
            for(int s=0;s<2;++s){
                auto& F=Foot[s];
                const float H=Rig.Sole107[s];
                if(H>1.55f){F.Ready=true;F.High=FMath::Max(H,F.High);}
                if(F.Ready&&H<=.50f&&H<F.Height){
                    if(Last>=(LastLanding?.136f:.092f)&&Recent>14.f)Mark(s,Recent,Environment,Volume,Material,false);
                    F.Ready=false;F.High=0.f;
                }
                F.Height=H;
            }
        }
        // Platform travel has no visible avatar graph. This is the only
        // distance clock and never runs concurrently with an animated shoe.
        if(Rail&&!Inhibit&&!Air&&Speed>8.f){
            Platform+=Delta*Speed;
            const float Width=FMath::Lerp(67.f,103.f,FMath::SmoothStep(148.f,350.f,Speed));
            if(Platform>=Width&&Last>.10f){
                Platform=FMath::Fmod(Platform,Width);Mark(Side^1,Speed,Environment,Volume,Material,false);
            }
        }else Platform=0.f;
        if(Inspect){
            THAMES_EVENT96(Display,TEXT("SOLE107 t=%.5f model=%d valid=%d p=%.1f phase=%.4f l=%.3f r=%.3f side=%d sample=%d hit=%d land=%d air=%d rail=%d k=%d serial=%d"),
             Clock,Input,int(Valid),Speed,Rig.StepPhase107,Rig.Sole107[0],Rig.Sole107[1],Side,Clip,int(Index!=Old),int(Land),int(Air),int(Rail),Material,Index);
        }
    }
};
