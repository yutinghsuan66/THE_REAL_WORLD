#pragma once

#include "CoreMinimal.h"
#include "TRWPhysicalUI.h"
#include "TRWReactivePhysicalUI.generated.h"

class UBoxComponent;
class USceneComponent;
class UPrimitiveComponent;
class USoundBase;
struct FHitResult;

UCLASS()
class THEREALWORLD_API ATRWReactivePhysicalUI
    : public ATRWPhysicalUI
{
    GENERATED_BODY()

public:
    ATRWReactivePhysicalUI();

    virtual void Tick(
        float DeltaTime
    ) override;

    virtual void SetPhysicalUIActive(
        bool bActive
    ) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI"
    )
    TObjectPtr<UBoxComponent> ReactionTrigger;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI"
    )
    TObjectPtr<USceneComponent> MoveTarget;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI",
        meta = (ClampMin = "0.01")
    )
    float MoveDuration = 0.12f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI|Sound"
    )
    TObjectPtr<USoundBase> MoveSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI|Sound",
        meta = (ClampMin = "0.0")
    )
    float MoveSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Reactive Physical UI|Sound",
        meta = (ClampMin = "0.01")
    )
    float MoveSoundPitch = 1.0f;

private:
    UFUNCTION()
    void HandleReactionTriggerBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    void StartReactionMove();

    FVector StartLocation = FVector::ZeroVector;
    FVector TargetWorldLocation = FVector::ZeroVector;

    float MoveElapsedTime = 0.0f;

    bool bIsMoving = false;
    bool bHasReacted = false;
};
