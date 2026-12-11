#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "TRWRewindSubsystem.generated.h"

class APlayerController; class UAudioComponent;
class APawn; class USoundBase;

struct FTRWStoredRewindFrame
{
    FVector Location = FVector::ZeroVector;

    FRotator ActorRotation = FRotator::ZeroRotator;

    FRotator ControlRotation = FRotator::ZeroRotator;
};

enum class ETRWRewindReplayPhase : uint8
{
    None,
    PendingWorld,
    StartDelay,
    FadeIn,
    Playback,
    FadeOut,
    BlackHold
};

UCLASS()
class THEREALWORLD_API UTRWRewindSubsystem
    : public UGameInstanceSubsystem,
      public FTickableGameObject
{
    GENERATED_BODY()

public:
    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    virtual void Deinitialize() override;

    virtual void Tick(
        float DeltaTime
    ) override;

    virtual TStatId GetStatId() const override;

    virtual bool IsTickable() const override;

    virtual bool IsTickableWhenPaused() const override;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Rewind"
    )
    bool StartRecording();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Rewind"
    )
    void FreezeRecording();

    bool RequestFinalReplay(
        FName InTitleLevelName,
        USoundBase* InReplaySound,
        float InReplaySoundVolume = 1.0f,
        float InReplaySoundPitch = 1.0f
    );

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Rewind"
    )
    bool IsRecording() const;

    bool HasFrozenRecording() const;

    FName GetSourceLevelName() const;

    void ResetRecordingState();

private:
    void UpdateRecording(
        float DeltaTime
    );

    void CaptureFrame(
        bool bForceCapture
    );

    bool ShouldStoreFrame(
        const FTRWStoredRewindFrame& NewFrame
    ) const;

    void UpdateReplay(
        float DeltaTime
    );

    bool PrepareReplay();

    void BeginReplayFadeIn();

    void BeginPlayback();

    void UpdatePlayback(
        float DeltaTime
    );

    void ApplyReplayFrame(
        int32 NewerIndex,
        int32 OlderIndex,
        float Alpha
    );

    void BeginReplayFadeOut();

    void BeginReplayBlackHold();

    void FinishReplay();

    void SuppressReplayUI();

    void DisableReplayInteractionEffects();

    void StartReplaySound();

    void StopReplaySound();

    static constexpr float SampleInterval = 0.05f;

    static constexpr float MinimumLocationChange = 10.0f;

    static constexpr float MinimumRotationChange = 2.0f;

    static constexpr float SlowPlaybackDuration = 1.0f;

    static constexpr float SlowPlaybackSpeed = 2.5f;

    static constexpr float FastPlaybackDuration = 8.0f;

    static constexpr float ReplayStartDelay = 0.15f;

    static constexpr float ReplayFadeInDuration = 0.4f;

    static constexpr float ReplayFadeOutDuration = 0.4f;

    static constexpr float ReplayBlackHoldDuration = 3.0f;

    UPROPERTY()
    TObjectPtr<USoundBase> ReplaySound;

    TWeakObjectPtr<UAudioComponent>
        ActiveReplayAudioComponent;

    float ReplaySoundVolume = 1.0f;

    float ReplaySoundPitch = 1.0f;

    TArray<FTRWStoredRewindFrame> RecordedFrames;

    TWeakObjectPtr<APawn> ReplayPawn;

    TWeakObjectPtr<APlayerController>
        ReplayPlayerController;

    FName SourceLevelName;

    FName FinalTitleLevelName;

    float RecordAccumulator = 0.0f;

    float ReplayPhaseElapsed = 0.0f;

    float PlaybackElapsed = 0.0f;

    bool bRecordingEnabled = false;

    bool bHasFrozenRecording = false;

    ETRWRewindReplayPhase ReplayPhase =
        ETRWRewindReplayPhase::None;
};
