#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWInspectionSequenceComponent.generated.h"

class AActor;
class APlayerCameraManager;
class APlayerController;
class APawn;
class USceneComponent;
class USoundBase;
class UTRWEndingSequenceComponent;

USTRUCT(BlueprintType)
struct FTRWInspectionModelMove
{
    GENERATED_BODY()

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event"
    )
    TObjectPtr<AActor> Model = nullptr;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event"
    )
    TObjectPtr<AActor> Destination = nullptr;
};

UENUM()
enum class ETRWInspectionState : uint8
{
    Idle,
    Entering,
    Inspecting,
    EventPlaying,
    Flickering,
    FadingToBlack,
    BlackHold,
    Complete
};

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWInspectionSequenceComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWInspectionSequenceComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Inspection"
    )
    void StartInspection();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Entry",
        meta = (ClampMin = "0.01")
    )
    float EnterDuration = 0.8f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Entry"
    )
    FName InspectionPointName = TEXT("InspectionPoint");

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Look",
        meta = (
            ClampMin = "0.1",
            UIMin = "0.1"
        )
    )
    float RequiredLookTime = 2.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Look",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float MinLookSpeedDegreesPerSecond = 5.0f;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Final Look"
    )
    TObjectPtr<AActor> FinalLookTarget;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Final Look",
        meta = (
            ClampMin = "1.0",
            ClampMax = "90.0",
            UIMin = "1.0",
            UIMax = "45.0"
        )
    )
    float FinalLookAngleDegrees = 12.0f;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event"
    )
    TArray<FTRWInspectionModelMove> ModelMoves;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event",
        meta = (ClampMin = "0.01")
    )
    float ModelMoveDuration = 0.8f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event|Sound"
    )
    TObjectPtr<USoundBase> ModelMoveSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event|Sound",
        meta = (ClampMin = "0.0")
    )
    float ModelMoveSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event|Sound",
        meta = (ClampMin = "0.01")
    )
    float ModelMoveSoundPitch = 1.0f;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event|Light"
    )
    TObjectPtr<AActor> TargetLightActor;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Event|Light",
        meta = (ClampMin = "0.0")
    )
    float LightOffDelay = 2.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Screen",
        meta = (
            ClampMin = "0",
            UIMin = "0"
        )
    )
    int32 FlickerCount = 3;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Screen",
        meta = (
            ClampMin = "0.01",
            UIMin = "0.01"
        )
    )
    float FlickerInterval = 0.12f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Screen",
        meta = (
            ClampMin = "0.0",
            ClampMax = "1.0",
            UIMin = "0.0",
            UIMax = "1.0"
        )
    )
    float FlickerDarkAlpha = 0.85f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Screen",
        meta = (
            ClampMin = "0.01",
            UIMin = "0.01"
        )
    )
    float FinalBlackFadeDuration = 0.25f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Screen",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float BlackHoldDuration = 0.4f;


    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Inspection|Ending"
    )
    TObjectPtr<AActor> EndingSequenceActor;

private:
    struct FRuntimeModelMove
    {
        TWeakObjectPtr<AActor> Model;
        TWeakObjectPtr<AActor> Destination;
        FVector StartLocation = FVector::ZeroVector;
        FQuat StartRotation = FQuat::Identity;
    };

    void UpdateEntering(float DeltaTime);
    void UpdateInspecting(float DeltaTime);
    bool IsLookingAtFinalTarget(float& OutAngleDegrees) const;
    void BeginInspectionEvent();
    void UpdateInspectionEvent(float DeltaTime);
    void TurnOffTargetLight();

    void BeginScreenFlicker();
    void UpdateScreenFlicker(float DeltaTime);
    void BeginFinalBlackFade();
    void UpdateFinalBlackFade(float DeltaTime);
    void BeginBlackHold();
    void UpdateBlackHold(float DeltaTime);
    void BeginEndingHandoff();

    void SetScreenFade(float Alpha);
    USceneComponent* FindInspectionPoint() const;
    void RestorePlayerInput();

    UPROPERTY()
    TObjectPtr<APlayerController> ActivePlayerController;

    UPROPERTY()
    TObjectPtr<APlayerCameraManager> ActiveCameraManager;

    UPROPERTY()
    TObjectPtr<APawn> ActivePlayerPawn;

    UPROPERTY()
    TObjectPtr<USceneComponent> ActiveInspectionPoint;

    ETRWInspectionState State =
        ETRWInspectionState::Idle;

    FVector EntryStartLocation =
        FVector::ZeroVector;

    FRotator EntryStartControlRotation =
        FRotator::ZeroRotator;

    FRotator LastControlRotation =
        FRotator::ZeroRotator;


    TArray<FRuntimeModelMove> RuntimeModelMoves;

    float EntryElapsedTime = 0.0f;
    float AccumulatedLookTime = 0.0f;
    float EventElapsedTime = 0.0f;
    float FlickerElapsedTime = 0.0f;
    float BlackFadeElapsedTime = 0.0f;
    float BlackFadeStartAlpha = 0.0f;
    float BlackHoldElapsedTime = 0.0f;
    float CurrentScreenFadeAlpha = 0.0f;

    int32 FlickerStepIndex = 0;

    bool bMoveInputLocked = false;
    bool bLookInputLocked = false;
    bool bLookRequirementMet = false;
    bool bFinalLookTargetErrorLogged = false;
    bool bModelMoveComplete = false;
    bool bLightOffHandled = false;
    bool bEndingHandedOff = false;
};
