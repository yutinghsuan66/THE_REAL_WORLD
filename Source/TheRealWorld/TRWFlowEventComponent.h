#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TRWFlowEventComponent.generated.h"

class APlayerController;
class USoundBase;
class UTRWMessageWidget;
class UTRWProgressSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FTRWFlowEventActivated
);

UCLASS(
    ClassGroup = (TRW),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWFlowEventComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWFlowEventComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Flow"
    )
    bool TryActivate();

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Flow"
    )
    bool CanActivate() const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Flow"
    )
    bool HasActivated() const;

    UPROPERTY(
        BlueprintAssignable,
        Category = "TRW|Flow"
    )
    FTRWFlowEventActivated OnFlowEventActivated;

protected:
    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Flow Conditions"
    )
    FGameplayTagContainer RequiredTags;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Flow Conditions"
    )
    FGameplayTagContainer BlockedTags;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Flow Result"
    )
    FGameplayTagContainer GrantedTags;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Flow"
    )
    bool bTriggerOnce = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition"
    )
    bool bUseLevelTransition = false;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides,
            MultiLine = "true"
        )
    )
    TArray<FText> TransitionMessages;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides,
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float TransitionFadeDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides,
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
        )
    )
    float TransitionMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides
        )
    )
    TObjectPtr<USoundBase> TransitionMessageOpenSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides,
            ClampMin = "0.0"
        )
    )
    float TransitionMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides,
            ClampMin = "0.01"
        )
    )
    float TransitionMessageSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Level Transition",
        meta = (
            EditCondition = "bUseLevelTransition",
            EditConditionHides
        )
    )
    FName DestinationLevelName;

private:
    void BeginLevelTransition();

    void HandleTransitionFadeOutComplete();

    void ShowCurrentTransitionMessage();

    void HandleTransitionMessageClosed();

    void ConfigureTransitionMessageInput();

    void OpenDestinationLevel();

    bool bHasActivated = false;

    bool bTransitionInProgress = false;

    int32 CurrentTransitionMessageIndex = INDEX_NONE;

    UPROPERTY()
    TObjectPtr<APlayerController>
        TransitionPlayerController;

    UPROPERTY()
    TSubclassOf<UTRWMessageWidget>
        MessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget>
        ActiveTransitionMessageWidget;

    FTimerHandle TransitionFadeTimerHandle;

    UTRWProgressSubsystem*
        GetProgressSubsystem() const;
};
