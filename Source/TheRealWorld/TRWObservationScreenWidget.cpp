#include "TRWObservationScreenWidget.h"

#include "TRWLocalizationSubsystem.h"
#include "TRWProgressSubsystem.h"

#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"

void UTRWObservationScreenWidget::NativeConstruct()
{
    Super::NativeConstruct();

    UpdateElapsedTime = 0.0f;

    UGameInstance* GameInstance =
        GetGameInstance();

    if (GameInstance)
    {
        ProgressSubsystem =
            GameInstance->GetSubsystem<
                UTRWProgressSubsystem
            >();

        LocalizationSubsystem =
            GameInstance->GetSubsystem<
                UTRWLocalizationSubsystem
            >();
    }

    RefreshLocalizedText();
    RefreshDisplay();
}

void UTRWObservationScreenWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(
        MyGeometry,
        InDeltaTime
    );

    UpdateElapsedTime += InDeltaTime;

    const float SafeUpdateInterval =
        FMath::Max(
            UpdateInterval,
            0.1f
        );

    if (UpdateElapsedTime < SafeUpdateInterval)
    {
        return;
    }

    UpdateElapsedTime =
        FMath::Fmod(
            UpdateElapsedTime,
            SafeUpdateInterval
        );

    if (!ProgressSubsystem)
    {
        UGameInstance* GameInstance =
            GetGameInstance();

        if (GameInstance)
        {
            ProgressSubsystem =
                GameInstance->GetSubsystem<
                    UTRWProgressSubsystem
                >();
        }
    }

    RefreshDisplay();
}

void UTRWObservationScreenWidget::RefreshLocalizedText()
{
    if (!LocalizationSubsystem)
    {
        UGameInstance* GameInstance =
            GetGameInstance();

        if (GameInstance)
        {
            LocalizationSubsystem =
                GameInstance->GetSubsystem<
                    UTRWLocalizationSubsystem
                >();
        }
    }

    if (!LocalizationSubsystem)
    {
        return;
    }

    if (SubjectUnderObservationText)
    {
        SubjectUnderObservationText->SetText(
            LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("UI.002"))
            )
        );
    }

    if (TemporalSpanText)
    {
        TemporalSpanText->SetText(
            LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("UI.003"))
            )
        );
    }

    if (ElapsedTimeText)
    {
        ElapsedTimeText->SetText(
            LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("UI.004"))
            )
        );
    }
}

void UTRWObservationScreenWidget::RefreshDisplay()
{
    if (!ProgressSubsystem)
    {
        return;
    }

    if (TemporalSpanValue)
    {
        TemporalSpanValue->SetText(
            FText::FromString(
                ProgressSubsystem->
                    GetFormattedCurrentDay()
            )
        );
    }

    if (ElapsedTimeValue)
    {
        ElapsedTimeValue->SetText(
            FText::FromString(
                ProgressSubsystem->
                    GetFormattedElapsedTime()
            )
        );
    }
}
