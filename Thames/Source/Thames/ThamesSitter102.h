#pragma once
#include "CoreMinimal.h"

// Authoritative appearance. All fields are plain, bounded values. The profile
// file stores stable order and a check value, never transient component indices.
namespace ThamesAtelier102
{
    enum Field : int32 {
        Sex, Block, Face, Hair, Pigment, Hue, Iris, Beard, Freckles, Lips,
        Wardrobe, Inner, Shell, Legs, Boots, Bag, Accent, Gloves,
        ShirtDye, OuterDye, LegDye, BootDye, StrandDye,
        Width,Length,Jaw,Chin,Contour,CheekLevel,Malar,EyeSize,EyeGap,Cant,Arch,Brow,Bridge,Nostril,Tip,Lip,Mouth,Curve,Ear,Smile,
        ForePlane,Temple,JawAngle,OrbitZ,OrbitY,BrowTilt,BrowGap,Sellion,NoseLong,NoseAway,RootSpan,TipSpan,WingRise,OralZ,OralY,ChinAway,
        Fields
    };
    const TCHAR* Label(int I);
    const TCHAR* Morph(int I);
    int Max(int I);
    bool Residents199();
    inline int Count199(){return Residents199()?8:6;}
    inline int Slot199(int SexIndex,int Pattern){return Pattern==3?6+SexIndex:3*SexIndex+Pattern;}
    inline int Min(int I){return I>=Width?-100:0;}
    const TCHAR* Option(int I,int Choice);
    FLinearColor Swatch(int I,int Choice);
    FString Form(int I,int Choice);
    constexpr int BookSize=5;
    constexpr int Versions=3;
}

struct FThamesSitter102
{
    int32 V[ThamesAtelier102::Fields]={};
    int32& operator[](int32 Index){return V[Index];}
    int32 operator[](int32 Index)const{return V[Index];}
    bool operator==(const FThamesSitter102& B)const{return !FMemory::Memcmp(V,B.V,sizeof(V));}
    bool operator!=(const FThamesSitter102& B)const{return !(*this==B);}
    bool Female()const{return V[ThamesAtelier102::Sex]!=0;}
    int32 Cast()const{return ThamesAtelier102::Slot199(int(Female()),V[ThamesAtelier102::Block]);}
    // The face, optics and motion stay with this resident, even after
    // changing a single cuff, hairstyle, bag or complete outfit.
    bool Modern104()const{return ThamesAtelier102::Residents199();}
    bool SameClothes104(const FThamesSitter102& Other)const{
        using namespace ThamesAtelier102;
        for(int I:{Hair,Beard,Wardrobe,Inner,Shell,Legs,Boots,Bag,Accent,Gloves})
            if(V[I]!=Other.V[I])return false;
        return Cast()==Other.Cast();
    }
    bool Fixed199()const{FThamesSitter102 Base;Base.Dress(Cast());return Base==*this;}
    uint32 Key()const;
    void Fit(int32 Wardrobe);
    void Dress(int32 I);
    void Street(int32 Which);
    void Adjust(int32 Field,int32 Number);
    void Surprise(FRandomStream& Dice,bool DressOnly=false);
    float Weight(int32 Number)const;
    float BoneForm104(int32 Number)const;
    FString Encode()const;
    bool Decode(const FString& Row);
};

struct FThamesProfiles102
{
    FThamesSitter102 Person;
    FThamesSitter102 Saved[ThamesAtelier102::BookSize];
    bool bHas[ThamesAtelier102::BookSize]={};
    bool bPresent=false,bRecovery=false,bPermit=false;
    void Read(bool Permit,int32 Legacy);
    // slot < 0 commits the active character only. Saving a swatch is possible
    // before final confirmation; it cannot change the character on disk.
    bool Save(const FThamesSitter102& NewLook,int32 Slot=-1);
};
