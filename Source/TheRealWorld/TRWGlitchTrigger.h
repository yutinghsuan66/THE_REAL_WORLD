#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWGlitchTrigger.generated.h"
class USoundBase;
class APostProcessVolume;
class APawn;
class UBoxComponent;

UCLASS()
class THEREALWORLD_API ATRWGlitchTrigger
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWGlitchTrigger();

protected:
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch"
    )
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Glitch"
    )
    TObjectPtr<APostProcessVolume>
        GlitchPostProcessVolume;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch",
        meta = (
            ClampMin = "1",
            ClampMax = "3",
            UIMin = "1",
            UIMax = "3"
        )
    )
    int32 TriggerDay = 1;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float EffectDuration = 0.5f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch|Audio"
    )
    TObjectPtr<USoundBase> GlitchSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch|Audio",
        meta = (ClampMin = "0.0")
    )
    float GlitchSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch|Audio",
        meta = (ClampMin = "0.01")
    )
    float GlitchSoundPitch = 1.0f;

private:
    bool IsPlayerInsideTrigger(
        const APawn* PlayerPawn
    ) const;

    bool CanTriggerOnCurrentDay() const;

    void StartGlitch();

    void EndGlitch();

    bool bHasTriggered = false;

    bool bOriginalUnbound = false;

    float OriginalBlendWeight = 0.0f;

    FTimerHandle GlitchTimerHandle;
};
