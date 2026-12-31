#pragma once
#include <cmath>
#include <cstdint>

// Tyre and drivetrain synthesizer. Centred road contact, cassette on the
// right and decorrelated left/right slipstream. Sample counts never drive
// a change in pitch. No samples, engine objects or allocation in this path.
namespace ThamesSound105 {
struct Input
{
    float metres=0,rpm=0,rain=0,brake=0,air=0,jet=0,ping=0,hit=0,rough=0;
    int gear=0;
    std::uint32_t hits=0;
    float volume=.6f;
    bool race=false;
};
struct Bike
{
    struct Flow {
        float rumble=0,tread=0,grit=0,eddy=0,wind=0,dc=0;
        void Read(float road,float breeze,float roll,float band,float low,float wide,float air,float hp){
            rumble+=(road-rumble)*low;tread+=(road-tread)*roll;grit+=(road-grit)*band;
            eddy+=(breeze-eddy)*wide;wind+=(breeze-wind)*air;
            dc+=(wind-dc)*hp;
        }
    } a,b;
    std::uint32_t seed=145959u,hits=0;
    float s=0,c=0,press=0,wet=0,lift=0,jet=0,ratchet=0,stroke=0,rough=0;
    float click=0,shift=0,impact=0,landing=0,oldAir=0,oldPing=0,clasp=1,ring=0;
    int gear=0;
    float level=.6f;
    float Noise(){
        seed=1664525u*seed+1013904223u;
        return float(seed>>9)*.0000002384185791f-1.f;
    }
    // Add bipolar PCM, same scale as the ambient sound bank. Return the
    // stem mean square only for the QA meter, before user volume and limiter.
    float Mix(float* out,int frames,float rate,const Input& in,bool meter){
        if(frames<=0||rate<8000.f)return 0;
        if(in.hits!=hits){if(in.gear)impact=in.hit;hits=in.hits;}
        if(in.gear!=gear&&gear&&in.gear&&in.metres>.45f)shift=1;
        if(in.air<.5f&&oldAir>.5f&&in.gear)landing=1;
        if(in.ping>oldPing+.089f)clasp=0.f;
        oldAir=in.air;oldPing=in.ping;gear=in.gear;
        if(in.metres<.01f&&s<.01f&&impact<.0001f&&landing<.0001f&&shift<.0001f&&clasp>.24f){
            s=c=press=wet=lift=jet=click=rough=0.f;level=in.volume;return 0.f;
        }
        const float dt=1.f/rate;
        auto pole=[dt](float f){return 1.f-std::exp(-6.2831853f*f*dt);};
        const float roll=pole(588.f+in.metres*34.f),band=pole(4550.f),low=pole(164.f);
        const float wide=pole(66.f),air=pole(183.f+14.f*in.metres),hp=pole(34.f);
        const float decay=std::exp(-2280.f*dt),release=std::exp(-28.f*dt);
        const float pawl=std::exp(-72.f*dt),shortPop=std::exp(-39.f*dt);
        const float smooth=pole(8.f),foam=pole(21.f);
        // Preserve noise energy in each physical band across device rates.
        const float normal=1.63f*std::sqrt(rate/48000.f);
        // A short playback-rate-independent fade isolates this stem. The main
        // ambience, steps and the station announcements keep their own gains.
        const float aim=in.volume;
        const float slew=1.f/(rate*.025f);
        float square=0;
        for(int i=0;i<frames;i++){
            if(level<aim-slew)level+=slew;
            else if(level>aim+slew)level-=slew;
            else level=aim;
            const float trim=normal*level;
            s+=(in.metres-s)*smooth;
            c+=(in.rpm-c)*smooth;press+=(in.brake-press)*smooth;
            wet+=(in.rain-wet)*smooth;jet+=(in.jet-jet)*smooth;
            lift+=(in.air-lift)*foam;rough+=(in.rough-rough)*foam;
            const float vel=s/(s+6.5f),wind=s/(s+17.f),drive=c/(c+26.f);
            const float gravel=Noise(),l=Noise(),r=Noise();
            a.Read(gravel,l,roll,band,low,wide,air,hp);
            b.Read(r,.74f*r+.26f*gravel,roll,band,low,wide,air,hp);
            // One pawl train on overrun, lower-frequency chain contacts
            // under load. A soft once-per-half-revolution force envelope.
            stroke+=c*dt/30.f;
            if(stroke>=1.f)stroke-=1.f;
            const float load=1.f-3.4f*stroke*(1.f-stroke);
            ratchet+=dt*((c>11.f)?c*.76f:s*9.8f);
            if(ratchet>=1.f){
                ratchet-=1.f;
                click=(.83f+.17f*gravel)*(c>11.f?.48f+.3f*load:1.f);
            }
            click*=decay;landing*=shortPop;impact*=release;shift*=pawl;
            const float bite=click*(gravel-a.tread)*2460.f;
            const float tooth=drive*(a.grit-a.tread)*(270.f+407.f*load);
            const float rim=press*(b.grit-b.tread)*1460.f;
            const float yaw=(a.tread-a.rumble)*3060.f+a.rumble*(3720.f+3700.f*rough);
            const float leftRoad=(yaw+(a.grit-a.tread)*(235.f+wet*1740.f)+rim+.49f*(bite+tooth));
            const float rightRoad=(.79f*yaw+(b.grit-b.tread)*(265.f+wet*1530.f)+rim+bite+tooth);
            const float tyre=vel*(1.f-lift);
            const float airGain=wind*(5900.f+4600.f*wind+3900.f*jet+1600.f*lift);
            const float airL=(a.wind-a.dc)+.73f*(a.eddy-a.dc);
            const float airR=(b.wind-b.dc)+.73f*(b.eddy-b.dc);
            const float kick=(landing*.78f+impact)*(12900.f*a.rumble+6760.f*(b.tread-b.rumble));
            const float catchR=(shift*6350.f+impact*3360.f)*(a.grit-a.tread);
            float fx=0.f;
            if(clasp<.238f){
                clasp+=dt;
                const float x=clasp/.238f;
                ring+=(gravel-ring)*(1080.f+18100.f*x*x)/(rate+19300.f);
                const float h=1.f-80.f*std::abs(clasp-.147f);
                fx=4.f*x*(1.f-x)*(ring-a.rumble)*4100.f+(h>0.f?h:0.f)*(gravel-a.tread)*2910.f;
            }
            const float left=tyre*leftRoad+airGain*(.81f*airL+.19f*airR)+fx+kick+.54f*catchR;
            const float right=tyre*rightRoad+airGain*(.8f*airR+.2f*airL)+fx+kick+catchR;
            out[2*i]+=trim*left;out[2*i+1]+=trim*right;
            if(meter)square+=trim*trim*(left*left+right*right);
        }
        return square/(2147483648.f*float(frames));
    }
};
}
