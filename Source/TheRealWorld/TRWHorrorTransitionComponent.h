#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWHorrorTransitionComponent.generated.h"

class APlayerController;
class USoundBase;
class UTRWInteractableComponent;
class UTRWMessageWidget;

UCLASS(
    ClassGroup = (TRW),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWHorrorTransitionComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWHorrorTransitionComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Horror Transition"
    )
    void StartTransition();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    bool bStartOnOwnerFlowEvent = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    FName TransitionTextName = NAME_None;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float FadeDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
        )
    )
    float MessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    FVector2D PairMessageOffset =
        FVector2D(20.0f, 20.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "1",
            UIMin = "1"
        )
    )
    int32 BurstMessageCount = 30;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.01",
            UIMin = "0.01"
        )
    )
    float BurstMessageInterval = 0.04f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float BurstHoldDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.1",
            UIMin = "0.1"
        )
    )
    float BurstMinimumScale = 0.9f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (
            ClampMin = "0.1",
            UIMin = "0.1"
        )
    )
    float BurstMaximumScale = 1.1f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    TObjectPtr<USoundBase> MessageOpenSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (ClampMin = "0.0")
    )
    float MessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition",
        meta = (ClampMin = "0.01")
    )
    float MessageSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    FName DestinationLevelName;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Horror Transition"
    )
    TSubclassOf<UTRWMessageWidget> MessageWidgetClass;

private:
    void HandleFadeOutComplete();

    void ShowSingleMessage();

    void HandleSingleMessageClosed();

    void ShowMessagePair();

    void HandlePairMessageClosed();

    void BeginBurst();

    void SpawnBurstMessage();

    void FinishBurst();

    void ConfigureUIInput(
        UTRWMessageWidget* FocusWidget
    );

    void PlayOpenSound();

    void ClearSingleMessage();

    void ClearPairMessages();

    void ClearBurstMessages();

    void OpenDestinationLevel();

    UPROPERTY()
    TObjectPtr<APlayerController>
        TransitionPlayerController;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget>
        SingleMessageWidget;

    UPROPERTY()
    TArray<TObjectPtr<UTRWMessageWidget>>
        PairMessageWidgets;

    UPROPERTY()
    TArray<TObjectPtr<UTRWMessageWidget>>
        BurstMessageWidgets;

    FText ResolvedTransitionMessage;

    bool bTransitionInProgress = false;

    int32 SpawnedBurstMessageCount = 0;

    FTimerHandle FadeTimerHandle;

    FTimerHandle BurstSpawnTimerHandle;

    FTimerHandle BurstHoldTimerHandle;
};
