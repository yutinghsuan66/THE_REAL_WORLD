#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWVisualWarmupActor.generated.h"

class SWidget;
class UMaterialInterface;
class UPostProcessComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class THEREALWORLD_API ATRWVisualWarmupActor
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWVisualWarmupActor();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup"
    )
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup"
    )
    TObjectPtr<UPostProcessComponent>
        WarmupPostProcess;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup"
    )
    TArray<TObjectPtr<UMaterialInterface>>
        MeshMaterials;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup"
    )
    TArray<TObjectPtr<UMaterialInterface>>
        PostProcessMaterials;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup",
        meta = (
            ClampMin = "0.05",
            UIMin = "0.05"
        )
    )
    float WarmupDuration = 0.25f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float TexturePrestreamDuration = 5.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Visual Warmup"
    )
    bool bUseBlackOverlay = true;

private:
    void StartWarmup();

    void CreateMeshWarmupComponents();

    void ActivatePostProcessWarmup();

    void AddBlackOverlay();

    void FinishWarmup();

    void RemoveBlackOverlay();

    void DestroyMeshWarmupComponents();

    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> WarmupStaticMesh;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>>
        WarmupMeshComponents;

    TSharedPtr<SWidget> WarmupOverlayWidget;

    FTimerHandle WarmupTimerHandle;

    bool bWarmupStarted = false;

    bool bWarmupFinished = false;
};
