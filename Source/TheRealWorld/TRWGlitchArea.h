#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWGlitchArea.generated.h"
class USoundBase;
class UBoxComponent;
class UMaterialInterface;
class UPostProcessComponent;

UCLASS()
class THEREALWORLD_API ATRWGlitchArea
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWGlitchArea();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch"
    )
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch"
    )
    TObjectPtr<UPostProcessComponent>
        GlitchPostProcess;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch"
    )
    TObjectPtr<UMaterialInterface>
        GlitchMaterial;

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
            ClampMin = "1",
            UIMin = "1"
        )
    )
    int32 FlashCount = 4;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch",
        meta = (
            ClampMin = "0.01",
            UIMin = "0.01"
        )
    )
    float OnDuration = 0.08f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Glitch",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float OffDuration = 0.05f;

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
    void CheckPlayerPosition();

    bool IsPlayerInsideArea() const;

    bool IsCorrectDay() const;

    void StartFlashSequence();

    void TurnGlitchOn();

    void TurnGlitchOff();

    void FinishFlashSequence();

    bool bHasTriggered = false;

    int32 CompletedFlashCount = 0;

    FTimerHandle CheckTimerHandle;

    FTimerHandle FlashTimerHandle;
};
