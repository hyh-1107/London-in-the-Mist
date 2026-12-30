#pragma once
#include "ThamesMetro.h"

// Both the pocket timetable and the platform display read the service state once.
// Sequence is geographic, with one entry for the transfer irrespective of direction.
namespace ThamesJourney100
{
    inline constexpr uint32 Victoria=0x65C3F5,District=0x58DBAB;
    inline constexpr const TCHAR* Names[]={TEXT("沃克斯豪尔"),TEXT("皮姆利科"),TEXT("维多利亚"),TEXT("圣詹姆斯公园"),TEXT("威斯敏斯特")};
    inline constexpr const TCHAR* English[]={TEXT("Vauxhall"),TEXT("Pimlico"),TEXT("Victoria"),TEXT("St James’s Park"),TEXT("Westminster")};
    struct FSlip
    {
        using Step=FThamesMetro::EStep;
        using Run=FThamesMetro::ERun;
        bool Link,Exit,Moving,Outbound,East,Onboard,Doors;
        double Position;
        int Stop,Target;
        const TCHAR *Stage,*Direction,*Line,*To;
        uint32 Colour;
        explicit FSlip(const FThamesMetro& T)
        {
            Link=T.Step==Step::Link; Exit=T.Step==Step::Exit||T.Step==Step::Up;
            Moving=T.Run==Run::Road; Onboard=T.Step==Step::Car;
            Doors=Onboard&&T.Run==Run::At;
            Outbound=T.Hub?T.Direction<0:T.Direction>0;
            East=Link?!T.Hub:T.Hub!=0;
            Position=Link?2.:FMath::Clamp(T.Hub?4.-T.Progress():T.Progress(),0.,4.);
            Stop=Link?2:FMath::Clamp(T.Hub?4-T.Stop:T.Stop,0,4);
            Target=FMath::Clamp(Stop+(Moving?(Outbound?1:-1):0),0,4);
            Colour=East?District:Victoria;
            Line=East?TEXT("区域线"):TEXT("维多利亚线");
            Stage=Link?TEXT("换乘"):Exit?TEXT("出站"):Moving?(T.Section-T.Rolling<145.?TEXT("即将到站"):TEXT("下一站")):
                T.Step==Step::Platform?TEXT("站台"):Onboard?TEXT("本站"):T.Step==Step::Leave?TEXT("到站"):TEXT("进站");
            Direction=East?(Outbound?TEXT("东行"):TEXT("西行")):(Outbound?TEXT("北行"):TEXT("南行"));
            To=East?(Outbound?TEXT("Upminster"):TEXT("Wimbledon")):(Outbound?TEXT("Walthamstow Central"):TEXT("Brixton"));
        }
    };
}