#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "TRWEndingSequenceComponent.generated.h"

class APlayerController;
class USoundBase;
class UTRWMessageWidget;

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWEndingSequenceComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWEndingSequenceComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Ending Sequence"
    )
    void StartEndingSequenceFromBlack();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Messages"
    )
    TArray<FName> EndingTextNames;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Messages",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
            )
    )
    float EndingMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Messages"
    )
    TObjectPtr<USoundBase> EndingMessageSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Messages",
        meta = (ClampMin = "0.0")
    )
    float EndingMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Messages",
        meta = (ClampMin = "0.01")
    )
    float EndingMessageSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind Audio"
    )
    TObjectPtr<USoundBase> RewindSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind Audio",
        meta = (ClampMin = "0.0")
    )
    float RewindSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind Audio",
        meta = (ClampMin = "0.01")
    )
    float RewindSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Sequence",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float FadeDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Sequence",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float BlackScreenDelay = 2.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Ending Sequence"
    )
    FName ReturnLevelName = NAME_None;

private:
    UPROPERTY()
    TObjectPtr<UTRWMessageWidget> ActiveMessageWidget;

    UPROPERTY()
    TObjectPtr<APlayerController> ActivePlayerController;

    UPROPERTY()
    TSubclassOf<UTRWMessageWidget> MessageWidgetClass;

    int32 CurrentMessageIndex = INDEX_NONE;

    bool bSequenceActive = false;

    FTimerHandle MessageDelayTimerHandle;

    UFUNCTION()
    void HandleMessageClosed();

    void BeginMessageSequence();

    void ShowNextMessage();

    bool ShowCurrentMessage();

    int32 GetEndingMessageCount() const;

    bool GetEndingMessageText(
        int32 MessageIndex,
        FText& OutMessage
    ) const;

    void FinishEndingSequence();

    void LockPlayerInput();

    void RestorePlayerInput();

    void ReleaseBlackScreen();
};