#pragma once
#include "ThamesPhone100.h"
// The atlas points at the feature itself, independent of the safe map landing.
// Values are in local EN metres. IDs remain those of the city journal.
namespace ThamesPocket
{
    struct FReal104
    {
        int Id;
        double E,N,Z,Radius,Height,DE,DN;
        int Offset,Bytes,Year,Commons;
        const TCHAR *Name,*English,*Detail,*Artist,*Licence;
        FVector Centre()const{return FVector(N*100.,E*100.,Z*100.);}
        bool Span()const{return DE!=0.||DN!=0.;}
        double Width()const{return Span()?10.5:Radius;}
        FVector Closest(const FVector& Pos)const
        {
            if(!Span())return Centre();
            const FVector Axis=FVector(DN,DE,0.).GetSafeNormal();
            // Two footbridges sit 48.2 m apart on either side of the railway.
            FVector Base=Centre();
            if(Id==0){
                const FVector Across(Axis.Y,-Axis.X,0.);
                if(FVector::DotProduct(Pos-Base,Across)>2410.)Base+=Across*4820.;
            }
            return Base+Axis*FMath::Clamp(FVector::DotProduct(Pos-Base,Axis),-Radius*100.,Radius*100.);
        }
        double Reach()const{return FMath::Clamp(99.+Width()*3.65+Height*3.4+(Span()?224.:0.),110.,680.);}
        double From(const FVector& Pos)const{return FVector::Dist2D(Closest(Pos),Pos)*.01;}
    };
    #include "ThamesPostcards104.inl"
    inline const FReal104* Scene104(int Id)
    {
        int a=0,b=UE_ARRAY_COUNT(StreetPhotos104);
        while(a<b){
            const int i=(a+b)/2;
            if(StreetPhotos104[i].Id==Id)return &StreetPhotos104[i];
            if(StreetPhotos104[i].Id<Id)a=i+1;else b=i;
        }
        return nullptr;
    }
    inline constexpr int PlaceCount104=UE_ARRAY_COUNT(StreetPhotos104);
    inline constexpr const TCHAR* RollTags104=TEXT("Thames.Matched104");
    inline constexpr const TCHAR* Settings104=TEXT("Thames.Pocket104");
    inline int DeskSlot104(int Index)
    {
        for(int i=0;i<12;++i)if(Desk104[i]==Index)return i;
        return 0;
    }
    inline double LensPower104(double Degrees)
    {
        return FMath::Tan(PI/5.)/FMath::Tan(FMath::DegreesToRadians(Degrees*.5));
    }
}
