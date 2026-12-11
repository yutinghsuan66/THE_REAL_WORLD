#include "TRWRewindSubsystem.h"

#include "TRWProgressSubsystem.h"
#include "TRWPickupComponent.h"
#include "TRWInteractableComponent.h"
#include "TRWPickupDisplayComponent.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Stats/Stats.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRewind,
    Log,
    All
);

namespace
{
    float GetMaximumRotationDelta(
        const FRotator& A,
        const FRotator& B
    )
    {
        const float PitchDelta =
            FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    A.Pitch,
                    B.Pitch
                )
            );

        const float YawDelta =
            FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    A.Yaw,
                    B.Yaw
                )
            );

        const float RollDelta =
            FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    A.Roll,
                    B.Roll
                )
            );

        return FMath::Max3(
            PitchDelta,
            YawDelta,
            RollDelta
        );
    }
}

void UTRWRewindSubsystem::Initialize(
    FSubsystemCollectionBase& Collection
)
{
    Super::Initialize(Collection);

    ResetRecordingState();

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT("Rewind subsystem initialized.")
    );
}

void UTRWRewindSubsystem::Deinitialize()
{
    StopReplaySound();

    ReplaySound = nullptr;

    RecordedFrames.Reset();

    ReplayPawn.Reset();
    ReplayPlayerController.Reset();

    Super::Deinitialize();
}

void UTRWRewindSubsystem::Tick(
    float DeltaTime
)
{
    if (ReplayPhase !=
        ETRWRewindReplayPhase::None)
    {
        UpdateReplay(DeltaTime);
        return;
    }

    if (bRecordingEnabled)
    {
        UpdateRecording(DeltaTime);
    }
}

TStatId UTRWRewindSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(
        UTRWRewindSubsystem,
        STATGROUP_Tickables
    );
}

bool UTRWRewindSubsystem::IsTickable() const
{
    return !IsTemplate();
}

bool UTRWRewindSubsystem::IsTickableWhenPaused() const
{
    return false;
}

bool UTRWRewindSubsystem::StartRecording()
{
    if (ReplayPhase !=
        ETRWRewindReplayPhase::None)
    {
        return false;
    }

    if (bHasFrozenRecording)
    {
        return false;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    const FName CurrentLevelName(
        *UGameplayStatics::GetCurrentLevelName(
            World,
            true
        )
    );

    if (CurrentLevelName.IsNone())
    {
        return false;
    }

    RecordedFrames.Reset();

    SourceLevelName = CurrentLevelName;

    FinalTitleLevelName = NAME_None;

    RecordAccumulator = 0.0f;
    ReplayPhaseElapsed = 0.0f;
    PlaybackElapsed = 0.0f;

    bRecordingEnabled = true;
    bHasFrozenRecording = false;

    CaptureFrame(true);

    if (RecordedFrames.IsEmpty())
    {
        bRecordingEnabled = false;
        SourceLevelName = NAME_None;

        return false;
    }

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind recording started. Level: %s"
        ),
        *SourceLevelName.ToString()
    );

    return true;
}

void UTRWRewindSubsystem::FreezeRecording()
{
    if (!bRecordingEnabled)
    {
        UE_LOG(
            LogTRWRewind,
            Warning,
            TEXT(
                "FreezeRecording was requested while recording was inactive."
            )
        );

        return;
    }

    CaptureFrame(true);

    bRecordingEnabled = false;
    RecordAccumulator = 0.0f;

    if (RecordedFrames.Num() < 2 ||
        SourceLevelName.IsNone())
    {
        UE_LOG(
            LogTRWRewind,
            Warning,
            TEXT(
                "Rewind recording could not be frozen because insufficient data was recorded."
            )
        );

        RecordedFrames.Reset();
        SourceLevelName = NAME_None;
        bHasFrozenRecording = false;

        return;
    }

    bHasFrozenRecording = true;

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind recording frozen. Level: %s, Frames: %d"
        ),
        *SourceLevelName.ToString(),
        RecordedFrames.Num()
    );
}

bool UTRWRewindSubsystem::RequestFinalReplay(
    FName InTitleLevelName,
    USoundBase* InReplaySound,
    float InReplaySoundVolume,
    float InReplaySoundPitch
)
{
    if (!bHasFrozenRecording ||
        RecordedFrames.Num() < 2 ||
        SourceLevelName.IsNone())
    {
        return false;
    }

    FinalTitleLevelName =
        InTitleLevelName.IsNone()
        ? SourceLevelName
        : InTitleLevelName;

    ReplaySound = InReplaySound;

    ReplaySoundVolume =
        FMath::Max(
            0.0f,
            InReplaySoundVolume
        );

    ReplaySoundPitch =
        FMath::Max(
            0.01f,
            InReplaySoundPitch
        );

    ReplayPhase =
        ETRWRewindReplayPhase::PendingWorld;

    ReplayPhaseElapsed = 0.0f;
    PlaybackElapsed = 0.0f;

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Final rewind requested. Source level: %s, Title level: %s"
        ),
        *SourceLevelName.ToString(),
        *FinalTitleLevelName.ToString()
    );

    return true;
}

bool UTRWRewindSubsystem::IsRecording() const
{
    return bRecordingEnabled;
}

bool UTRWRewindSubsystem::HasFrozenRecording() const
{
    return
        bHasFrozenRecording &&
        RecordedFrames.Num() >= 2 &&
        !SourceLevelName.IsNone();
}

FName UTRWRewindSubsystem::GetSourceLevelName() const
{
    return SourceLevelName;
}

void UTRWRewindSubsystem::UpdateRecording(
    float DeltaTime
)
{
    RecordAccumulator += DeltaTime;

    while (RecordAccumulator >= SampleInterval)
    {
        RecordAccumulator -= SampleInterval;

        CaptureFrame(false);
    }
}

void UTRWRewindSubsystem::CaptureFrame(
    bool bForceCapture
)
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            World,
            0
        );

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            PlayerPawn->GetController()
        );

    if (!PlayerController ||
        !PlayerController->IsLocalController())
    {
        return;
    }

    const FName CurrentLevelName(
        *UGameplayStatics::GetCurrentLevelName(
            World,
            true
        )
    );

    if (CurrentLevelName.IsNone() ||
        SourceLevelName.IsNone() ||
        CurrentLevelName != SourceLevelName)
    {
        return;
    }

    FTRWStoredRewindFrame NewFrame;

    NewFrame.Location =
        PlayerPawn->GetActorLocation();

    NewFrame.ActorRotation =
        PlayerPawn->GetActorRotation();

    NewFrame.ControlRotation =
        PlayerController->GetControlRotation();

    if (!bForceCapture &&
        !ShouldStoreFrame(NewFrame))
    {
        return;
    }

    RecordedFrames.Add(NewFrame);
}

bool UTRWRewindSubsystem::ShouldStoreFrame(
    const FTRWStoredRewindFrame& NewFrame
) const
{
    if (RecordedFrames.IsEmpty())
    {
        return true;
    }

    const FTRWStoredRewindFrame& LastFrame =
        RecordedFrames.Last();

    const float LocationChange =
        FVector::Dist(
            LastFrame.Location,
            NewFrame.Location
        );

    if (LocationChange >=
        MinimumLocationChange)
    {
        return true;
    }

    const float ActorRotationChange =
        GetMaximumRotationDelta(
            LastFrame.ActorRotation,
            NewFrame.ActorRotation
        );

    if (ActorRotationChange >=
        MinimumRotationChange)
    {
        return true;
    }

    const float ControlRotationChange =
        GetMaximumRotationDelta(
            LastFrame.ControlRotation,
            NewFrame.ControlRotation
        );

    return
        ControlRotationChange >=
        MinimumRotationChange;
}

void UTRWRewindSubsystem::UpdateReplay(
    float DeltaTime
)
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    const FName CurrentLevelName(
        *UGameplayStatics::GetCurrentLevelName(
            World,
            true
        )
    );

    if (ReplayPhase ==
        ETRWRewindReplayPhase::PendingWorld)
    {
        if (CurrentLevelName != SourceLevelName)
        {
            return;
        }

        PrepareReplay();
        return;
    }

    SuppressReplayUI();

    ReplayPhaseElapsed += DeltaTime;

    switch (ReplayPhase)
    {
        case ETRWRewindReplayPhase::StartDelay:
        {
            if (ReplayPhaseElapsed >=
                ReplayStartDelay)
            {
                BeginReplayFadeIn();
            }

            break;
        }

        case ETRWRewindReplayPhase::FadeIn:
        {
            if (ReplayPhaseElapsed >=
                ReplayFadeInDuration)
            {
                BeginPlayback();
            }

            break;
        }

        case ETRWRewindReplayPhase::Playback:
        {
            UpdatePlayback(DeltaTime);
            break;
        }

        case ETRWRewindReplayPhase::FadeOut:
        {
            if (ReplayPhaseElapsed >=
                ReplayFadeOutDuration)
            {
                BeginReplayBlackHold();
            }

            break;
        }

        case ETRWRewindReplayPhase::BlackHold:
        {
            if (ReplayPhaseElapsed >=
                ReplayBlackHoldDuration)
            {
                FinishReplay();
            }

            break;
        }

        default:
            break;
    }
}

bool UTRWRewindSubsystem::PrepareReplay()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            World,
            0
        );

    APlayerController* PlayerController =
        UGameplayStatics::GetPlayerController(
            World,
            0
        );

    if (!IsValid(PlayerPawn) ||
        !PlayerController ||
        RecordedFrames.Num() < 2)
    {
        return false;
    }

    ReplayPawn = PlayerPawn;

    ReplayPlayerController =
        PlayerController;

    UWidgetLayoutLibrary::RemoveAllWidgets(
        World
    );

    DisableReplayInteractionEffects();

    PlayerController->FlushPressedKeys();

    PlayerController->SetIgnoreMoveInput(true);

    PlayerController->SetIgnoreLookInput(true);

    PlayerController->bShowMouseCursor = false;

    PlayerController->bEnableClickEvents = false;

    PlayerController->bEnableMouseOverEvents = false;

    FInputModeGameOnly InputMode;

    PlayerController->SetInputMode(
        InputMode
    );

    PlayerPawn->SetActorEnableCollision(false);

    if (UPawnMovementComponent* MovementComponent =
        PlayerPawn->GetMovementComponent())
    {
        MovementComponent->
            StopMovementImmediately();

        MovementComponent->
            SetComponentTickEnabled(false);
    }

    const FTRWStoredRewindFrame& LastFrame =
        RecordedFrames.Last();

    PlayerPawn->SetActorLocationAndRotation(
        LastFrame.Location,
        LastFrame.ActorRotation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    PlayerController->SetControlRotation(
        LastFrame.ControlRotation
    );

    if (PlayerController->PlayerCameraManager)
    {
        PlayerController->
            PlayerCameraManager->
            StartCameraFade(
                1.0f,
                1.0f,
                0.0f,
                FLinearColor::Black,
                false,
                true
            );
    }

    ReplayPhase =
        ETRWRewindReplayPhase::StartDelay;

    ReplayPhaseElapsed = 0.0f;
    PlaybackElapsed = 0.0f;

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Replay world prepared. Level: %s"
        ),
        *SourceLevelName.ToString()
    );

    return true;
}

void UTRWRewindSubsystem::BeginReplayFadeIn()
{
    if (!ReplayPlayerController.IsValid())
    {
        FinishReplay();
        return;
    }

    if (ReplayPlayerController->
        PlayerCameraManager)
    {
        ReplayPlayerController->
            PlayerCameraManager->
            StartCameraFade(
                1.0f,
                0.0f,
                ReplayFadeInDuration,
                FLinearColor::Black,
                false,
                false
            );
    }

    ReplayPhase =
        ETRWRewindReplayPhase::FadeIn;

    ReplayPhaseElapsed = 0.0f;
}

void UTRWRewindSubsystem::BeginPlayback()
{
    ReplayPhase =
        ETRWRewindReplayPhase::Playback;

    ReplayPhaseElapsed = 0.0f;
    PlaybackElapsed = 0.0f;

    StartReplaySound();

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind playback started. Frames: %d, Slow: %.2fs at %.2fx, Fast: %.2fs accelerating, Total: %.2fs."
        ),
        RecordedFrames.Num(),
        SlowPlaybackDuration,
        SlowPlaybackSpeed,
        FastPlaybackDuration,
        SlowPlaybackDuration + FastPlaybackDuration
    );
}

void UTRWRewindSubsystem::UpdatePlayback(
    float DeltaTime
)
{
    if (!ReplayPawn.IsValid() ||
        !ReplayPlayerController.IsValid() ||
        RecordedFrames.Num() < 2)
    {
        BeginReplayFadeOut();
        return;
    }

    const float TotalPlaybackDuration =
        SlowPlaybackDuration +
        FastPlaybackDuration;

    PlaybackElapsed =
        FMath::Min(
            PlaybackElapsed + DeltaTime,
            TotalPlaybackDuration
        );

    const int32 LastIndex =
        RecordedFrames.Num() - 1;

    const float SlowPhaseSampleSpeed =
        SlowPlaybackSpeed /
        SampleInterval;

    const float SlowPhaseSampleCount =
        SlowPlaybackDuration *
        SlowPhaseSampleSpeed;

    float SamplePosition = 0.0f;

    if (PlaybackElapsed <=
        SlowPlaybackDuration)
    {
        SamplePosition =
            PlaybackElapsed *
            SlowPhaseSampleSpeed;
    }
    else
    {
        const float RemainingSampleCount =
            FMath::Max(
                0.0f,
                static_cast<float>(LastIndex) -
                SlowPhaseSampleCount
            );

        const float FastPhaseElapsed =
            FMath::Clamp(
                PlaybackElapsed -
                SlowPlaybackDuration,
                0.0f,
                FastPlaybackDuration
            );

        const float FastPhaseInitialSampleSpeed =
            SlowPhaseSampleSpeed;

        const float RequiredAcceleration =
            FMath::Max(
                0.0f,
                2.0f *
                (
                    RemainingSampleCount -
                    FastPhaseInitialSampleSpeed *
                    FastPlaybackDuration
                ) /
                FMath::Square(
                    FastPlaybackDuration
                )
            );

        const float FastPhaseSampleDistance =
            FastPhaseInitialSampleSpeed *
            FastPhaseElapsed +
            0.5f *
            RequiredAcceleration *
            FMath::Square(
                FastPhaseElapsed
            );

        SamplePosition =
            SlowPhaseSampleCount +
            FastPhaseSampleDistance;
    }

    SamplePosition =
        FMath::Clamp(
            SamplePosition,
            0.0f,
            static_cast<float>(LastIndex)
        );

    if (PlaybackElapsed >=
        TotalPlaybackDuration)
    {
        ApplyReplayFrame(
            0,
            0,
            0.0f
        );

        BeginReplayFadeOut();
        return;
    }

    const int32 WholeSamples =
        FMath::FloorToInt(
            SamplePosition
        );

    const float Alpha =
        FMath::Frac(
            SamplePosition
        );

    const int32 NewerIndex =
        FMath::Clamp(
            LastIndex - WholeSamples,
            0,
            LastIndex
        );

    const int32 OlderIndex =
        FMath::Clamp(
            NewerIndex - 1,
            0,
            LastIndex
        );

    ApplyReplayFrame(
        NewerIndex,
        OlderIndex,
        Alpha
    );
}

void UTRWRewindSubsystem::ApplyReplayFrame(
    int32 NewerIndex,
    int32 OlderIndex,
    float Alpha
)
{
    if (!ReplayPawn.IsValid() ||
        !ReplayPlayerController.IsValid() ||
        !RecordedFrames.IsValidIndex(
            NewerIndex
        ) ||
        !RecordedFrames.IsValidIndex(
            OlderIndex
        ))
    {
        return;
    }

    const FTRWStoredRewindFrame& NewerFrame =
        RecordedFrames[NewerIndex];

    const FTRWStoredRewindFrame& OlderFrame =
        RecordedFrames[OlderIndex];

    const FVector RewindLocation =
        FMath::Lerp(
            NewerFrame.Location,
            OlderFrame.Location,
            Alpha
        );

    const FQuat RewindActorRotation =
        FQuat::Slerp(
            NewerFrame.ActorRotation.Quaternion(),
            OlderFrame.ActorRotation.Quaternion(),
            Alpha
        );

    const FQuat RewindControlRotation =
        FQuat::Slerp(
            NewerFrame.ControlRotation.Quaternion(),
            OlderFrame.ControlRotation.Quaternion(),
            Alpha
        );

    ReplayPawn->SetActorLocationAndRotation(
        RewindLocation,
        RewindActorRotation.Rotator(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    ReplayPlayerController->
        SetControlRotation(
            RewindControlRotation.Rotator()
        );
}

void UTRWRewindSubsystem::BeginReplayFadeOut()
{
    if (ReplayPhase ==
        ETRWRewindReplayPhase::FadeOut)
    {
        return;
    }

    StopReplaySound();

    if (ReplayPlayerController.IsValid() &&
        ReplayPlayerController->
        PlayerCameraManager)
    {
        ReplayPlayerController->
            PlayerCameraManager->
            StartCameraFade(
                0.0f,
                1.0f,
                ReplayFadeOutDuration,
                FLinearColor::Black,
                false,
                true
            );
    }

    ReplayPhase =
        ETRWRewindReplayPhase::FadeOut;

    ReplayPhaseElapsed = 0.0f;
}


void UTRWRewindSubsystem::BeginReplayBlackHold()
{
    ReplayPhase =
        ETRWRewindReplayPhase::BlackHold;

    ReplayPhaseElapsed = 0.0f;

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind black hold started. Duration: %.2f"
        ),
        ReplayBlackHoldDuration
    );
}

void UTRWRewindSubsystem::FinishReplay()
{
    UWorld* World = GetWorld();

    const FName LevelToOpen =
        FinalTitleLevelName.IsNone()
        ? SourceLevelName
        : FinalTitleLevelName;

    UGameInstance* GameInstance =
        GetGameInstance();

    if (GameInstance)
    {
        UTRWProgressSubsystem* ProgressSubsystem =
            GameInstance->GetSubsystem<
                UTRWProgressSubsystem
            >();

        if (ProgressSubsystem)
        {
            ProgressSubsystem->ResetProgress();
        }
    }

    ResetRecordingState();

    if (!World ||
        LevelToOpen.IsNone())
    {
        return;
    }

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind finished. Opening title level: %s"
        ),
        *LevelToOpen.ToString()
    );

    UGameplayStatics::OpenLevel(
        World,
        LevelToOpen
    );
}

void UTRWRewindSubsystem::SuppressReplayUI()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    UWidgetLayoutLibrary::RemoveAllWidgets(
        World
    );
}


void UTRWRewindSubsystem::DisableReplayInteractionEffects()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            World,
            0
        );

    if (IsValid(PlayerPawn))
    {
        TArray<UTRWPickupComponent*>
            PickupComponents;

        PlayerPawn->GetComponents<
            UTRWPickupComponent
        >(
            PickupComponents
        );

        for (
            UTRWPickupComponent* PickupComponent :
            PickupComponents
        )
        {
            if (!IsValid(PickupComponent))
            {
                continue;
            }

            PickupComponent->
                SetComponentTickEnabled(
                    false
                );
        }
    }

    for (
        TActorIterator<AActor> ActorIterator(
            World
        );
        ActorIterator;
        ++ActorIterator
    )
    {
        AActor* Actor = *ActorIterator;

        if (!IsValid(Actor))
        {
            continue;
        }

        const bool bPickupActor =
            IsValid(Actor->FindComponentByClass<UTRWPickupDisplayComponent>());

        const bool bInteractableActor =
            IsValid(
                Actor->FindComponentByClass<
                    UTRWInteractableComponent
                >()
            );

        if (!bPickupActor &&
            !bInteractableActor)
        {
            continue;
        }

        TArray<UPrimitiveComponent*>
            PrimitiveComponents;

        Actor->GetComponents<
            UPrimitiveComponent
        >(
            PrimitiveComponents
        );

        for (
            UPrimitiveComponent* PrimitiveComponent :
            PrimitiveComponents
        )
        {
            if (!IsValid(PrimitiveComponent))
            {
                continue;
            }

            PrimitiveComponent->
                SetRenderCustomDepth(
                    false
                );
        }
    }
}

void UTRWRewindSubsystem::StartReplaySound()
{
    StopReplaySound();

    UWorld* World = GetWorld();

    if (!World ||
        !ReplaySound)
    {
        return;
    }

    ActiveReplayAudioComponent =
        UGameplayStatics::SpawnSound2D(
            World,
            ReplaySound,
            ReplaySoundVolume,
            ReplaySoundPitch,
            0.0f,
            nullptr,
            false,
            true
        );
}

void UTRWRewindSubsystem::StopReplaySound()
{
    if (ActiveReplayAudioComponent.IsValid())
    {
        ActiveReplayAudioComponent->Stop();
    }

    ActiveReplayAudioComponent.Reset();
}

void UTRWRewindSubsystem::ResetRecordingState()
{
    StopReplaySound();

    ReplaySound = nullptr;

    ReplaySoundVolume = 1.0f;

    ReplaySoundPitch = 1.0f;

    RecordedFrames.Reset();

    ReplayPawn.Reset();

    ReplayPlayerController.Reset();

    SourceLevelName = NAME_None;

    FinalTitleLevelName = NAME_None;

    RecordAccumulator = 0.0f;

    ReplayPhaseElapsed = 0.0f;

    PlaybackElapsed = 0.0f;

    bRecordingEnabled = false;

    bHasFrozenRecording = false;

    ReplayPhase =
        ETRWRewindReplayPhase::None;
}
