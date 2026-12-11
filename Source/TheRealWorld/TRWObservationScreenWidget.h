#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TRWObservationScreenWidget.generated.h"

class UTextBlock;
class UTRWLocalizationSubsystem;
class UTRWProgressSubsystem;

UCLASS()
class THEREALWORLD_API UTRWObservationScreenWidget
    : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> SubjectUnderObservationText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TemporalSpanText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> ElapsedTimeText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TemporalSpanValue;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> ElapsedTimeValue;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Observation",
        meta = (ClampMin = "0.1")
    )
    float UpdateInterval = 1.0f;

private:
    void RefreshLocalizedText();

    void RefreshDisplay();

    UPROPERTY()
    TObjectPtr<UTRWLocalizationSubsystem>
        LocalizationSubsystem;

    UPROPERTY()
    TObjectPtr<UTRWProgressSubsystem>
        ProgressSubsystem;

    float UpdateElapsedTime = 0.0f;
};
