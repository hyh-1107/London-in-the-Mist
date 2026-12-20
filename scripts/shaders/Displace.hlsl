// PreviousFrameSwitch supplies both accurate current and past motion to temporal upscalers.
float t = State.x;
#if defined(TH_Tide)
    float2 xy = MeterPos.yx*.01;
    float attenuation = saturate(min(min(xy.x+287,360-xy.x),min(xy.y+910,468-xy.y))*.043);
    float twist=.42*sin(xy.x*.24+xy.y*.135);
    t+=.04166667;
    float3 phases=float3(dot(xy,float2(.378143,.925747))-1.334*t,dot(xy,float2(.803288,-.59559))-.66*t,dot(xy,float2(-.46373,.885984))-.873*t)*float3(.37445,.75456,.93598)+twist;
    return float3(0,0,attenuation*dot(sin(phases),float3(4.7,2.7,2.1)));
#elif defined(TH_Froth)
    // Outside the river plane. Keep the polished granite fixed. The banks
    // animate in their own local frame, break-up advects with the pressure.
    if(MeterPos.z>833. && MeterPos.z<1125. && all(abs(MeterPos.xy-float2(25850.,26265.))<float2(745.,708.)))
    {
        float rise=saturate((MeterPos.z-840.)*.0125);
        float seed=dot(MeterPos.xy,float2(.2861,-.1836));
        float flow=MeterPos.z*.079-t*8.12;
        float angle=seed*.247+flow;
        float2 swing=float2(cos(angle)+.6*sin(angle*1.442+seed),sin(flow*.783+seed*.761));
        float3 move=float3(swing*float2(2.13,2.916),2.48*sin(seed+.61*flow));
        return move*rise;
    }
    float angle=MeterPos.y*.01274+MeterPos.x*.0099+t*4.032;
    return float3(cos(angle)*10.2,0,sin(angle)*4.6);
#elif defined(TH_Rain)
    float3 meters=MeterPos*.01;
    return float3(-1.32,-.82,-12.4)*100*(frac(meters.z*.078125+t*.96875)-frac(meters.z*.078125));
#elif defined(TH_Leaf) || defined(TH_Bark) || defined(TH_Dew) || defined(TH_Bough)
    float phase=dot(MeterPos.xy*.01,float2(.128,-.154));
    float gust = .58*sin((t+.0416667)*.792+phase)+.24*cos((t+.0416667)*1.944+phase*4);
    return float3(Anim.x,Anim.y,0)*gust*Response.w;
#else
    #if defined(TH_Avatar)
        t=Locomotion.x;
    #endif
    float k = max(round(Anim.y),1);
    #if defined(TH_March)
        // Service counters. A negative second channel carries the articulated rest
        // point of each joint in the actor's own frame. Full precision UVs allow
        // smooth centimetre motions. Positive coordinates remain the walking VAT.
        if (Anim.y < 0.)
        {
            float uvx = round(Anim.x*4194304.);
            float uvy = round(-Anim.y*4194304.) - 1.;
            float h = 1.55 + fmod(floor(uvy/16.),64.)*.005;
            float phase = fmod(uvy,16.);
            float z = floor(uvy/1024.)/4095.;
            float3 pos = float3(floor(uvx/2048.)/2048.-.5, fmod(uvx,2048.)/2048.-.5, z*h);
            float s = t*(.844+.168*frac(.467*phase)) + phase*3.92;
            float sway = sin(.758*s+.422)*.007 + sin(.473*s)*.003;
            float side = (pos.y>=0.)?1.:-1.;
            float check = max(0.,sin(.746*s+1.47));
            check = check*check;
            float look = .157*sin(s*.832) + .121*cos(s*.393+phase);
            float nod = .114*check + .027*sin(1.316*s);
            float neck = smoothstep(.799,.881,z)*(1.-smoothstep(.076,.119,abs(pos.y)/h));
            float3 start = pos - float3(.016,0.,h*.839);
            float2 xz = float2(start.x*cos(nod)+start.z*sin(nod),start.z*cos(nod)-start.x*sin(nod));
            float3 head = float3(xz.x*cos(look)-start.y*sin(look),xz.x*sin(look)+start.y*cos(look),xz.y);
            float3 delta = neck*(head-start);
            float breast = smoothstep(.431,.78,z);
            delta.y += breast*sway;
            delta.x += breast*(.003*sin(s*1.4)+.016*check);
            delta.z += breast*(.0021*cos(1.789*s)+.0016*sin(2.362*s+1.008));
            // Shoulder rolls and forearm reaches are separated in time and
            // blended into the original scan. No foot skating on the serving deck.
            float reach = .5+.5*sin(.825*s+side*2.);
            reach *= reach;
            float arm = smoothstep(.087,.139,abs(pos.y)/h)*smoothstep(.288,.432,z)*(1.-smoothstep(.715,.801,z));
            float wrist = 1.-smoothstep(.507,.66,z);
            float a = (.161+.321*wrist)*reach;
            float2 pivot = float2(.017,h*lerp(.782,.616,wrist));
            float2 rel = pos.xz-pivot;
            delta.xz += arm*(float2(rel.x*cos(a)-rel.y*sin(a),rel.y*cos(a)+rel.x*sin(a))-rel);
            delta.y -= side*.016*wrist*arm*reach;
            return delta.yxz*100.;
        }
        // Ten distinct starts would still line up at the next block. Preserve
        // continuous sub-frame separation in both the previous and current pass.
        t+=frac(WalkerID*.624168)*k/12.;
    #endif
    float frame=frac(t*(k==8?6:12)/k)*k;
    float ix=round(Anim.x*4194304);
    float from=ix+floor(frame);
    float to=ix+fmod(floor(frame)+1,k);
    float2 a=(float2(fmod(from,2048),floor(from/2048))+.5)/2048;
    float2 b=(float2(fmod(to,2048),floor(to/2048))+.5)/2048;
    float3 delta=lerp(Texture2DSampleLevel(Pose,PoseSampler,a,0).xyz,Texture2DSampleLevel(Pose,PoseSampler,b,0).xyz,frac(frame));
    #if defined(TH_Avatar)
        delta*=Locomotion.y;
        // Slide pose in local centimetres (+Y forward). Work from the
        // neutral vertex, not the walking displacement, so either lead
        // foot can enter the same stable heel and bent-knee contacts.
        if (Locomotion.z > 0.0)
        {
            // BEGIN_SLIDE_POSE
            float side = Rest.x;
            float front = Rest.y;
            float height = Rest.z;
            float folded = smoothstep(-5.0,5.0,side);
            float shin = height-8.0;
            float knee = smoothstep(38.0,59.0,height);
            float hip = smoothstep(67.0,101.0,height);
            float angleSin = lerp(.993,.56,folded);
            float angleCos = lerp(.118,.8285,folded);
            float footY = lerp(91.0,63.0,folded) + angleCos*front - angleSin*shin;
            float footZ = lerp(13.1,12.6,folded) + angleSin*front + angleCos*shin;
            float thighY = (94.0-height)*lerp(1.02,.845,folded) + front*lerp(.28,-.32,folded);
            float thighZ = 15.0 + (94.0-height)*lerp(.015,.625,folded) + front*.88;
            float upperY = .89*front - .46*(height-94.0);
            float upperZ = 15.0 + .89*(height-94.0) + .46*front;
            float lateral = side + (folded-.5)*9.0*(1.0-hip);
            float fore = lerp(lerp(footY,thighY,knee),upperY,hip);
            float high = max(.15,lerp(lerp(footZ,thighZ,knee),upperZ,hip));
            // END_SLIDE_POSE
            // Track the surface along the legs while keeping the torso upright.
            high-=fore*.965*Locomotion.w;
            delta=lerp(delta,float3(lateral,fore,high)-Rest,Locomotion.z);
        }
    #endif
    return delta;
#endif
