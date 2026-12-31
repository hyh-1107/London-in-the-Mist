#pragma once
#include <cmath>

namespace ThamesStride105
{
    // Local to a walking pawn. Leave it empty whenever another controller owns input.
    struct FStride
    {
        double Bearing=0.,RestPitch=0.;
        int Keys=0;
        bool Looking=false,Returning=false;

        // Returns the camera rotation to apply to an uninterrupted ground velocity.
        // StartYaw/Pitch precede this frame's mouse input, so the first Alt drag is free.
        double Update(double Dt,bool Third,bool Alt,bool Mouse,int Input,
                      double StartYaw,double StartPitch,double& Yaw,double& Pitch)
        {
            const double Previous=Bearing;
            const bool Carry=Input!=0&&Input==Keys;
            Keys=Input;
            if(Third&&Alt)
            {
                if(!Looking&&!Returning){Bearing=StartYaw;RestPitch=StartPitch;}
                Looking=true;
                Returning=false;
            }
            else
            {
                // First person always steers. Any new look input takes over immediately.
                Returning=Third&&!Mouse&&(Looking||Returning);
                Looking=false;
                if(Returning)
                {
                    const double Decay=std::exp(-24.*Dt);
                    const double Left=std::remainder(Yaw-Bearing,360.)*Decay;
                    const double Tilt=(Pitch-RestPitch)*Decay;
                    Returning=std::abs(Left)+std::abs(Tilt)>.13;
                    Yaw=Returning?std::remainder(Bearing+Left,360.):Bearing;
                    Pitch=Returning?RestPitch+Tilt:RestPitch;
                }
                else Bearing=Yaw;
            }
            return Carry?std::remainder(Bearing-Previous,360.):0.;
        }
    };
}
