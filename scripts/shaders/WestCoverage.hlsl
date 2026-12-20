// Metre bounds of the six contiguous slices of the 370-cell district.
// UE uses X for north, Y for east. Preserve the skyline outside the streamed area.
float2 en=WorldCm.yx*0.01;
float2 offset=(WorldCm.xy-ViewCm.xy)*0.01;
float west=en.y< -384 ? -4480 : (en.y<512 ? -4864 : -5248);
float east=en.y< -896 ? -3072 : (en.y<0 ? -2150 : (en.y<896 ? -2688 : -4096));
bool covered=en.y>=-1536 && en.y<1536 && en.x>=west && en.x<east;
return covered && dot(offset,offset)<240.*240. ? 0. : 1.;
