#include "TRWRewindComponent.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRewind,
    Log,
    All
);

UTRWRewindComponent::UTRWRewindComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UTRWRewindComponent::BeginPlay()
{
    Super::BeginPlay();

    ClearHistory();
}

void UTRWRewindComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    if (bIsRewinding)
    {
        UpdateRewind(DeltaTime);
        return;
    }

    if (!bRecordingEnabled)
    {
        return;
    }

    const float SafeSampleInterval =
        FMath::Max(
            0.01f,
            SampleInterval
        );

    RecordAccumulator += DeltaTime;

    while (RecordAccumulator >=
        SafeSampleInterval)
    {
        RecordAccumulator -=
            SafeSampleInterval;

        RecordFrame();
    }
}

bool UTRWRewindComponent::StartRewind(
    APawn* PlayerPawn,
    APlayerController* PlayerController,
    const FSimpleDelegate& FinishedCallback
)
{
    if (bIsRewinding)
    {
        return false;
    }

    if (!IsValid(PlayerPawn) ||
        !PlayerController)
    {
        return false;
    }

    if (RecordedFrames.Num() < 2)
    {
        return false;
    }

    FreezeRecording();

    ActivePawn = PlayerPawn;

    ActivePlayerController =
        PlayerController;

    RewindFinishedCallback =
        FinishedCallback;

    RewindElapsed = 0.0f;

    bIsRewinding = true;

    if (UPawnMovementComponent* MovementComponent =
        PlayerPawn->GetMovementComponent())
    {
        MovementComponent->
            StopMovementImmediately();
    }

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT(
            "Rewind started. Frames: %d"
        ),
        RecordedFrames.Num()
    );

    return true;
}

void UTRWRewindComponent::FreezeRecording()
{
    if (!bIsRewinding &&
        bRecordingEnabled)
    {
        RecordFrame();
    }

    bRecordingEnabled = false;

    RecordAccumulator = 0.0f;
}

void UTRWRewindComponent::ResumeRecording()
{
    if (bIsRewinding)
    {
        return;
    }

    bRecordingEnabled = true;

    RecordAccumulator = 0.0f;

    RecordFrame();
}

void UTRWRewindComponent::ClearHistory()
{
    RecordedFrames.Reset();

    RecordAccumulator = 0.0f;

    if (bRecordingEnabled &&
        !bIsRewinding)
    {
        RecordFrame();
    }
}

bool UTRWRewindComponent::IsRewinding() const
{
    return bIsRewinding;
}

void UTRWRewindComponent::RecordFrame()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            this,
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

    FTRWRewindFrame NewFrame;

    NewFrame.Location =
        PlayerPawn->GetActorLocation();

    NewFrame.ActorRotation =
        PlayerPawn->GetActorRotation();

    NewFrame.ControlRotation =
        PlayerController
        ? PlayerController->GetControlRotation()
        : NewFrame.ActorRotation;

    RecordedFrames.Add(NewFrame);

    const float SafeDuration =
        FMath::Max(
            1.0f,
            RecordDuration
        );

    const float SafeSampleInterval =
        FMath::Max(
            0.01f,
            SampleInterval
        );

    const int32 MaxFrameCount =
        FMath::Max(
            2,
            FMath::CeilToInt(
                SafeDuration /
                SafeSampleInterval
            ) + 1
        );

    const int32 ExcessFrameCount =
        RecordedFrames.Num() -
        MaxFrameCount;

    if (ExcessFrameCount > 0)
    {
        RecordedFrames.RemoveAt(
            0,
            ExcessFrameCount,
            false
        );
    }
}

void UTRWRewindComponent::UpdateRewind(
    float DeltaTime
)
{
    if (!ActivePawn.IsValid() ||
        !ActivePlayerController.IsValid() ||
        RecordedFrames.Num() < 2)
    {
        FinishRewind();
        return;
    }

    const float SafeSampleInterval =
        FMath::Max(
            0.01f,
            SampleInterval
        );

    const float SafePlaybackSpeed =
        FMath::Max(
            0.1f,
            PlaybackSpeed
        );

    RewindElapsed +=
        DeltaTime *
        SafePlaybackSpeed;

    const float SamplePosition =
        RewindElapsed /
        SafeSampleInterval;

    const int32 LastIndex =
        RecordedFrames.Num() - 1;

    if (SamplePosition >=
        static_cast<float>(LastIndex))
    {
        ApplyFrame(
            0,
            0,
            0.0f
        );

        FinishRewind();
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

    ApplyFrame(
        NewerIndex,
        OlderIndex,
        Alpha
    );
}

void UTRWRewindComponent::ApplyFrame(
    int32 NewerIndex,
    int32 OlderIndex,
    float Alpha
)
{
    if (!ActivePawn.IsValid() ||
        !ActivePlayerController.IsValid() ||
        !RecordedFrames.IsValidIndex(
            NewerIndex
        ) ||
        !RecordedFrames.IsValidIndex(
            OlderIndex
        ))
    {
        return;
    }

    const FTRWRewindFrame& NewerFrame =
        RecordedFrames[NewerIndex];

    const FTRWRewindFrame& OlderFrame =
        RecordedFrames[OlderIndex];

    const FVector RewindLocation =
        FMath::Lerp(
            NewerFrame.Location,
            OlderFrame.Location,
            Alpha
        );

    const FQuat RewindActorQuat =
        FQuat::Slerp(
            NewerFrame.ActorRotation.Quaternion(),
            OlderFrame.ActorRotation.Quaternion(),
            Alpha
        );

    const FQuat RewindControlQuat =
        FQuat::Slerp(
            NewerFrame.ControlRotation.Quaternion(),
            OlderFrame.ControlRotation.Quaternion(),
            Alpha
        );

    ActivePawn->SetActorLocationAndRotation(
        RewindLocation,
        RewindActorQuat.Rotator(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    ActivePlayerController->
        SetControlRotation(
            RewindControlQuat.Rotator()
        );
}

void UTRWRewindComponent::FinishRewind()
{
    if (!bIsRewinding)
    {
        return;
    }

    bIsRewinding = false;

    ActivePawn.Reset();

    ActivePlayerController.Reset();

    UE_LOG(
        LogTRWRewind,
        Display,
        TEXT("Rewind finished.")
    );

    FSimpleDelegate FinishedCallback =
        RewindFinishedCallback;

    RewindFinishedCallback.Unbind();

    FinishedCallback.ExecuteIfBound();
}
