#include "ThamesKensington.h"
#include "ThamesData.h"
#include "ThamesDistrict.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

bool FThamesKensington::Open()
{
    FString Text;
    const FString File=FPaths::ProjectContentDir()/TEXT("KensingtonData/district.json");
    if(!FFileHelper::LoadFileToString(Text,*File))return false;
    FThamesSurvey::FEntry Doc;
    auto Reader=TJsonReaderFactory<>::Create(Text);
    if(!FJsonSerializer::Deserialize(Reader,Doc)||!Doc||Doc->GetIntegerField(TEXT("version"))!=2)return false;
    if(Doc->GetStringField(TEXT("collision"))!=TEXT("63a45ceabc956ea7dc56c30dbe0f394225d77c2f815d20083ff25853a7dd38cd"))
        return false;
    // Use the same directory records as the original landings. Coordinates come
    // from the verified foot mesh, never from the position of a label on the map.
    static constexpr ThamesLocalGuide::FEntry Places[]={
        {TEXT("帝国理工正门"),TEXT("Imperial College London"),TEXT("校园 · 正门"),TEXT("Exhibition Road, South Kensington"),
         TEXT("沿展览路进入主入口，向南可步行前往博物馆区。"),TEXT("IC 帝国理工学院 Imperial Main Entrance"),TEXT("Imperial%20College%20London"),TEXT(""),1,0,0,0,0,0},
        {TEXT("女王塔草坪"),TEXT("Queen’s Lawn"),TEXT("校园 · 草坪"),TEXT("Imperial College London, South Kensington"),
         TEXT("草坪旁可近看女王塔基座和台阶。"),TEXT("Queens Tower Queen's Lawn 女王塔 IC"),TEXT("Queens%20Tower%20Imperial"),TEXT(""),1,0,0,0,0,0},
        {TEXT("南肯辛顿站入口"),TEXT("South Kensington Station"),TEXT("交通 · 地铁站"),TEXT("Thurloe Street, South Kensington"),
         TEXT("穿过拱廊进入售票大厅，沿楼梯下到 1、2 号站台，按 E 乘地铁前往威斯敏斯特站。"),TEXT("South Ken 南肯 地铁 Tube Arcade"),TEXT("South%20Kensington%20Station"),TEXT(""),1,0,0,0,0,0},
        {TEXT("展览路"),TEXT("Exhibition Road"),TEXT("街景 · 博物馆区"),TEXT("South Kensington, London"),
         TEXT("向北通往帝国理工校园，向南可到南肯辛顿站。"),TEXT("博物馆 Museum South Ken"),TEXT("Exhibition%20Road"),TEXT(""),1,0,0,0,0,0},
        {TEXT("阿尔伯特纪念碑"),TEXT("Albert Memorial"),TEXT("地标 · 纪念碑"),TEXT("Kensington Gardens, London"),
         TEXT("沿纪念碑周边步道可以观察雕塑和台基。"),TEXT("肯辛顿花园 阿尔伯特"),TEXT("Albert%20Memorial"),TEXT(""),1,0,0,0,0,0},
        {TEXT("肯辛顿花园北侧"),TEXT("Kensington Gardens"),TEXT("公园 · 步道"),TEXT("Bayswater Road, London"),
         TEXT("从花园北侧沿林间步道走向湖畔，向北可到女王道。"),TEXT("公园 花园 Hyde Park"),TEXT("Kensington%20Gardens"),TEXT(""),1,0,0,0,0,0},
        {TEXT("贝斯沃特"),TEXT("Bayswater · Queensway"),TEXT("街景 · 女王道"),TEXT("Queensway, Bayswater"),
         TEXT("沿街可看店面和车站入口，向南通往肯辛顿花园。"),TEXT("女王道 贝斯沃特站 W2"),TEXT("Bayswater%20Station"),TEXT(""),1,0,0,0,0,0},
        {TEXT("怀特利百货旧址"),TEXT("The Whiteley"),TEXT("建筑 · 街景"),TEXT("Queensway, Bayswater"),
         TEXT("从女王道一侧观看建筑立面和街角。"),TEXT("Whiteleys W2 贝斯沃特"),TEXT("The%20Whiteley%20Queensway"),TEXT(""),1,0,0,0,0,0},
        {TEXT("皮卡迪利线西行站台"),TEXT("Piccadilly · Westbound"),TEXT("交通 · 地下站台"),TEXT("South Kensington Station"),
         TEXT("此层未开放乘车。沿站内通道返回大厅，前往 1、2 号站台可乘地铁去威斯敏斯特站。"),TEXT("皮卡迪利线 南肯 地铁 Underground Platform"),TEXT("South%20Kensington%20Station"),TEXT(""),1,0,0,0,0,0}
    };
    static_assert(UE_ARRAY_COUNT(Places)==Count);
    for(const auto& It:Doc->GetArrayField(TEXT("stops")))
    {
        const auto& P=It->AsArray();
        if(P.Num()!=5||Stops.Num()>=Count)return false;
        auto Place=Places[Stops.Num()];
        Place.North=P[0]->AsNumber()*.01;Place.East=P[1]->AsNumber()*.01;
        Place.Height=P[2]->AsNumber()*.01;
        Place.Yaw=P[3]->AsNumber();Place.Pitch=P[4]->AsNumber();
        Stops.Add(Place);
    }
    for(const auto& It:Doc->GetArrayField(TEXT("labels")))
    {
        const auto& Row=It->AsArray();
        if(Row.Num()!=6)return false;
        Streets.Add(FStreet{Row[0]->AsString(),Row[1]->AsNumber(),Row[2]->AsNumber(),
            Row[3]->AsNumber(),int32(Row[4]->AsNumber()),Row[5]->AsNumber()});
    }
    for(const auto& It:Doc->GetArrayField(TEXT("guides")))
    {
        const auto& Row=It->AsObject();
        if(!Row)return false;
        auto& Path=Guides.AddDefaulted_GetRef();
        Path.Name=Row->GetStringField(TEXT("name"));
        if(Path.Name==TEXT("Southken"))Path.Name=TEXT("South Kensington • Queen’s Lawn");
        const auto& Points=Row->GetArrayField(TEXT("points"));
        Path.Steps.Reserve(Points.Num());
        for(const auto& Point:Points)
        {
            if(Point->AsArray().Num()!=3)return false;
            const FVector P=FThamesSurvey::V(Point->AsArray());
            if(Path.Steps.IsEmpty()){Path.Steps.Add(FThamesKnot{0,P,FVector::ForwardVector});continue;}
            auto& Last=Path.Steps.Last();
            const FVector Delta=P-Last.Feet;
            const double Length=Delta.Size();
            if(Length<.01)continue;
            Last.Tangent=Delta.GetSafeNormal2D();
            Path.Steps.Add(FThamesKnot{Last.Distance+Length,P,Last.Tangent});
        }
        if(Path.Steps.Num()<2)return false;
    }
    if(Guides.Num()!=9)return false;
    for(const auto& It:Doc->GetArrayField(TEXT("cells")))
    {
        const auto& Row=It->AsObject();
        if(!Row)return false;
        auto& Cell=Cells.AddDefaulted_GetRef();
        const auto& O=Row->GetArrayField(TEXT("origin"));
        const auto& B=Row->GetArrayField(TEXT("bounds"));
        if(O.Num()!=3||B.Num()!=4)return false;
        Cell.Origin=FThamesSurvey::V(O);
        Cell.Min=FVector2D(Cell.Origin)+FVector2D(B[0]->AsNumber(),B[1]->AsNumber());
        Cell.Max=FVector2D(Cell.Origin)+FVector2D(B[2]->AsNumber(),B[3]->AsNumber());
        for(const auto& Light:Row->GetArrayField(TEXT("lamps")))
        {
            const auto& Values=Light->AsArray();
            if(Values.Num()!=8)return false;
            auto& L=Cell.Lamps.AddDefaulted_GetRef();
            L.Position=FThamesSurvey::V(Values);
            L.Hue=FLinearColor(Values[3]->AsNumber(),Values[4]->AsNumber(),Values[5]->AsNumber());
            L.Day=Values[6]->AsNumber();
            L.Dusk=Values[7]->AsNumber();
        }
        auto Add=[&](const FString& Name)
        {
            Cell.Paths.Emplace(FString(TEXT("/Game/Kensington/Mesh/"))+Name+TEXT(".")+Name);
        };
        const FString ID=Row->GetStringField(TEXT("id"));
        Add(TEXT("View")+ID);
        Add(TEXT("Foot")+ID);
        const auto& Groups=Row->GetObjectField(TEXT("kits"));
        if(!Groups)return false;
        for(const auto& Pair:Groups->Values)
        {
            Add(FString(Pair.Key.ToView()));
            auto& Batch=Cell.Kits.AddDefaulted_GetRef();
            for(const auto& Item:Pair.Value->AsArray())
            {
                const auto& T=Item->AsArray();
                if(T.Num()!=10)return false;
                Batch.Emplace(FThamesSurvey::Q(T,3),FThamesSurvey::V(T)-Cell.Origin,FThamesSurvey::V(T,7));
            }
        }
    }
    return Stops.Num()==Count&&Cells.Num()==370;
}

void FThamesKensington::FCell::Release()
{
    for(auto& Lamp:Lamps)if(auto* Light=Lamp.Light.Get()){Light->DestroyComponent();Lamp.Light.Reset();}
    for(auto& Part:Parts)if(auto* C=Part.Get())C->DestroyComponent();
    Parts.Reset();
    if(Ticket)Ticket->CancelHandle();
    Ticket.Reset();
    Broken=false;
}

bool FThamesKensington::HasCellResources() const
{
    for(const auto& Cell:Cells)
    {
        if(Cell.Ticket||!Cell.Parts.IsEmpty())return true;
        for(const auto& Lamp:Cell.Lamps)if(Lamp.Light.IsValid())return true;
    }
    return false;
}

bool FThamesKensington::MaskBackdrop(AActor* Host)
{
    // The non-spatial backdrop survives both World Partition streaming and Tube travel.
    // Change only authored, unoverridden slots on the overlapping background tiles.
    TMap<FName,UMaterialInterface*> Replacement;
    for(const TCHAR* Kind:{TEXT("Horizon"),TEXT("Solid"),TEXT("Fabric"),TEXT("Tide")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Kensington/M_West%s.M_West%s"),Kind,Kind);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Material)return false;
        Replacement.Add(FName(*FString::Printf(TEXT("M_%s"),Kind)),Material);
    }
    const FBox Area(FVector(-153600,-524800,-100000),FVector(153600,-215000,100000));
    int32 Walls=0,Water=0;
    for(TActorIterator<AThamesDistrict> It(Host->GetWorld());It;++It)
    {
        if(It->Layer!=TEXT("Horizon")&&It->Layer!=TEXT("Base"))continue;
        if(!Area.Intersect(It->GetComponentsBoundingBox(true)))continue;
        TInlineComponentArray<UStaticMeshComponent*> Parts(*It);
        for(auto* Mesh:Parts)
        {
            auto* Asset=Mesh->GetStaticMesh();
            if(!Asset)continue;
            for(int32 I=0;I<Mesh->GetNumMaterials();++I)
            {
                auto* Original=Mesh->GetMaterial(I);
                if(!Original||Original!=Asset->GetMaterial(I))continue;
                auto* Material=Replacement.FindRef(Original->GetFName());
                if(!Material)continue;
                Mesh->SetMaterial(I,Material);
                if(Mesh->GetMaterial(I)!=Material)continue;
                if(Original->GetFName()==TEXT("M_Horizon"))++Walls;
                if(Original->GetFName()==TEXT("M_Tide"))++Water;
                auto& Slot=Backdrop.AddDefaulted_GetRef();
                Slot.Mesh=Mesh;Slot.Index=I;
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("THAMES_WEST_BACKDROP slots=%d walls=%d water=%d"),Backdrop.Num(),Walls,Water);
    return true;
}

void FThamesKensington::RestoreBackdrop()
{
    for(const auto& Slot:Backdrop)
        if(auto* Mesh=Slot.Mesh.Get())Mesh->SetMaterial(Slot.Index,nullptr);
    Backdrop.Reset();
}

FThamesKensington::~FThamesKensington()
{
    RestoreBackdrop();
    for(auto& C:Cells)C.Release();
}

bool FThamesKensington::FCell::Register(AActor* Host)
{
    // Validate every dependency before publishing a cell. A missing wall must not
    // leave a walkable invisible street, or a visible street without its floor.
    TArray<UStaticMesh*> Meshes;
    for(const auto& Path:Paths)
    {
        auto* Mesh=Cast<UStaticMesh>(Path.ResolveObject());
        if(!Mesh)return false;
        Meshes.Add(Mesh);
    }
    for(int32 I=0;I<Meshes.Num();++I)
    {
        const bool Foot=I==1;
        auto* Group=I>=2?NewObject<UInstancedStaticMeshComponent>(Host,NAME_None,RF_Transient):nullptr;
        UStaticMeshComponent* C=Group?static_cast<UStaticMeshComponent*>(Group):
            NewObject<UStaticMeshComponent>(Host,NAME_None,RF_Transient);
        C->SetMobility(EComponentMobility::Movable);
        C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);
        C->SetStaticMesh(Meshes[I]);
        C->SetCollisionEnabled(Foot?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        C->SetCollisionResponseToAllChannels(ECR_Ignore);
        if(Foot)C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        C->SetHiddenInGame(Foot);
        C->SetVisibility(!Foot);
        C->SetCastShadow(!Foot);
        C->SetWorldLocation(Origin);
        if(Group)Group->AddInstances(Kits[I-2],false,false,false);
        C->RegisterComponent();
        Parts.Add(C);
    }
    return true;
}

void FThamesKensington::FCell::LightStreet(AActor* Host,const FVector& Feet,bool Night)
{
    // The Thames sky is already active. Approximate only nearby practical lights,
    // especially the underground platforms, using the project's low exposure scale.
    for(auto& Lamp:Lamps)
    {
        const float Power=Night?Lamp.Dusk:Lamp.Day;
        const double Limit=Lamp.Light.IsValid()?4800.:4000.;
        if(Power<=0||FVector::DistSquared(Feet,Lamp.Position)>Limit*Limit)
        {
            if(auto* L=Lamp.Light.Get()){L->DestroyComponent();Lamp.Light.Reset();}
            continue;
        }
        if(!Lamp.Light.IsValid())
        {
            auto* L=NewObject<UPointLightComponent>(Host,NAME_None,RF_Transient);
            L->SetMobility(EComponentMobility::Movable);
            L->SetWorldLocation(Lamp.Position);
            L->SetCastShadows(false);
            L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetLightColor(Lamp.Hue,false);
            L->SetAttenuationRadius(720.f);
            L->SetSourceRadius(22.f);
            L->SetVolumetricScatteringIntensity(0.f);
            L->SetIntensity(Power*.016f);
            L->RegisterComponent();
            Lamp.Light=L;
        }
        else Lamp.Light->SetIntensity(Power*.016f);
    }
}

void FThamesKensington::Update(AActor* Host,const FVector& Feet,bool Waiting,float Delta,int32 Weather)
{
    if(!West(Feet))
    {
        if(Active){RestoreBackdrop();for(auto& C:Cells)C.Release();}
        Next=0;Active=Failed=false;Ready=true;
        return;
    }
    if(!Waiting&&(Next-=Delta)>0)return;
    Next=.08f;
    Ready=true;Failed=false;
    if(!Host||(!Active&&!MaskBackdrop(Host))){Ready=false;Failed=true;return;}
    Active=true;
    const FVector2D P(Feet);
    int32 Loading=0,Registered=0;
    TArray<TPair<double,int32>> Queue;
    for(int32 I=0;I<Cells.Num();++I)
    {
        auto& Cell=Cells[I];
        const FVector2D Closest(FMath::Clamp(P.X,Cell.Min.X,Cell.Max.X),FMath::Clamp(P.Y,Cell.Min.Y,Cell.Max.Y));
        const double D=(P-Closest).SizeSquared();
        if(D>39000.*39000.)
        {
            if(Cell.Ticket||Cell.Broken)Cell.Release();
            continue;
        }
        if(Cell.Ticket&&Cell.Parts.IsEmpty())
        {
            if(!Cell.Ticket->HasLoadCompleted()||Registered>=(Waiting?4:1))++Loading;
            else
            {
                ++Registered;
                if(!Cell.Register(Host))
                {
                    UE_LOG(LogTemp,Error,TEXT("Kensington missing assets in %s"),*Cell.Paths[0].ToString());
                    Cell.Release();Cell.Broken=true;
                }
            }
        }
        if(!Cell.Parts.IsEmpty()&&!Cell.Lamps.IsEmpty())Cell.LightStreet(Host,Feet,Weather==4||Weather==5);
        if(D<11500.*11500.&&Cell.Parts.IsEmpty())
        {
            Ready=false;
            Failed|=Cell.Broken;
        }
        if(!Cell.Ticket&&!Cell.Broken&&D<31000.*31000.)Queue.Emplace(D,I);
    }
    Queue.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
    for(const auto& Item:Queue)
    {
        if(Loading>=(Waiting?6:2))break;
        auto& Cell=Cells[Item.Value];
        Cell.Ticket=UAssetManager::GetStreamableManager().RequestAsyncLoad(
            Cell.Paths,FStreamableDelegate(),FStreamableManager::DefaultAsyncLoadPriority);
        if(!Cell.Ticket)Cell.Broken=true;
        ++Loading;
    }
}
