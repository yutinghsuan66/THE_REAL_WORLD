#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/BlendableInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "TRWShadowRegion.generated.h"

class USphereComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;

UCLASS()
class THEREALWORLD_API ATRWShadowRegion : public AActor
{
    GENERATED_BODY()

public:
    ATRWShadowRegion();
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, Category = "Shadow Region")
    bool bEnabled = true;

    UPROPERTY(EditAnywhere, Category = "Shadow Region", meta = (ClampMin = "1", Units = "cm"))
    float Radius = 650.0f;

    UPROPERTY(EditAnywhere, Category = "Shadow Region", meta = (ClampMin = "0", Units = "cm"))
    float EdgeFeather = 350.0f;

    UPROPERTY(EditAnywhere, Category = "Shadow Region", meta = (ClampMin = "0", ClampMax = "1"))
    float ShadowFloor = 0.13f;

private:
    UPROPERTY(VisibleAnywhere, Category = "Shadow Region")
    TObjectPtr<USphereComponent> Boundary;
};

UCLASS()
class UTRWShadowRegionSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
    virtual bool IsTickableInEditor() const override { return true; }
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

public:
    UMaterialInstanceDynamic* GetMaterial(UMaterialInterface* Source);

private:
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RegionTexture;

    UPROPERTY(Transient)
    TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInstanceDynamic>> Materials;

    TArray<FLinearColor> LastValues;
    int32 RegionCount = 0;
};

UCLASS(EditInlineNew)
class UTRWShadowRegionBlendable : public UObject, public IBlendableInterface
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Shadow Region")
    TObjectPtr<UMaterialInterface> SourceMaterial;

    virtual void OverrideBlendableSettings(FSceneView& View, float Weight) const override;
};
