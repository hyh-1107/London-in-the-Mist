#pragma once
#include "ThamesInk.h"

// Use the same little landmarks on street pins, previews and search rows.
// Numbers correspond to the append-only outdoor entries in ThamesLocalGuide.h.
namespace ThamesReachMark
{
    inline uint32 Tint(int32 ID,uint32 Default)
    {
        switch(ID)
        {
        case 71:case 82:case 83:case 92:return 0x437A99;
        case 73:return 0x507FC2;
        case 87:return 0x21845C;
        case 89:return 0xCA6F29;
        case 93:case 94:return 0x235BC0;
        case 72:case 78:case 79:return 0x8061BE;
        default:return Default;
        }
    }
    inline void Icon(FThamesInk& D,int32 ID,int Type,double X,double Y,double R)
    {
        const double K=R/10.;
        auto Line=[&](double A,double B,double C,double E,double T=1.35)
        {
            D.Line(X+A*K,Y+B*K,X+C*K,Y+E*K,0xFFFFFF,static_cast<float>(T*K));
        };
        auto Box=[&](double A,double B,double W,double H){D.Box(X+A*K,Y+B*K,W*K,H*K,0xFFFFFF);};
        switch(ID)
        {
        case 71:case 82:case 83:case 92:
        {
            Line(-7,3,7,3,1.6);
            Box(-5.3,-4.7,1.8,10.5);Box(3.5,-4.7,1.8,10.5);
            Line(-6.9,.6,-4.5,-3.1);Line(4.5,-3.1,6.9,.6);
            Line(-4.2,-3.2,-1.3,-.3);Line(-1.3,-.3,1.3,-.3);Line(1.3,-.3,4.2,-3.2);
            break;
        }
        case 72:
            for(int J:{-5,-2,1,4})Box(J,-5.5,1.45,6);
            Box(-5.9,0,11.8,4.9);Box(-3.6,-1.7,7.2,2.2);break;
        case 73:
            Line(-6,.4,0,-5.6,2.);Line(0,-5.6,6,.4,2.);
            Box(-4.4,-.2,3.3,5.4);Box(1.1,-.2,3.3,5.4);Box(-4.4,-1.1,8.8,2.6);break;
        case 78:
            Line(-4.1,5.5,.8,-7.);Line(.8,-7.,3.7,5.5);Line(-4.5,5.3,4.3,5.3);
            Line(.6,-3.,-.4,5.2);break;
        case 79:
            for(int J:{-5,-1,3})Box(J,-5.,2.4,4.);
            Box(-5,-2.,10.4,4.);Box(-5,2.,3.4,3.4);Box(2,2.,3.4,3.4);break;
        case 87:
            D.Dot(X,Y-1.6*K,4.8*K,0xFFFFFF);
            Box(-.75,1.,1.5,5.2);break;
        case 89:D.Icon(3,X,Y,R*.81,0xFFFFFF);break;
        case 93:case 94:
            D.Dot(X,Y,5.85*K,0xFFFFFF);D.Dot(X,Y,3.71*K,0x235BC0);
            Box(-7.,-1.28,14.,2.56);break;
        default:D.Icon(Type,X,Y,R*.81,0xFFFFFF);
        }
    }
}

