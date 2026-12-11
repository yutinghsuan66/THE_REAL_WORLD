#include "TRWShadowRegion.h"

#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SceneInterface.h"
#include "SceneView.h"

namespace
{
    constexpr int32 RegionsPerRow = 128;
    const FName RegionTextureParameter(TEXT("Shadow Region Data"));
    const FName RegionCountParameter(TEXT("Shadow Region Count"));
}

ATRWShadowRegion::ATRWShadowRegion()
{
    Boundary = CreateDefaultSubobject<USphereComponent>(TEXT("RegionBoundary"));
    SetRootComponent(Boundary);
    Boundary->SetSphereRadius(Radius);
    Boundary->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Boundary->SetGenerateOverlapEvents(false);
    Boundary->SetCanEverAffectNavigation(false);
    Boundary->SetHiddenInGame(true);
}

void ATRWShadowRegion::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Boundary->SetSphereRadius(Radius);
}

bool UTRWShadowRegionSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Editor || WorldType == EWorldType::PIE ||
        WorldType == EWorldType::Game;
}

void UTRWShadowRegionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    Tick(0.0f);
}

void UTRWShadowRegionSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    TArray<FLinearColor> Values;
    for (TActorIterator<ATRWShadowRegion> It(GetWorld()); It; ++It)
    {
        const ATRWShadowRegion& Region = **It;
        if (!Region.bEnabled)
        {
            continue;
        }

        const FVector Center = Region.GetActorLocation();
        const float Scale = Region.GetActorScale3D().GetAbsMax();
        Values.Emplace(Center.X, Center.Y, Center.Z, Region.Radius * Scale);
        Values.Emplace(Region.EdgeFeather * Scale, Region.ShadowFloor, 0.0f, 0.0f);
    }

    if (Values == LastValues)
    {
        return;
    }

    const int32 NewRegionCount = Values.Num() / 2;
    if (NewRegionCount > 0)
    {
        constexpr int32 Width = RegionsPerRow * 2;
        const int32 Height = FMath::DivideAndRoundUp(NewRegionCount, RegionsPerRow);
        TArray<FLinearColor> Pixels = Values;
        Pixels.SetNumZeroed(Width * Height);
        const TConstArrayView64<uint8> Bytes(
            reinterpret_cast<const uint8*>(Pixels.GetData()), Pixels.Num() * sizeof(FLinearColor));
        UTexture2D* Texture = UTexture2D::CreateTransient(
            Width, Height, PF_A32B32G32R32F, NAME_None, Bytes);
        if (!Texture)
        {
            return;
        }
        Texture->SRGB = false;
        Texture->Filter = TF_Nearest;
        Texture->UpdateResource();
        RegionTexture = Texture;
    }

    LastValues = MoveTemp(Values);
    RegionCount = NewRegionCount;
    for (const auto& Entry : Materials)
    {
        if (RegionTexture)
        {
            Entry.Value->SetTextureParameterValue(RegionTextureParameter, RegionTexture);
        }
        Entry.Value->SetScalarParameterValue(RegionCountParameter, RegionCount);
    }
}

UMaterialInstanceDynamic* UTRWShadowRegionSubsystem::GetMaterial(UMaterialInterface* Source)
{
    TObjectPtr<UMaterialInstanceDynamic>& Material = Materials.FindOrAdd(Source);
    if (!Material)
    {
        Material = UMaterialInstanceDynamic::Create(Source, this);
        if (RegionTexture)
        {
            Material->SetTextureParameterValue(RegionTextureParameter, RegionTexture);
        }
        Material->SetScalarParameterValue(RegionCountParameter, RegionCount);
    }
    return Material;
}

void UTRWShadowRegionBlendable::OverrideBlendableSettings(FSceneView& View, float Weight) const
{
    if (!SourceMaterial)
    {
        return;
    }

    UWorld* World = View.Family && View.Family->Scene ? View.Family->Scene->GetWorld() : nullptr;
    if (UTRWShadowRegionSubsystem* Regions = World ? World->GetSubsystem<UTRWShadowRegionSubsystem>() : nullptr)
    {
        Regions->GetMaterial(SourceMaterial)->OverrideBlendableSettings(View, Weight);
    }
    else
    {
        SourceMaterial->OverrideBlendableSettings(View, Weight);
    }
}

TStatId UTRWShadowRegionSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UTRWShadowRegionSubsystem, STATGROUP_Tickables);
}
