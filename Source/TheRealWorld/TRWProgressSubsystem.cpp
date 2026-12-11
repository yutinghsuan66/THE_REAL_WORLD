#include "TRWProgressSubsystem.h"

#include "HAL/PlatformTime.h"
#include "Subsystems/SubsystemCollection.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWProgress,
    Log,
    All
);

void UTRWProgressSubsystem::Initialize(
    FSubsystemCollectionBase& Collection
)
{
    Super::Initialize(Collection);

    ProgressTags.Reset();
    CurrentDay = 1;
    RunStartTimeSeconds = 0.0;
    bRunTimerStarted = false;

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Progress subsystem initialized. Current day: %d"),
        CurrentDay
    );
}

void UTRWProgressSubsystem::Deinitialize()
{
    ProgressTags.Reset();
    CurrentDay = 1;
    RunStartTimeSeconds = 0.0;
    bRunTimerStarted = false;

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Progress subsystem deinitialized.")
    );

    Super::Deinitialize();
}

bool UTRWProgressSubsystem::AddProgressTag(
    FGameplayTag ProgressTag
)
{
    if (!ProgressTag.IsValid())
    {
        UE_LOG(
            LogTRWProgress,
            Warning,
            TEXT("Failed to add an invalid progress tag.")
        );

        return false;
    }

    if (ProgressTags.HasTagExact(ProgressTag))
    {
        UE_LOG(
            LogTRWProgress,
            Verbose,
            TEXT("Progress tag already exists: %s"),
            *ProgressTag.ToString()
        );

        return false;
    }

    ProgressTags.AddTag(ProgressTag);

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Added progress tag: %s"),
        *ProgressTag.ToString()
    );

    OnProgressTagAdded.Broadcast(ProgressTag);

    return true;
}

bool UTRWProgressSubsystem::HasProgressTag(
    FGameplayTag ProgressTag
) const
{
    if (!ProgressTag.IsValid())
    {
        return false;
    }

    return ProgressTags.HasTag(ProgressTag);
}

bool UTRWProgressSubsystem::HasAllProgressTags(
    const FGameplayTagContainer& RequiredTags
) const
{
    if (RequiredTags.IsEmpty())
    {
        return true;
    }

    return ProgressTags.HasAll(RequiredTags);
}

bool UTRWProgressSubsystem::HasAnyProgressTags(
    const FGameplayTagContainer& CheckedTags
) const
{
    if (CheckedTags.IsEmpty())
    {
        return false;
    }

    return ProgressTags.HasAny(CheckedTags);
}

FGameplayTagContainer
UTRWProgressSubsystem::GetProgressTags() const
{
    return ProgressTags;
}

void UTRWProgressSubsystem::PrintProgressTags() const
{
    TArray<FGameplayTag> TagArray;

    ProgressTags.GetGameplayTagArray(TagArray);

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Progress tag count: %d"),
        TagArray.Num()
    );

    if (TagArray.IsEmpty())
    {
        UE_LOG(
            LogTRWProgress,
            Display,
            TEXT("No progress tags have been recorded.")
        );

        return;
    }

    for (const FGameplayTag& ProgressTag : TagArray)
    {
        UE_LOG(
            LogTRWProgress,
            Display,
            TEXT("Recorded progress tag: %s"),
            *ProgressTag.ToString()
        );
    }
}

int32 UTRWProgressSubsystem::GetCurrentDay() const
{
    return CurrentDay;
}

FString UTRWProgressSubsystem::GetFormattedCurrentDay() const
{
    if (CurrentDay == 1)
    {
        return FString::Printf(
            TEXT("%d DAY"),
            CurrentDay
        );
    }

    return FString::Printf(
        TEXT("%d DAYS"),
        CurrentDay
    );
}

bool UTRWProgressSubsystem::AdvanceDay()
{
    constexpr int32 LastDay = 3;

    if (CurrentDay >= LastDay)
    {
        UE_LOG(
            LogTRWProgress,
            Verbose,
            TEXT("Cannot advance beyond the last day. Current day: %d"),
            CurrentDay
        );

        return false;
    }

    ++CurrentDay;

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Advanced to day: %d"),
        CurrentDay
    );

    OnDayChanged.Broadcast(CurrentDay);

    return true;
}

void UTRWProgressSubsystem::StartRunTimer()
{
    if (bRunTimerStarted)
    {
        UE_LOG(
            LogTRWProgress,
            Verbose,
            TEXT("Run timer is already active.")
        );

        return;
    }

    RunStartTimeSeconds =
        FPlatformTime::Seconds();

    bRunTimerStarted = true;

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Run timer started.")
    );
}

void UTRWProgressSubsystem::ResetRunTimer()
{
    RunStartTimeSeconds = 0.0;
    bRunTimerStarted = false;

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Run timer was reset.")
    );
}

bool UTRWProgressSubsystem::IsRunTimerStarted() const
{
    return bRunTimerStarted;
}

float UTRWProgressSubsystem::GetElapsedTimeSeconds() const
{
    if (!bRunTimerStarted)
    {
        return 0.0f;
    }

    const double CurrentTimeSeconds =
        FPlatformTime::Seconds();

    const double ElapsedTimeSeconds =
        FMath::Max(
            0.0,
            CurrentTimeSeconds - RunStartTimeSeconds
        );

    return static_cast<float>(
        ElapsedTimeSeconds
        );
}

FString UTRWProgressSubsystem::GetFormattedElapsedTime() const
{
    const int32 TotalSeconds =
        FMath::Max(
            0,
            FMath::FloorToInt(
                GetElapsedTimeSeconds()
            )
        );

    const int32 Hours =
        TotalSeconds / 3600;

    const int32 Minutes =
        (TotalSeconds % 3600) / 60;

    const int32 Seconds =
        TotalSeconds % 60;

    return FString::Printf(
        TEXT("%02d:%02d:%02d"),
        Hours,
        Minutes,
        Seconds
    );
}

void UTRWProgressSubsystem::ResetProgress()
{
    const bool bDayChanged =
        CurrentDay != 1;

    ProgressTags.Reset();
    CurrentDay = 1;
    ResetRunTimer();

    UE_LOG(
        LogTRWProgress,
        Display,
        TEXT("Progress was reset. Current day: %d"),
        CurrentDay
    );

    if (bDayChanged)
    {
        OnDayChanged.Broadcast(CurrentDay);
    }
}