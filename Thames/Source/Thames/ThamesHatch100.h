#pragma once
#include "CoreMinimal.h"
#include "Misc/Base64.h"
#include "Misc/Compression.h"

namespace ThamesCut100
{
    constexpr int32 Width=1856, Height=416;
    inline bool Typeset(TArray<uint8>& Pixels)
    {
        static constexpr char Ink[]=
#include "ThamesCut100.inl"
        ;
        TArray<uint8> Source,Alpha;Alpha.SetNumUninitialized(Width*Height);
        if(!FBase64::Decode(FString(ANSI_TO_TCHAR(Ink)),Source)||
            !FCompression::UncompressMemory(NAME_Zlib,Alpha.GetData(),Alpha.Num(),Source.GetData(),Source.Num()))return false;
        Pixels.Init(255,Alpha.Num()*4);
        for(int32 I=0;I<Alpha.Num();++I)Pixels[4*I+3]=Alpha[I];
        return true;
    }
}
