#include "TRWRouteRecorderActor.h"

#include "TRWProgressSubsystem.h"
#include "TRWRouteHistorySubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRouteRecorder,
    Log,
    All
);

ATRWRouteRecorderActor::ATRWRouteRecorderActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ATRWRouteRecorderActor::BeginPlay()
{
    Super::BeginPlay();

    const float SafeSampleInterval =
        FMath::Max(
            SampleInterval,
            0.02f
        );

    GetWorldTimerManager().SetTimer(
        SampleTimerHandle,
        this,
        &ATRWRouteRecorderActor::RecordPlayerLocation,
        SafeSampleInterval,
        true,
        SafeSampleInterval
    );

    UE_LOG(
        LogTRWRouteRecorder,
        Display,
        TEXT(
            "Route recorder initialized. "
            "Sample interval: %.2f, Minimum distance: %.2f"
        ),
        SafeSampleInterval,
        MinimumDistanceBetweenPoints
    );
}

void ATRWRouteRecorderActor::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    GetWorldTimerManager().ClearTimer(
        SampleTimerHandle
    );

    CachedPlayerPawn.Reset();

    Super::EndPlay(EndPlayReason);
}

void ATRWRouteRecorderActor::RecordPlayerLocation()
{
    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return;
    }

    UTRWProgressSubsystem* ProgressSubsystem =
        GameInstance->GetSubsystem<
            UTRWProgressSubsystem
        >();

    UTRWRouteHistorySubsystem* RouteHistorySubsystem =
        GameInstance->GetSubsystem<
            UTRWRouteHistorySubsystem
        >();

    if (!ProgressSubsystem ||
        !RouteHistorySubsystem)
    {
        return;
    }

    const bool bRunActive =
        ProgressSubsystem->IsRunTimerStarted();

    if (!bRunActive)
    {
        bWasRunActive = false;
        LastRecordedDay = INDEX_NONE;
        bHasRecordedLocation = false;
        return;
    }

    if (!bWasRunActive)
    {
        RouteHistorySubsystem->ResetRouteHistory();

        bWasRunActive = true;
        LastRecordedDay = INDEX_NONE;
        bHasRecordedLocation = false;

        UE_LOG(
            LogTRWRouteRecorder,
            Display,
            TEXT(
                "New run detected. "
                "Route history was cleared."
            )
        );
    }

    const int32 CurrentDay =
        ProgressSubsystem->GetCurrentDay();

    if (CurrentDay < 1 ||
        CurrentDay > 3)
    {
        return;
    }

    APawn* PlayerPawn =
        GetPlayerPawn();

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    const FVector CurrentLocation =
        PlayerPawn->GetActorLocation();

    if (CurrentDay != LastRecordedDay)
    {
        LastRecordedDay = CurrentDay;
        bHasRecordedLocation = false;

        UE_LOG(
            LogTRWRouteRecorder,
            Display,
            TEXT(
                "Route recording switched to day %d."
            ),
            CurrentDay
        );
    }

    if (bHasRecordedLocation)
    {
        const float MinimumDistance =
            FMath::Max(
                MinimumDistanceBetweenPoints,
                1.0f
            );

        const float DistanceSquared =
            FVector::DistSquared2D(
                LastRecordedLocation,
                CurrentLocation
            );

        if (DistanceSquared <
            FMath::Square(MinimumDistance))
        {
            return;
        }
    }

    RouteHistorySubsystem->AddRoutePoint(
        CurrentDay,
        CurrentLocation
    );

    LastRecordedLocation =
        CurrentLocation;

    bHasRecordedLocation = true;
}

APawn* ATRWRouteRecorderActor::GetPlayerPawn()
{
    if (CachedPlayerPawn.IsValid())
    {
        return CachedPlayerPawn.Get();
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            this,
            0
        );

    if (IsValid(PlayerPawn))
    {
        CachedPlayerPawn =
            PlayerPawn;
    }

    return PlayerPawn;
}
