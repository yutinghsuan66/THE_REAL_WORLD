#include "TRWRouteHistorySubsystem.h"

#include "Subsystems/SubsystemCollection.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRouteHistory,
    Log,
    All
);

void UTRWRouteHistorySubsystem::Initialize(
    FSubsystemCollectionBase& Collection
)
{
    Super::Initialize(Collection);

    ResetRouteHistory();

    UE_LOG(
        LogTRWRouteHistory,
        Display,
        TEXT("Route history subsystem initialized.")
    );
}

void UTRWRouteHistorySubsystem::Deinitialize()
{
    ResetRouteHistory();

    UE_LOG(
        LogTRWRouteHistory,
        Display,
        TEXT("Route history subsystem deinitialized.")
    );

    Super::Deinitialize();
}

void UTRWRouteHistorySubsystem::AddRoutePoint(
    int32 Day,
    const FVector& WorldLocation
)
{
    TArray<FVector>* RouteArray =
        GetMutableRouteArray(Day);

    if (!RouteArray)
    {
        UE_LOG(
            LogTRWRouteHistory,
            Warning,
            TEXT("Failed to add route point. Invalid day: %d"),
            Day
        );

        return;
    }

    RouteArray->Add(WorldLocation);
}

TArray<FVector>
UTRWRouteHistorySubsystem::GetRouteForDay(
    int32 Day
) const
{
    const TArray<FVector>* RouteArray =
        GetRouteArray(Day);

    if (!RouteArray)
    {
        return TArray<FVector>();
    }

    return *RouteArray;
}

int32
UTRWRouteHistorySubsystem::GetRoutePointCount(
    int32 Day
) const
{
    const TArray<FVector>* RouteArray =
        GetRouteArray(Day);

    if (!RouteArray)
    {
        return 0;
    }

    return RouteArray->Num();
}

void UTRWRouteHistorySubsystem::ResetRouteHistory()
{
    Day1Route.Reset();
    Day2Route.Reset();
    Day3Route.Reset();

    UE_LOG(
        LogTRWRouteHistory,
        Display,
        TEXT("Route history was reset.")
    );
}

TArray<FVector>*
UTRWRouteHistorySubsystem::GetMutableRouteArray(
    int32 Day
)
{
    switch (Day)
    {
    case 1:
        return &Day1Route;

    case 2:
        return &Day2Route;

    case 3:
        return &Day3Route;

    default:
        return nullptr;
    }
}

const TArray<FVector>*
UTRWRouteHistorySubsystem::GetRouteArray(
    int32 Day
) const
{
    switch (Day)
    {
    case 1:
        return &Day1Route;

    case 2:
        return &Day2Route;

    case 3:
        return &Day3Route;

    default:
        return nullptr;
    }
}
