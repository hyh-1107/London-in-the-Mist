#pragma once
#include <cmath>

// Survey coordinates in UE centimetres (north, east, height). Yaw faces the exit.
namespace ThamesTube
{
    struct FStop
    {
        double X,Y,Z,Yaw;
    };

    // rail_paths.py: westbound end of the audited walk, 2.28 m inside the edge.
    inline constexpr FStop SouthKensington{-118014.582,-358842.022,-21.,-88.035};
    // film_arcade.py: bs(9.5 * SPAN, 3.927), 2.55 m in front of the gate readers.
    inline constexpr FStop Westminster{-31409.424,-25378.426,696.156,-178.946};

    inline const FStop* Destination(double X,double Y,double Z)
    {
        if(std::abs(Z-SouthKensington.Z)<25.)
        {
            // Both sides of the shallow island, beyond the stairs. Exclude the
            // tracks, ticket hall, street overhead and deep Piccadilly platforms.
            const double North=X-SouthKensington.X,East=Y-SouthKensington.Y;
            const double Along=6700.+East*.999412-North*.034292;
            const double Across=-294.+North*.999412+East*.034292;
            if(Along>=4300.&&Along<=11850.&&std::abs(Across)<522.)return &Westminster;
        }
        if(std::abs(Z-Westminster.Z)<32.)
        {
            const double North=X-Westminster.X,East=Y-Westminster.Y;
            const double Forward=North*.999831+East*.018399;
            const double Across=East*.999831-North*.018399;
            if(Forward>=-95.&&Forward<255.&&std::abs(Across)<595.)return &SouthKensington;
        }
        return nullptr;
    }
}
