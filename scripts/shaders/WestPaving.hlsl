// Continue the Exhibition Road granite over the source highway strips. Local
// metre coordinates keep the two diagonals in phase across the 128 m chunks.
float2 e=WorldCm.yx*0.01;
float2 local=e+float2(3671.55,627.);
float2 uvRoad=float2(dot(local,float2(.989506,.144492)),dot(local,float2(-.144492,.989506)));
float u=uvRoad.x;
float south=smoothstep(-1058.,-947.,e.y);
float mid=lerp(-1.65,-3.75,south);
float halfSpan=lerp(8.4,11.72,south);
float junction=e.y-.145*(e.x+3615.);
bool through=(junction> -986. || (junction< -1007. && junction> -1051.) || junction< -1062.);
bool approach=road && through && e.y> -1126. && e.y< -346. && abs(u-mid)<halfSpan;
float2 q=float2(uvRoad.x-uvRoad.y,uvRoad.x+uvRoad.y)*.70710678;
float2 span=max(fwidth(q),.0001);
if(approach || code< -39.)
{
    // Metre dimensions from the study's granite node graph.
    float2 band=abs(frac((q+6.64)/7.2)*7.2-3.6);
    float2 pale=saturate((.56-band)/span+.5);
    float2 brick=q/float2(.291,.143);
    brick.x+=.5*fmod(abs(floor(brick.y)),2.);
    float2 joint=(.5-abs(frac(brick)-.5))*float2(.291,.143);
    float2 seam=saturate((.0032-joint)/span+.5)*saturate(1.-span*13.);
    float stone=frac(52.982*frac(dot(floor(brick),float2(.06711,.00583))));
    float kerb=abs(u-mid)-halfSpan*.61;
    float3 base=kerb>0.?float3(.212,.218,.219):float3(.099,.105,.114);
    float3 granite=lerp(base,float3(.65,.567,.49),max(pale.x,pale.y));
    paint=granite*lerp(.74,.52+.44*stone,saturate(1.-max(span.x,span.y)*7.))*(1.-.7*max(seam.x,seam.y));
    if(abs(kerb)<.13)paint=float3(.073,.078,.08);
    Rough=.54;
    Grain=float3(0,0,1);
    Glow=0;
}
