#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "TRWRouteRecorderActor.generated.h"

class APawn;

UCLASS()
class THEREALWORLD_API ATRWRouteRecorderActor
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWRouteRecorderActor();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Recording",
        meta = (
            ClampMin = "0.02",
            UIMin = "0.05"
        )
    )
    float SampleInterval = 0.1f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Recording",
        meta = (
            ClampMin = "1.0",
            UIMin = "1.0"
        )
    )
    float MinimumDistanceBetweenPoints = 40.0f;

private:
    void RecordPlayerLocation();

    APawn* GetPlayerPawn();

    FTimerHandle SampleTimerHandle;

    TWeakObjectPtr<APawn> CachedPlayerPawn;

    FVector LastRecordedLocation =
        FVector::ZeroVector;

    int32 LastRecordedDay = INDEX_NONE;

    bool bHasRecordedLocation = false;

    bool bWasRunActive = false;
};
