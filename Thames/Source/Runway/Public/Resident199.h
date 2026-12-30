#pragma once
// Changes in centimetres relative to the original M/F neutral rig.
// A single source for the rig, camera and inspection stage, independent of capsule and ride tuning.
namespace Body199
{
struct FCut
{
    double Leg, Back, Neck, Shoulder, Slope, Reach, Hip, WristEase;
    double Standing() const { return Leg+Back+Neck; }
    double InSeat() const { return .77*Back+.94*Neck; }
};
inline constexpr FCut People[8]={
    // Length and breadth are authored per person, not inferred from background.
    { 2.68, 1.46, .23,-1.56,-.82, 1.11,-.23,-.91}, // Yun-jae
    {-1.45,-1.04,-.24,-.96,-.94,-.35, .42, .39}, // Ellis
    {  .47,  .69, .16,-.63,-.57,  .68, .04,-.89}, // Kofi
    {-2.34,-1.67,-.17,-1.43,-.86,-1.26,-.37, .16}, // Mio
    { 2.59, 1.27, .31,-1.29,-.83, 1.24, .36, .44}, // Niamh
    { -.32,  .27,-.08,-.91,-.60,  .05, .52, .97}, // Mira
    { .12, -.51, .13,-1.23,-.69, .58,.16,-.44}, // Liang
    { .85, .38, .11,-.87,-.76, .43,-.07,.13}  // Grace
};
inline int Index(bool IsF,int Number){return Number==4?(IsF?7:6):(IsF?3:0)+FMath::Clamp(Number,1,3)-1;}
}
