#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TRWRouteHistorySubsystem.generated.h"

UCLASS()
class THEREALWORLD_API UTRWRouteHistorySubsystem
    : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    virtual void Deinitialize() override;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Route"
    )
    void AddRoutePoint(
        int32 Day,
        const FVector& WorldLocation
    );

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Route"
    )
    TArray<FVector> GetRouteForDay(
        int32 Day
    ) const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Route"
    )
    int32 GetRoutePointCount(
        int32 Day
    ) const;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Route"
    )
    void ResetRouteHistory();

private:
    UPROPERTY()
    TArray<FVector> Day1Route;

    UPROPERTY()
    TArray<FVector> Day2Route;

    UPROPERTY()
    TArray<FVector> Day3Route;

    TArray<FVector>* GetMutableRouteArray(
        int32 Day
    );

    const TArray<FVector>* GetRouteArray(
        int32 Day
    ) const;
};
