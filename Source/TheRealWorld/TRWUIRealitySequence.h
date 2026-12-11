#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWUIRealitySequence.generated.h"

class APlayerController;
class ATRWPhysicalUI;
class UArrowComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
class UTRWMessageWidget;

UENUM(BlueprintType)
enum class ETRWUIRealitySequenceState : uint8
{
    Idle,
    WaitingForInitialFacing,
    ShowingWarning,
    WaitingForLookBack,
    WaitingForLookForward,
    PhysicalUIActive,
    Completed
};

UCLASS()
class THEREALWORLD_API ATRWUIRealitySequence
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWUIRealitySequence();

    virtual void Tick(
        float DeltaSeconds
    ) override;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|UI Reality Sequence"
    )
    void SetSequenceEnabled(
        bool bEnabled
    );

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|UI Reality Sequence"
    )
    void CompleteSequence();

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|UI Reality Sequence"
    )
    ETRWUIRealitySequenceState GetSequenceState() const;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence"
    )
    TObjectPtr<UBoxComponent> SequenceTrigger;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence"
    )
    bool bSequenceEnabled = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence"
    )
    bool bTriggerOnce = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning"
    )
    FName WarningTextName;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
        )
    )
    float WarningMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning"
    )
    TObjectPtr<USoundBase> WarningMessageSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning",
        meta = (ClampMin = "0.0")
    )
    float WarningMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning",
        meta = (ClampMin = "0.01")
    )
    float WarningMessageSoundPitch = 1.0f;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Warning",
        meta = (
            DisplayName = "Actors To Show After Warning"
        )
    )
    TArray<TObjectPtr<AActor>> ActorsToShowAfterWarning;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Look"
    )
    TObjectPtr<UArrowComponent> InitialFacingDirection;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Look",
        meta = (
            ClampMin = "0.0",
            ClampMax = "90.0"
        )
    )
    float InitialFacingAngleDegrees = 15.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Look",
        meta = (
            ClampMin = "90.0",
            ClampMax = "180.0"
        )
    )
    float LookBackAngleDegrees = 120.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Look",
        meta = (
            ClampMin = "0.0",
            ClampMax = "90.0"
        )
    )
    float LookForwardAngleDegrees = 35.0f;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Completion",
        meta = (
            DisplayName = "Actors To Hide After Final Interaction"
        )
    )
    TArray<TObjectPtr<AActor>> SequenceStartBlockers;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Completion"
    )
    TObjectPtr<AActor> CompletionInteractableActor;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|UI Reality Sequence|Physical UI"
    )
    TArray<TObjectPtr<ATRWPhysicalUI>> PhysicalUIActors;

private:
    UPROPERTY()
    TSubclassOf<UTRWMessageWidget> MessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget> ActiveMessageWidget;

    UPROPERTY()
    TObjectPtr<APlayerController> ActivePlayerController;

    ETRWUIRealitySequenceState SequenceState =
        ETRWUIRealitySequenceState::Idle;

    FVector InitialForward =
        FVector::ForwardVector;

    bool bHasTriggered = false;

    UFUNCTION()
    void HandleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    UFUNCTION()
    void HandleMessageClosed();

    void StartSequence(
        APlayerController* PlayerController
    );

    bool ShowWarningMessage(
        APlayerController* PlayerController
    );

    void BeginLookBackDetection();

    void UpdateCompletionState();

    void UpdateInitialFacing();

    void UpdateLookDirection();

    FVector GetFlatViewForward() const;

    FVector GetFlatInitialFacingDirection() const;

    void ActivatePhysicalUI();

    void SetActorsToShowAfterWarningActive(
        bool bActive
    );

    void RestorePlayerInput();
};
