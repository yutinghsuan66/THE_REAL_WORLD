#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWRewindComponent.generated.h"

class APlayerController;
class APawn;

struct FTRWRewindFrame
{
    FVector Location = FVector::ZeroVector;

    FRotator ActorRotation = FRotator::ZeroRotator;

    FRotator ControlRotation = FRotator::ZeroRotator;
};

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWRewindComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWRewindComponent();

    bool StartRewind(
        APawn* PlayerPawn,
        APlayerController* PlayerController,
        const FSimpleDelegate& FinishedCallback
    );

    void FreezeRecording();

    void ResumeRecording();

    void ClearHistory();

    bool IsRewinding() const;

protected:
    virtual void BeginPlay() override;

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind",
        meta = (
            ClampMin = "1.0",
            UIMin = "1.0"
        )
    )
    float RecordDuration = 6.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind",
        meta = (
            ClampMin = "0.01",
            UIMin = "0.01"
        )
    )
    float SampleInterval = 0.05f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind",
        meta = (
            ClampMin = "0.1",
            UIMin = "0.1"
        )
    )
    float PlaybackSpeed = 2.0f;

private:
    void RecordFrame();

    void UpdateRewind(
        float DeltaTime
    );

    void ApplyFrame(
        int32 NewerIndex,
        int32 OlderIndex,
        float Alpha
    );

    void FinishRewind();

    TArray<FTRWRewindFrame> RecordedFrames;

    TWeakObjectPtr<APawn> ActivePawn;

    TWeakObjectPtr<APlayerController>
        ActivePlayerController;

    FSimpleDelegate RewindFinishedCallback;

    float RecordAccumulator = 0.0f;

    float RewindElapsed = 0.0f;

    bool bRecordingEnabled = true;

    bool bIsRewinding = false;
};
