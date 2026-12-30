#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Misc/PackageName.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/ObjectSaveContext.h"

DECLARE_LOG_CATEGORY_EXTERN(LogThamesForge, Log, All);
namespace Survey
{
    using FDoc = TSharedPtr<FJsonObject>;
    using FValue = TSharedPtr<FJsonValue>;
    using FList = TArray<FValue>;
    extern FString Root;
    extern FString Task;
    extern FString Options;
    extern bool bForce;
    FDoc Read(const FString& Path);
    FString File(const FString& Path);
    FString ObjectPath(const FString& PackagePath);
    template<class T> T* Get(const FString& Path)
    {
        return LoadObject<T>(nullptr, *ObjectPath(Path));
    }
    template<class T> T* Create(const FString& Path)
    {
        bool bExists = FPackageName::DoesPackageExist(Path);
        if(bExists)
        {
            T* Previous = Get<T>(Path);
            if(Previous) return Previous;
        }
        UPackage* Package = CreatePackage(*Path);
        Package->FullyLoad();
        const FString Name = FPackageName::GetLongPackageAssetName(Path);
        T* Asset = NewObject<T>(Package, FName(Name), RF_Public | RF_Standalone | RF_Transactional);
        FAssetRegistryModule::AssetCreated(Asset);
        return Asset;
    }
    bool Save(UObject* Asset);
    bool BakeImages();
    bool BakeShaders();
    bool BakeGeometry();
    bool BakeTravellerRig();
    bool BakePortrait102();
    bool BakeTrip102();
    bool BakeWardrobe96();
    bool BakeCollection99();
    bool BakeRacing98();
    bool BakePacer98();
    bool BakeMap();
    inline FVector Vec(const FList& A,int i=0){return FVector(A[i]->AsNumber(),A[i+1]->AsNumber(),A[i+2]->AsNumber());}
    inline FQuat Rot(const FList& A,int i=3){return FQuat(A[i]->AsNumber(),A[i+1]->AsNumber(),A[i+2]->AsNumber(),A[i+3]->AsNumber()).GetNormalized();}
    inline FTransform Xf(const FList& A){return FTransform(Rot(A),Vec(A),Vec(A,7));}
}
