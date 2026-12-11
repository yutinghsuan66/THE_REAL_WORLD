#include "TRWTitleMenuWidget.h"
#include "TRWTitlePlayerController.h"

#include "TRWProgressSubsystem.h"
#include "TRWLocalizationSubsystem.h"

#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Types/SlateEnums.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWTitleMenu,
    Log,
    All
);

void UTRWTitleMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bIsStarting = false;
    FadeElapsedTime = 0.0f;
    bTitleIntroFinished = false;
    TitleIntroElapsedTime = 0.0f;
    TitleFlickerElapsedTime = 0.0f;
    bLoggedMissingTitleFlickerImage = false;
    bLoggedResolvedTitleFlickerImage = false;
    SetRenderOpacity(1.0f);

    if (TitleDropImage)
    {
        TitleDropFinalTranslation =
            TitleDropImage->GetRenderTransform().Translation;

        TitleDropStartTranslation =
            TitleDropFinalTranslation +
            FVector2D(0.0f, -TitleDropDistance);

        TitleDropImage->SetRenderTranslation(
            TitleDropStartTranslation
        );
    }
    else
    {
        TitleIntroElapsedTime = TitleDropDuration;
    }

    if (UImage* FlickerImage = ResolveTitleFlickerImage())
    {
        FlickerImage->SetRenderOpacity(0.0f);
    }

    if (StartButton)
    {
        StartButton->OnClicked.AddUniqueDynamic(
            this,
            &UTRWTitleMenuWidget::HandleStartClicked
        );
    }

    if (LanguageLeftButton)
    {
        LanguageLeftButton->OnClicked.AddUniqueDynamic(
            this,
            &UTRWTitleMenuWidget::HandleLanguageLeftClicked
        );
    }

    if (LanguageRightButton)
    {
        LanguageRightButton->OnClicked.AddUniqueDynamic(
            this,
            &UTRWTitleMenuWidget::HandleLanguageRightClicked
        );
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.AddUniqueDynamic(
            this,
            &UTRWTitleMenuWidget::HandleQuitClicked
        );
    }

    CurrentLanguageIndex =
        GetCurrentLanguageIndex();

    if (TitleSettingsButton)
    {
        TitleSettingsButton->OnClicked.AddUniqueDynamic(
            this, &UTRWTitleMenuWidget::HandleSettingsClicked);
    }
    RefreshLanguageText();
    RefreshLocalizedMenuText();
    CaptureButtonStyles();
}

UWidget* UTRWTitleMenuWidget::GetPreferredFocusWidget() const
{
    return StartButton.Get();
}

void UTRWTitleMenuWidget::HandleSettingsClicked()
{
    if (!bIsStarting)
    {
        if (ATRWTitlePlayerController* Controller =
            Cast<ATRWTitlePlayerController>(GetOwningPlayer()))
        {
            Controller->OpenTitleSettings();
        }
    }
}

void UTRWTitleMenuWidget::FocusSettingsButton()
{
    if (TitleSettingsButton && GetOwningPlayer())
    {
        TitleSettingsButton->SetUserFocus(GetOwningPlayer());
        TitleSettingsButton->SetKeyboardFocus();
        UpdateGamepadFocusVisuals();
    }
}

void UTRWTitleMenuWidget::FocusDefaultButton()
{
    if (!StartButton)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        return;
    }

    StartButton->SetUserFocus(
        PlayerController
    );

    StartButton->SetKeyboardFocus();

    UpdateGamepadFocusVisuals();

    UE_LOG(
        LogTRWTitleMenu,
        Display,
        TEXT(
            "Default title focus assigned to: %s"
        ),
        *StartButton->GetName()
    );
}

void UTRWTitleMenuWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(
        MyGeometry,
        InDeltaTime
    );

    UpdateTitleIntro(
        InDeltaTime
    );

    if (bTitleIntroFinished)
    {
        UpdateTitleFlicker(
            InDeltaTime
        );
    }

    UpdateGamepadFocusVisuals();

    if (!bIsStarting)
    {
        return;
    }

    FadeElapsedTime += InDeltaTime;

    const float SafeDuration =
        FMath::Max(
            FadeOutDuration,
            KINDA_SMALL_NUMBER
        );

    const float FadeAlpha =
        FMath::Clamp(
            FadeElapsedTime / SafeDuration,
            0.0f,
            1.0f
        );

    SetRenderOpacity(
        1.0f - FadeAlpha
    );

    if (FadeAlpha >= 1.0f)
    {
        FinishStartTransition();
    }
}

void UTRWTitleMenuWidget::HandleStartClicked()
{
    if (bIsStarting)
    {
        return;
    }

    if (!GetOwningPlayer())
    {
        UE_LOG(
            LogTRWTitleMenu,
            Error,
            TEXT(
                "Failed to get the owning PlayerController."
            )
        );

        return;
    }

    if (StartButtonSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            StartButtonSound,
            StartButtonSoundVolume,
            StartButtonSoundPitch
        );
    }

    UGameInstance* GameInstance =
        GetGameInstance();

    if (GameInstance)
    {
        UTRWProgressSubsystem* ProgressSubsystem =
            GameInstance->GetSubsystem<
                UTRWProgressSubsystem
            >();

        if (ProgressSubsystem)
        {
            ProgressSubsystem->ResetRunTimer();
            ProgressSubsystem->StartRunTimer();
        }
        else
        {
            UE_LOG(
                LogTRWTitleMenu,
                Warning,
                TEXT(
                    "Failed to get TRWProgressSubsystem."
                )
            );
        }
    }

    bIsStarting = true;
    FadeElapsedTime = 0.0f;

    if (StartButton)
    {
        StartButton->SetIsEnabled(false);
    }

    if (LanguageLeftButton)
    {
        LanguageLeftButton->SetIsEnabled(false);
    }

    if (LanguageRightButton)
    {
        LanguageRightButton->SetIsEnabled(false);
    }

    if (QuitButton)
    {
        QuitButton->SetIsEnabled(false);
    }

    if (TitleSettingsButton)
    {
        TitleSettingsButton->SetIsEnabled(false);
    }
}

void UTRWTitleMenuWidget::HandleStartButtonSoundFinished()
{
}

void UTRWTitleMenuWidget::PlayStartAfterButtonSound()
{
    if (!StartAfterButtonSound)
    {
        return;
    }

    UGameplayStatics::PlaySound2D(
        this,
        StartAfterButtonSound,
        StartAfterButtonSoundVolume,
        StartAfterButtonSoundPitch
    );
}

void UTRWTitleMenuWidget::HandleLanguageLeftClicked()
{
    if (bIsStarting)
    {
        return;
    }

    ChangeLanguage(-1);
}

void UTRWTitleMenuWidget::HandleLanguageRightClicked()
{
    if (bIsStarting)
    {
        return;
    }

    ChangeLanguage(1);
}

void UTRWTitleMenuWidget::ChangeLanguage(
    int32 Direction
)
{
    if (Direction == 0)
    {
        return;
    }

    const int32 NewLanguageIndex =
        (
            CurrentLanguageIndex +
            Direction +
            LanguageCount
        ) %
        LanguageCount;

    ApplyLanguage(
        NewLanguageIndex
    );
}

bool UTRWTitleMenuWidget::ApplyLanguage(
    int32 LanguageIndex
)
{
    FString CultureCode;

    switch (LanguageIndex)
    {
        case 0:
            CultureCode = TEXT("en");
            break;

        case 1:
            CultureCode = TEXT("ja");
            break;

        case 2:
            CultureCode = TEXT("zh-Hant");
            break;

        default:
            return false;
    }

    const bool bCultureChanged =
        UKismetInternationalizationLibrary::
            SetCurrentCulture(
                CultureCode,
                true
            );

    if (!bCultureChanged)
    {
        UE_LOG(
            LogTRWTitleMenu,
            Warning,
            TEXT(
                "Failed to set culture: %s"
            ),
            *CultureCode
        );

        return false;
    }

    CurrentLanguageIndex =
        LanguageIndex;

    RefreshLanguageText();
    RefreshLocalizedMenuText();

    UE_LOG(
        LogTRWTitleMenu,
        Display,
        TEXT(
            "Language changed. Culture: %s"
        ),
        *CultureCode
    );

    return true;
}

void UTRWTitleMenuWidget::RefreshLanguageText()
{
    if (!LanguageText)
    {
        return;
    }

    FText DisplayText;

    switch (CurrentLanguageIndex)
    {
        case 0:
            DisplayText =
                FText::FromString(
                    TEXT("ENGLISH")
                );
            break;

        case 1:
            DisplayText =
                FText::FromString(
                    TEXT("\u65E5\u672C\u8A9E")
                );
            break;

        case 2:
            DisplayText =
                FText::FromString(
                    TEXT("\u7E41\u9AD4\u4E2D\u6587")
                );
            break;

        default:
            DisplayText =
                FText::FromString(
                    TEXT("ENGLISH")
                );
            break;
    }

    LanguageText->SetText(
        DisplayText
    );
}

void UTRWTitleMenuWidget::RefreshLocalizedMenuText()
{
    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return;
    }

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >();

    if (!LocalizationSubsystem)
    {
        UE_LOG(
            LogTRWTitleMenu,
            Warning,
            TEXT(
                "Failed to get TRWLocalizationSubsystem."
            )
        );

        return;
    }

    if (StartText)
    {
        StartText->SetText(
            LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("Title.Start"))
            )
        );
    }

    if (QuitText)
    {
        QuitText->SetText(
            LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("Title.Quit"))
            )
        );
    }

    if (TitleSettingsText)
    {
        TitleSettingsText->SetText(LocalizationSubsystem->GetLocalizedText(
            FName(TEXT("Pause.Settings"))));
    }
}

int32 UTRWTitleMenuWidget::
GetCurrentLanguageIndex() const
{
    const FString CurrentCulture =
        UKismetInternationalizationLibrary::
            GetCurrentCulture();

    if (CurrentCulture.StartsWith(
        TEXT("ja"),
        ESearchCase::IgnoreCase
    ))
    {
        return 1;
    }

    if (
        CurrentCulture.StartsWith(
            TEXT("zh-Hant"),
            ESearchCase::IgnoreCase
        ) ||
        CurrentCulture.StartsWith(
            TEXT("zh-TW"),
            ESearchCase::IgnoreCase
        )
    )
    {
        return 2;
    }

    return 0;
}

void UTRWTitleMenuWidget::HandleQuitClicked()
{
    if (bIsStarting)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        UE_LOG(
            LogTRWTitleMenu,
            Error,
            TEXT(
                "Failed to get the owning PlayerController."
            )
        );

        return;
    }

    UKismetSystemLibrary::QuitGame(
        this,
        PlayerController,
        EQuitPreference::Quit,
        false
    );
}

UImage* UTRWTitleMenuWidget::ResolveTitleFlickerImage()
{
    if (TitleFlickerImage)
    {
        if (!bLoggedResolvedTitleFlickerImage)
        {
            bLoggedResolvedTitleFlickerImage = true;

            UE_LOG(
                LogTRWTitleMenu,
                Display,
                TEXT(
                    "Title flicker active on image: %s"
                ),
                *TitleFlickerImage->GetName()
            );
        }

        return TitleFlickerImage;
    }

    if (!bLoggedMissingTitleFlickerImage)
    {
        bLoggedMissingTitleFlickerImage = true;

        UE_LOG(
            LogTRWTitleMenu,
            Error,
            TEXT(
                "TitleFlickerImage is not bound in "
                "WBP_TitleMenu."
            )
        );
    }

    return nullptr;
}

void UTRWTitleMenuWidget::UpdateTitleIntro(
    float InDeltaTime
)
{
    if (bTitleIntroFinished)
    {
        return;
    }

    UImage* FlickerImage =
        ResolveTitleFlickerImage();

    if (bIsStarting)
    {
        if (TitleDropImage)
        {
            TitleDropImage->SetRenderTranslation(
                TitleDropFinalTranslation
            );
        }

        if (FlickerImage)
        {
            FlickerImage->SetRenderOpacity(1.0f);
        }

        bTitleIntroFinished = true;
        return;
    }

    TitleIntroElapsedTime +=
        FMath::Max(InDeltaTime, 0.0f);

    const float SafeDropDuration =
        FMath::Max(
            TitleDropDuration,
            KINDA_SMALL_NUMBER
        );

    if (TitleIntroElapsedTime < SafeDropDuration)
    {
        const float DropAlpha =
            FMath::Clamp(
                TitleIntroElapsedTime / SafeDropDuration,
                0.0f,
                1.0f
            );

        const float EasedDropAlpha =
            FMath::InterpEaseOut(
                0.0f,
                1.0f,
                DropAlpha,
                3.0f
            );

        if (TitleDropImage)
        {
            TitleDropImage->SetRenderTranslation(
                FMath::Lerp(
                    TitleDropStartTranslation,
                    TitleDropFinalTranslation,
                    EasedDropAlpha
                )
            );
        }

        if (FlickerImage)
        {
            FlickerImage->SetRenderOpacity(0.0f);
        }

        return;
    }

    if (TitleDropImage)
    {
        TitleDropImage->SetRenderTranslation(
            TitleDropFinalTranslation
        );
    }

    const float SafeRevealDuration =
        FMath::Max(
            TitleRevealDuration,
            KINDA_SMALL_NUMBER
        );

    const float RevealElapsedTime =
        TitleIntroElapsedTime - SafeDropDuration;

    const float RevealAlpha =
        FMath::Clamp(
            RevealElapsedTime / SafeRevealDuration,
            0.0f,
            1.0f
        );

    if (FlickerImage)
    {
        FlickerImage->SetRenderOpacity(
            RevealAlpha
        );
    }

    if (RevealAlpha >= 1.0f)
    {
        bTitleIntroFinished = true;
        TitleFlickerElapsedTime = 0.0f;
        GenerateTitleFlickerTiming();
    }
}

void UTRWTitleMenuWidget::UpdateTitleFlicker(
    float InDeltaTime
)
{
    if (!bTitleIntroFinished)
    {
        return;
    }

    UImage* FlickerImage =
        ResolveTitleFlickerImage();

    if (!FlickerImage)
    {
        return;
    }

    if (bIsStarting)
    {
        FlickerImage->SetRenderOpacity(1.0f);
        return;
    }

    TitleFlickerElapsedTime +=
        FMath::Max(InDeltaTime, 0.0f);

    if (TitleFlickerElapsedTime >=
        CurrentFlickerCycleDuration)
    {
        TitleFlickerElapsedTime = 0.0f;
        GenerateTitleFlickerTiming();
    }

    FlickerImage->SetRenderOpacity(
        CalculateTitleFlickerOpacity(
            TitleFlickerElapsedTime
        )
    );
}

float UTRWTitleMenuWidget::CalculateTitleFlickerOpacity(
    float TimeInCycle
) const
{
    if (
        TimeInCycle >= FirstFlickerStartTime &&
        TimeInCycle <
            FirstFlickerStartTime + FirstFlickerDuration
    )
    {
        return 0.0f;
    }

    const float DoubleFirstEndTime =
        DoubleFlickerStartTime + DoubleFirstDuration;

    if (
        TimeInCycle >= DoubleFlickerStartTime &&
        TimeInCycle < DoubleFirstEndTime
    )
    {
        return 0.0f;
    }

    const float DoubleSecondStartTime =
        DoubleFirstEndTime + DoubleGapDuration;

    if (
        TimeInCycle >= DoubleSecondStartTime &&
        TimeInCycle <
            DoubleSecondStartTime + DoubleSecondDuration
    )
    {
        return 0.0f;
    }

    return 1.0f;
}

void UTRWTitleMenuWidget::GenerateTitleFlickerTiming()
{
    FirstFlickerDuration = 0.07f;

    DoubleFirstDuration = 0.05f;
    DoubleGapDuration = 0.065f;
    DoubleSecondDuration = 0.09f;

    FirstFlickerStartTime =
        FMath::FRandRange(1.8f, 2.5f);

    DoubleFlickerStartTime =
        FirstFlickerStartTime +
        FirstFlickerDuration +
        FMath::FRandRange(2.0f, 2.8f);

    const float DoubleFlickerEndTime =
        DoubleFlickerStartTime +
        DoubleFirstDuration +
        DoubleGapDuration +
        DoubleSecondDuration;

    CurrentFlickerCycleDuration =
        DoubleFlickerEndTime +
        FMath::FRandRange(2.8f, 3.8f);
}

void UTRWTitleMenuWidget::CaptureButtonStyles()
{
    if (bButtonStylesCaptured)
    {
        return;
    }

    if (StartButton)
    {
        OriginalStartButtonStyle =
            StartButton->GetStyle();
    }

    if (LanguageLeftButton)
    {
        OriginalLanguageLeftButtonStyle =
            LanguageLeftButton->GetStyle();
    }

    if (LanguageRightButton)
    {
        OriginalLanguageRightButtonStyle =
            LanguageRightButton->GetStyle();
    }

    if (QuitButton)
    {
        OriginalQuitButtonStyle =
            QuitButton->GetStyle();
    }

    if (TitleSettingsButton)
    {
        OriginalTitleSettingsButtonStyle = TitleSettingsButton->GetStyle();
    }

    bButtonStylesCaptured = true;
}

void UTRWTitleMenuWidget::UpdateGamepadFocusVisuals()
{
    UpdateButtonFocusVisual(TitleSettingsButton,
        OriginalTitleSettingsButtonStyle, bTitleSettingsFocusVisualActive);
    if (!bButtonStylesCaptured)
    {
        CaptureButtonStyles();
    }

    UpdateButtonFocusVisual(
        StartButton,
        OriginalStartButtonStyle,
        bStartButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        LanguageLeftButton,
        OriginalLanguageLeftButtonStyle,
        bLanguageLeftButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        LanguageRightButton,
        OriginalLanguageRightButtonStyle,
        bLanguageRightButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        QuitButton,
        OriginalQuitButtonStyle,
        bQuitButtonFocusVisualActive
    );
}

bool UTRWTitleMenuWidget::IsAnyMenuButtonHovered() const
{
    return
        (StartButton && StartButton->IsHovered()) ||
        (LanguageLeftButton && LanguageLeftButton->IsHovered()) ||
        (LanguageRightButton && LanguageRightButton->IsHovered()) ||
        (QuitButton && QuitButton->IsHovered()) ||
        (TitleSettingsButton && TitleSettingsButton->IsHovered());
}

void UTRWTitleMenuWidget::UpdateButtonFocusVisual(
    UButton* Button,
    const FButtonStyle& BaseStyle,
    bool& bFocusVisualActive
)
{
    if (!Button)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    const bool bShouldUseFocusVisual =
        PlayerController &&
        Button->HasAnyUserFocus() &&
        !PlayerController->bShowMouseCursor;

    if (bShouldUseFocusVisual ==
        bFocusVisualActive)
    {
        return;
    }

    if (bShouldUseFocusVisual)
    {
        FButtonStyle FocusedStyle =
            BaseStyle;

        FocusedStyle.SetNormal(
            BaseStyle.Hovered
        );

        FocusedStyle.SetNormalForeground(
            BaseStyle.HoveredForeground
        );

        Button->SetStyle(
            FocusedStyle
        );
    }
    else
    {
        Button->SetStyle(
            BaseStyle
        );
    }

    bFocusVisualActive =
        bShouldUseFocusVisual;
}

void UTRWTitleMenuWidget::FinishStartTransition()
{
    bIsStarting = false;

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (PlayerController)
    {
        PlayerController->FlushPressedKeys();

        PlayerController->bShowMouseCursor = false;
        PlayerController->bEnableClickEvents = false;
        PlayerController->bEnableMouseOverEvents = false;

        FInputModeGameOnly InputMode;

        PlayerController->SetInputMode(
            InputMode
        );

        PlayerController->ResetIgnoreMoveInput();
        PlayerController->ResetIgnoreLookInput();
    }

    UE_LOG(
        LogTRWTitleMenu,
        Display,
        TEXT(
            "Title fade finished. Playing after-button sound."
        )
    );

    PlayStartAfterButtonSound();

    RemoveFromParent();
}
