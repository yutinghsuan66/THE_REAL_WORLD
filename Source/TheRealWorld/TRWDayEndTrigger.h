#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWDayEndTrigger.generated.h"

class APlayerController;
class APawn;
class UBoxComponent;
class USoundBase;
class UTRWMessageWidget;
class UTRWProgressSubsystem;
class UTRWRewindComponent;

UCLASS()
class THEREALWORLD_API ATRWDayEndTrigger
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWDayEndTrigger();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void NotifyActorBeginOverlap(
        AActor* OtherActor
    ) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Day End"
    )
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind"
    )
    TObjectPtr<UTRWRewindComponent>
        RewindComponent;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Day End"
    )
    TObjectPtr<AActor> DayStartPoint;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Day End",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float FadeDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TRW|Day End", meta = (ClampMin = "0.0"))
    float BlackHoldDuration = 2.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day|Localization"
    )
    TArray<FName> FinalMessageTextNames;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day|Fallback",
        meta = (MultiLine = "true")
    )
    TArray<FText> FinalMessages;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
            )
    )
    float FinalMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day"
    )
    TObjectPtr<USoundBase> FinalMessageOpenSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day",
        meta = (ClampMin = "0.0")
    )
    float FinalMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day",
        meta = (ClampMin = "0.01")
    )
    float FinalMessageSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float TitleFadeDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float TitleBlackHoldDuration = 0.15f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Final Day"
    )
    FName TitleLevelName;

private:
    void HandleFinalMessageClosed();

    void ConfigureTriggerCollision();

    void BeginDayTransition(
        APawn* PlayerPawn,
        APlayerController* PlayerController
    );

    void CompleteFadeOut();

    void StartFadeIn();

    void FinishDayTransition();

    void HandleFinalDayReached(
        APawn* PlayerPawn,
        APlayerController* PlayerController
    );

    void ShowCurrentFinalMessage();

    int32 GetFinalMessageCount() const;

    FText GetFinalMessageText(
        int32 MessageIndex
    ) const;

    void ConfigureMessageInput();

    void ConfigureTitleTransitionInput();

    void RestoreGameInput();

    void BeginReturnToTitle();

    void CompleteReturnToTitle();

    void SetPlayerInputLocked(
        bool bLocked
    );

    UTRWProgressSubsystem*
        GetProgressSubsystem() const;

    bool bIsTransitioning = false;

    bool bFinalDayTriggered = false;

    bool bIsReturningToTitle = false;

    int32 CurrentFinalMessageIndex = INDEX_NONE;

    UPROPERTY()
    TObjectPtr<APawn> TransitionPawn;

    UPROPERTY()
    TObjectPtr<APlayerController>
        TransitionPlayerController;

    UPROPERTY()
    TSubclassOf<UTRWMessageWidget>
        MessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget>
        ActiveFinalMessageWidget;

    FTimerHandle FadeOutTimerHandle;

    FTimerHandle BlackHoldTimerHandle;

    FTimerHandle FadeInTimerHandle;

    FTimerHandle TitleFadeTimerHandle;
};
