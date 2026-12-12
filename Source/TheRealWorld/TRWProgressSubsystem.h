#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TRWProgressSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FTRWProgressTagAdded,
    FGameplayTag,
    AddedTag
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FTRWDayChanged,
    int32,
    CurrentDay
);

UCLASS()
class THEREALWORLD_API UTRWProgressSubsystem
    : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    bool IsDayTransitionActive() const { return bDayTransitionActive; }
    void SetDayTransitionActive(bool bActive) { bDayTransitionActive = bActive; }

    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    virtual void Deinitialize() override;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Progress"
    )
    bool AddProgressTag(
        FGameplayTag ProgressTag
    );

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Progress"
    )
    bool HasProgressTag(
        FGameplayTag ProgressTag
    ) const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Progress"
    )
    bool HasAllProgressTags(
        const FGameplayTagContainer& RequiredTags
    ) const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Progress"
    )
    bool HasAnyProgressTags(
        const FGameplayTagContainer& CheckedTags
    ) const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Progress"
    )
    FGameplayTagContainer GetProgressTags() const;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Progress"
    )
    void PrintProgressTags() const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Progress"
    )
    int32 GetCurrentDay() const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Observation"
    )
    FString GetFormattedCurrentDay() const;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Progress"
    )
    bool AdvanceDay();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Observation"
    )
    void StartRunTimer();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Observation"
    )
    void ResetRunTimer();

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Observation"
    )
    bool IsRunTimerStarted() const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Observation"
    )
    float GetElapsedTimeSeconds() const;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Observation"
    )
    FString GetFormattedElapsedTime() const;

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Progress"
    )
    void ResetProgress();

    UPROPERTY(
        BlueprintAssignable,
        Category = "TRW|Progress"
    )
    FTRWProgressTagAdded OnProgressTagAdded;

    UPROPERTY(
        BlueprintAssignable,
        Category = "TRW|Progress"
    )
    FTRWDayChanged OnDayChanged;

private:
    bool bDayTransitionActive = false;

    UPROPERTY()
    FGameplayTagContainer ProgressTags;

    UPROPERTY()
    int32 CurrentDay = 1;

    double RunStartTimeSeconds = 0.0;

    bool bRunTimerStarted = false;
};
