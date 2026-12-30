// The 104 city lanes are schedules, not additional partition sources.
// Each body is made from one painted shell, its glazing and two moving wheelsets.
// Placed originals, race centre lines and rider service identities remain intact.
#include "ThamesLife.h"
#include "ThamesDistrict.h"
#include "ThamesEvents96.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Serialization/MemoryReader.h"

namespace ThamesTraffic104
{
    struct FLivery
    {
        TArray<FThamesLife::FKit95> Fixed;
        int32 Key=0;
        float Length=0,Width=0,Height=0;
        void Coat(FThamesLife::FRun95& Run) const
        {
            Run.Length=Length+1.;Run.Height=Height+1.;Run.Width=Width-.8;
            Run.Parts=Fixed;Run.DeckKey104=Key;
        }
    };
    static bool Read(FThamesLife& L)
    {
        FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Atlas100/Road104.bin"));
#if WITH_EDITOR
        File=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../build/City104/Road104.bin"));
#endif
        FPaths::NormalizeFilename(File);
        TUniquePtr<IFileHandle> Handle(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*File));
        if(!Handle||Handle->Size()<132||Handle->Size()>24*1024*1024||L.Runs95.Num()!=6)return false;
        TArray<uint8> Bytes;Bytes.SetNumUninitialized(int32(Handle->Size()));
        if(!Handle->Read(Bytes.GetData(),Bytes.Num()))return false;
        FMemoryReader Data(Bytes);
        char Magic[4]={};Data.Serialize(Magic,4);
        int32 Format=0,Count=0,Lines=0;Data<<Format<<Count<<Lines;
        if(FMemory::Memcmp(Magic,"R104",4)!=0||Format!=2||Count!=9||Lines<1||Lines>340)return false;
        uint8 Hash[16]={};Data.Serialize(Hash,16);
        FLivery Cards[9];
        const int32 Base=L.Companies.Num();
        TMap<FString,int32> Reuse;
        TArray<FString> Assets;
        for(int32 I=0;I<Count;++I){
            FLivery& D=Cards[I];int32 Size=0;
            Data<<D.Key<<Size<<D.Length<<D.Width<<D.Height;
            if(D.Key!=1040+I||Size<3||Size>10||!FMath::IsFinite(D.Length+D.Width+D.Height)||
                D.Length<112.||D.Length>700.||D.Width<45.||D.Width>208.||D.Height<100.||D.Height>499.)return false;
            for(int32 J=0;J<Size;++J){
                char Id[32]={};
                Data.Serialize(Id,32);
                FVector3f Offset,Scale;
                float Radius=0;
                Data<<Offset.X<<Offset.Y<<Offset.Z<<Scale.X<<Scale.Y<<Scale.Z<<Radius;
                if(Data.IsError()||Id[0]!='M'||Id[1]!='_'||Id[31]||Scale.ContainsNaN()||Offset.ContainsNaN()||
                   Scale.GetMin()<.71f||Scale.GetMax()>1.25f||Offset.SizeSquared()>1.e6f||!FMath::IsFinite(Radius)||Radius<0.f||Radius>64.f)return false;
                const FString Mesh(UTF8_TO_TCHAR(Id));
                if(Mesh.Len()!=24)return false;
                for(int32 N=2;N<Mesh.Len();++N)if(!FChar::IsHexDigit(Mesh[N]))return false;
                int32* Known=Reuse.Find(Mesh);
                int32 Key=Known?*Known:INDEX_NONE;
                if(Key==INDEX_NONE){Key=Assets.Add(Mesh)+Base;Reuse.Add(Mesh,Key);}
                FThamesLife::FKit95& Item=D.Fixed.AddDefaulted_GetRef();
                Item.Rest=FTransform(FQuat::Identity,FVector(Offset),FVector(Scale));
                Item.Company=Key;Item.Radius=Radius;
            }
        }
        int32 Original[4]={};
        for(int32& Slot:Original){
            Data<<Slot;
            if(Slot<0||Slot>=Count)return false;
        }
        TArray<FThamesLife::FRun95> New;
        int32 Closed=0,Signs=0;
        for(int32 Line=0;Line<Lines;++Line){
            int32 N=0,Ring=0,Cars=0;
            float Pitch=0.;
            Data<<N<<Ring<<Cars<<Pitch;
            if(Data.IsError()||N<40||N>48000||Cars<1||Cars>12||Ring<0||Ring>1||
              !FMath::IsFinite(Pitch)||Pitch<16.||Pitch>150.||New.Num()+Cars>690||Data.Tell()+int64(N)*17+Cars*12>Data.TotalSize())return false;
            FThamesLife::FRun95 R;
            R.Tag=1;R.bLimited104=true;R.Line104=Line;R.bClosed104=(Ring==1);R.Pitch=Pitch;
            R.Loop=(N-1+Ring)*double(Pitch);
            R.Course.Reserve(N);R.StreetSpeed104.Reserve(N);
            Closed+=Ring;
            for(int32 J=0;J<N;++J){
                FVector3f V;float At=0;
                Data<<V.X<<V.Y<<V.Z<<At;
                if(V.ContainsNaN()||V.SizeSquared()>1.e12f||!FMath::IsFinite(At)||At<80.f||At>1180.f||
                    (J>0&&FVector3f::DistSquared(V,R.Course.Last())>FMath::Square(Pitch*1.34f)))return false;
                R.Range104+=FVector(V);R.Course.Add(V);R.StreetSpeed104.Add(At);
            }
            if(Ring&&FVector3f::DistSquared(R.Course[0],R.Course.Last())>FMath::Square(Pitch*1.34f))return false;
            uint8 Rule=0;
            for(int32 J=0;J<N;++J){
                Data<<Rule;
                if(Rule>2)return false;
                if(Rule){R.Give104.Add(J);R.Rule104.Add(Rule);++Signs;}
            }
            for(int32 J=0;J<Cars;++J){
                int32 Paint=0;float Start=0.,Factor=1.;
                Data<<Paint<<Start<<Factor;
                if(Paint<0||Paint>=Count||!FMath::IsFinite(Start+Factor)||Start<0.f||Start>=1.f||Factor<.65f||Factor>1.2f)return false;
                Cards[Paint].Coat(R);
                R.Start=double(Start)*R.Loop;
                R.Nominal=Factor*571.;R.Pace104=Factor;R.Number104=New.Num()+L.Runs95.Num();
                R.Service=FName(*FString::Printf(TEXT("London104_%03d_%02d"),Line,J));
                New.Add(R);
            }
        }
        if(Data.IsError()||Data.Tell()!=Data.TotalSize())return false;
        for(const auto& Name:Assets){
            auto& Block=L.Companies.AddDefaulted_GetRef();
            Block.Id=Name;Block.bVehicle=true;
            const FString Ref=FString(TEXT("/Game/Thames/StreetThings104/"))+Name+TEXT(".")+Name;
            Block.Model=TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Ref));
        }
        for(int32 I=0;I<4;++I){
            // Service blinds were lettered for the exact schedule. All former
            // lower-resolution body, glass, registration and rim parts are retired.
            auto& Old=L.Runs95[I];
            TArray<FThamesLife::FKit95> Blinds;
            if(I<=1){
                for(int32 J=0;J<Old.Parts.Num();++J){
                    const auto& H=Old.Parts[J];
                    if((I==0&&J>=10)||(I==1&&(J==4||J==5||J>=12)))Blinds.Add(H);
                }
            }
            Cards[Original[I]].Coat(Old);
            Old.Parts.Append(Blinds);
        }
        L.Lanes104=Lines;
        THAMES_EVENT96(Display,TEXT("ROAD104 index=%d returns=%d schedules=%d cars=%d unique=%d controls=%d map=%02X%02X%02X%02X"),
            Lines,Closed,New.Num(),Count,Assets.Num(),Signs,Hash[0],Hash[1],Hash[2],Hash[3]);
        L.Runs95.Append(MoveTemp(New));
        return true;
    }
}
bool FThamesLife::OpenRoad104()
{
    bDetail104=FParse::Param(FCommandLine::Get(),TEXT("THMeter104"))&&ThamesEvents96::Active();
    Lanes104=0;NextCars104=0.;
    ParkCount104=Yields104=Rules104=Releases104=StartDefers104=0;
    bRange104=ThamesEvents96::Active()&&FParse::Param(FCommandLine::Get(),TEXT("THRange104"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("THOriginalCars104"))&&!ThamesTraffic104::Read(*this))return false;
    BuildCatchment104();
    return true;
}
