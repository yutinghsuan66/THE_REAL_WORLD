#include "TRWPauseMenuWidget.h"

#include "TRWTitlePlayerController.h"
#include "TRWLocalizationSubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Input/NavigationReply.h"
#include "TimerManager.h"
#include "Types/SlateEnums.h"

DEFINE_LOG_CATEGORY_STATIC(LogTRWPauseMenu, Log, All);

void UTRWPauseMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    MainMenuContentWidget = WidgetTree
        ? WidgetTree->FindWidget(TEXT("MainMenuContent"))
        : nullptr;

    SettingsContentWidget = WidgetTree
        ? WidgetTree->FindWidget(TEXT("SettingsContent"))
        : nullptr;

    ResumeButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("ResumeButton"))
        )
        : nullptr;

    SettingsButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("SettingsButton"))
        )
        : nullptr;

    ReturnToTitleButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("ReturnToTitleButton"))
        )
        : nullptr;

    InvertXButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("InvertXButton"))
        )
        : nullptr;

    InvertXValueTextWidget = WidgetTree
        ? Cast<UTextBlock>(
            WidgetTree->FindWidget(TEXT("InvertXValueText"))
        )
        : nullptr;

    InvertYButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("InvertYButton"))
        )
        : nullptr;

    InvertYValueTextWidget = WidgetTree
        ? Cast<UTextBlock>(
            WidgetTree->FindWidget(TEXT("InvertYValueText"))
        )
        : nullptr;

    MouseSensitivityLeftButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(
                TEXT("MouseSensitivityLeftButton")
            )
        )
        : nullptr;

    MouseSensitivityValueTextWidget = WidgetTree
        ? Cast<UTextBlock>(
            WidgetTree->FindWidget(
                TEXT("MouseSensitivityValueText")
            )
        )
        : nullptr;

    MouseSensitivityRightButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(
                TEXT("MouseSensitivityRightButton")
            )
        )
        : nullptr;

    GamepadSensitivityLeftButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(
                TEXT("GamepadSensitivityLeftButton")
            )
        )
        : nullptr;

    GamepadSensitivityValueTextWidget = WidgetTree
        ? Cast<UTextBlock>(
            WidgetTree->FindWidget(
                TEXT("GamepadSensitivityValueText")
            )
        )
        : nullptr;

    GamepadSensitivityRightButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(
                TEXT("GamepadSensitivityRightButton")
            )
        )
        : nullptr;

    MotionBlurButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(
                TEXT("MotionBlurButton")
            )
        )
        : nullptr;

    MotionBlurValueTextWidget = WidgetTree
        ? Cast<UTextBlock>(
            WidgetTree->FindWidget(
                TEXT("MotionBlurValueText")
            )
        )
        : nullptr;

    SettingsBackButtonWidget = WidgetTree
        ? Cast<UButton>(
            WidgetTree->FindWidget(TEXT("SettingsBackButton"))
        )
        : nullptr;

    if (ResumeButtonWidget)
    {
        ResumeButtonWidget->OnPressed.RemoveAll(this);
        ResumeButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleResumeClicked
        );
    }

    if (SettingsButtonWidget)
    {
        SettingsButtonWidget->OnPressed.RemoveAll(this);
        SettingsButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleSettingsClicked
        );
    }

    if (ReturnToTitleButtonWidget)
    {
        ReturnToTitleButtonWidget->OnPressed.RemoveAll(this);
        ReturnToTitleButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleReturnToTitleClicked
        );
    }

    if (InvertXButtonWidget)
    {
        InvertXButtonWidget->OnPressed.RemoveAll(this);
        InvertXButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleInvertXClicked
        );
    }

    if (InvertYButtonWidget)
    {
        InvertYButtonWidget->OnPressed.RemoveAll(this);
        InvertYButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleInvertYClicked
        );
    }

    if (MouseSensitivityLeftButtonWidget)
    {
        MouseSensitivityLeftButtonWidget->
            OnPressed.RemoveAll(this);

        MouseSensitivityLeftButtonWidget->
            OnPressed.AddUniqueDynamic(
                this,
                &UTRWPauseMenuWidget::HandleMouseSensitivityLeftClicked
            );

        UE_LOG(
            LogTRWPauseMenu,
            Display,
            TEXT(
                "MouseSensitivityLeftButton bound successfully."
            )
        );
    }
    else
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "MouseSensitivityLeftButton was not found."
            )
        );
    }

    if (MouseSensitivityRightButtonWidget)
    {
        MouseSensitivityRightButtonWidget->
            OnPressed.RemoveAll(this);

        MouseSensitivityRightButtonWidget->
            OnPressed.AddUniqueDynamic(
                this,
                &UTRWPauseMenuWidget::HandleMouseSensitivityRightClicked
            );

        UE_LOG(
            LogTRWPauseMenu,
            Display,
            TEXT(
                "MouseSensitivityRightButton bound successfully."
            )
        );
    }
    else
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "MouseSensitivityRightButton was not found."
            )
        );
    }

    if (!MouseSensitivityValueTextWidget)
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "MouseSensitivityValueText was not found."
            )
        );
    }

    if (GamepadSensitivityLeftButtonWidget)
    {
        GamepadSensitivityLeftButtonWidget->
            OnPressed.RemoveAll(this);

        GamepadSensitivityLeftButtonWidget->
            OnPressed.AddUniqueDynamic(
                this,
                &UTRWPauseMenuWidget::HandleGamepadSensitivityLeftClicked
            );
    }

    if (GamepadSensitivityRightButtonWidget)
    {
        GamepadSensitivityRightButtonWidget->
            OnPressed.RemoveAll(this);

        GamepadSensitivityRightButtonWidget->
            OnPressed.AddUniqueDynamic(
                this,
                &UTRWPauseMenuWidget::HandleGamepadSensitivityRightClicked
            );
    }

    if (MotionBlurButtonWidget)
    {
        MotionBlurButtonWidget->OnPressed.RemoveAll(this);
        MotionBlurButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleMotionBlurClicked
        );
    }

    if (SettingsBackButtonWidget)
    {
        SettingsBackButtonWidget->OnPressed.RemoveAll(this);
        SettingsBackButtonWidget->OnPressed.AddUniqueDynamic(
            this,
            &UTRWPauseMenuWidget::HandleSettingsBackClicked
        );
    }

    CaptureButtonStyles();
    ConfigureGamepadNavigation();
    RefreshLocalizedText();
    ShowMainPage();
    RefreshSettingsControls();
    FocusDefaultButton();
}

void UTRWPauseMenuWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(
        MyGeometry,
        InDeltaTime
    );

    UpdateGamepadFocusVisuals();

    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (
        bSettingsPageOpen &&
        PlayerController &&
        PlayerController->IsGamepadDetected() &&
        !IsAnySettingsWidgetFocused()
    )
    {
        FocusSettingsDefaultButton();
    }
}

FNavigationReply UTRWPauseMenuWidget::NativeOnNavigation(
    const FGeometry& InGeometry,
    const FNavigationEvent& InNavigationEvent
)
{
    if (bSettingsPageOpen)
    {
        const EUINavigation NavigationType =
            InNavigationEvent.GetNavigationType();

        if (IsMouseSensitivityRowFocused())
        {
            if (NavigationType == EUINavigation::Left)
            {
                HandleMouseSensitivityLeftClicked();

                return FNavigationReply::Stop();
            }

            if (NavigationType == EUINavigation::Right)
            {
                HandleMouseSensitivityRightClicked();

                return FNavigationReply::Stop();
            }
        }

        if (IsGamepadSensitivityRowFocused())
        {
            if (NavigationType == EUINavigation::Left)
            {
                HandleGamepadSensitivityLeftClicked();

                return FNavigationReply::Stop();
            }

            if (NavigationType == EUINavigation::Right)
            {
                HandleGamepadSensitivityRightClicked();

                return FNavigationReply::Stop();
            }
        }
    }

    return Super::NativeOnNavigation(
        InGeometry,
        InNavigationEvent
    );
}

void UTRWPauseMenuWidget::FocusDefaultButton()
{
    if (bSettingsPageOpen)
    {
        FocusSettingsDefaultButton();
        return;
    }

    if (!ResumeButtonWidget)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        return;
    }

    ResumeButtonWidget->SetUserFocus(
        PlayerController
    );

    ResumeButtonWidget->SetKeyboardFocus();

    UpdateGamepadFocusVisuals();
}

void UTRWPauseMenuWidget::OpenTitleSettings()
{
    bOpenedFromTitle = true;
    ShowSettingsPage();
}

void UTRWPauseMenuWidget::ResetTitleSettingsContext()
{
    bOpenedFromTitle = false;
    ShowMainPage();
}

FReply UTRWPauseMenuWidget::NativeOnKeyDown(
    const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (bOpenedFromTitle &&
        (InKeyEvent.GetKey() == EKeys::Escape ||
         InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right))
    {
        HandleSettingsBackClicked();
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UTRWPauseMenuWidget::FocusSettingsDefaultButton()
{
    if (!InvertXButtonWidget)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        return;
    }

    InvertXButtonWidget->SetUserFocus(
        PlayerController
    );

    InvertXButtonWidget->SetKeyboardFocus();

    UpdateGamepadFocusVisuals();
}

bool UTRWPauseMenuWidget::IsAnySettingsWidgetFocused() const
{
    return
        (InvertXButtonWidget &&
            InvertXButtonWidget->HasAnyUserFocus()) ||
        (InvertYButtonWidget &&
            InvertYButtonWidget->HasAnyUserFocus()) ||
        (MouseSensitivityLeftButtonWidget &&
            MouseSensitivityLeftButtonWidget->HasAnyUserFocus()) ||
        (MouseSensitivityRightButtonWidget &&
            MouseSensitivityRightButtonWidget->HasAnyUserFocus()) ||
        (GamepadSensitivityLeftButtonWidget &&
            GamepadSensitivityLeftButtonWidget->HasAnyUserFocus()) ||
        (GamepadSensitivityRightButtonWidget &&
            GamepadSensitivityRightButtonWidget->HasAnyUserFocus()) ||
        (MotionBlurButtonWidget &&
            MotionBlurButtonWidget->HasAnyUserFocus()) ||
        (SettingsBackButtonWidget &&
            SettingsBackButtonWidget->HasAnyUserFocus());
}

bool UTRWPauseMenuWidget::IsMouseSensitivityRowFocused() const
{
    return
        (MouseSensitivityLeftButtonWidget &&
            MouseSensitivityLeftButtonWidget->HasAnyUserFocus()) ||
        (MouseSensitivityRightButtonWidget &&
            MouseSensitivityRightButtonWidget->HasAnyUserFocus());
}

bool UTRWPauseMenuWidget::IsGamepadSensitivityRowFocused() const
{
    return
        (GamepadSensitivityLeftButtonWidget &&
            GamepadSensitivityLeftButtonWidget->HasAnyUserFocus()) ||
        (GamepadSensitivityRightButtonWidget &&
            GamepadSensitivityRightButtonWidget->HasAnyUserFocus());
}

void UTRWPauseMenuWidget::ShowMainPage()
{
    bSettingsPageOpen = false;

    if (MainMenuContentWidget)
    {
        MainMenuContentWidget->SetVisibility(
            ESlateVisibility::Visible
        );
    }

    if (SettingsContentWidget)
    {
        SettingsContentWidget->SetVisibility(
            ESlateVisibility::Collapsed
        );
    }
}

void UTRWPauseMenuWidget::ShowSettingsPage()
{
    bSettingsPageOpen = true;

    if (MainMenuContentWidget)
    {
        MainMenuContentWidget->SetVisibility(
            ESlateVisibility::Collapsed
        );
    }

    if (SettingsContentWidget)
    {
        SettingsContentWidget->SetVisibility(
            ESlateVisibility::Visible
        );
    }

    RefreshLocalizedText();
    RefreshSettingsControls();
    ConfigureGamepadNavigation();

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimerForNextTick(
            FTimerDelegate::CreateUObject(
                this,
                &UTRWPauseMenuWidget::
                    FocusSettingsDefaultButton
            )
        );
    }
    else
    {
        FocusSettingsDefaultButton();
    }
}

void UTRWPauseMenuWidget::RefreshLocalizedText()
{
    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance || !WidgetTree)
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
            LogTRWPauseMenu,
            Warning,
            TEXT(
                "Failed to get TRWLocalizationSubsystem."
            )
        );

        return;
    }

    TArray<UWidget*> AllWidgets;
    WidgetTree->GetAllWidgets(AllWidgets);

    for (UWidget* Widget : AllWidgets)
    {
        UTextBlock* TextBlock =
            Cast<UTextBlock>(Widget);

        if (!TextBlock)
        {
            continue;
        }

        static const TMap<FName, FName> DesignerLocalizationKeys =
        {
            {TEXT("SettingsTitleText"), TEXT("Pause.Settings")},
            {TEXT("StartText"), TEXT("Pause.Resume")},
            {TEXT("StartText_2"), TEXT("Pause.Settings")},
            {TEXT("StartText_1"), TEXT("Pause.ReturnToTitle")},
            {TEXT("TextBlock_107"), TEXT("Settings.InvertX")},
            {TEXT("TextBlock"), TEXT("Settings.InvertY")},
            {TEXT("TextBlock_132"), TEXT("Settings.MouseSensitivity")},
            {TEXT("GAMEPADSENSITIVITY"), TEXT("Settings.GamepadSensitivity")},
            {TEXT("TextBlock_1"), TEXT("Settings.MotionBlur")},
            {TEXT("InvertYValueText_1"), TEXT("Settings.Back")},
        };
        if (const FName* Key = DesignerLocalizationKeys.Find(TextBlock->GetFName()))
        {
            TextBlock->SetText(LocalizationSubsystem->GetLocalizedText(*Key));
            continue;
        }

        FName LocalizationKey = NAME_None;
        const FString WidgetName =
            TextBlock->GetName();

        if (
            WidgetName.Equals(
                TEXT("ResumeText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Pause.Resume"));
        }
        else if (
            WidgetName.Equals(
                TEXT("SettingsText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Pause.Settings"));
        }
        else if (
            WidgetName.Equals(
                TEXT("ReturnToTitleText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Pause.ReturnToTitle"));
        }
        else if (
            WidgetName.Equals(
                TEXT("InvertXText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("InvertXLabelText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.InvertX"));
        }
        else if (
            WidgetName.Equals(
                TEXT("InvertYText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("InvertYLabelText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.InvertY"));
        }
        else if (
            WidgetName.Equals(
                TEXT("MouseSensitivityText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("MouseSensitivityLabelText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.MouseSensitivity"));
        }
        else if (
            WidgetName.Equals(
                TEXT("GamepadSensitivityText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("GamepadSensitivityLabelText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.GamepadSensitivity"));
        }
        else if (
            WidgetName.Equals(
                TEXT("MotionBlurText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("MotionBlurLabelText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.MotionBlur"));
        }
        else if (
            WidgetName.Equals(
                TEXT("SettingsBackText"),
                ESearchCase::IgnoreCase
            ) ||
            WidgetName.Equals(
                TEXT("BackText"),
                ESearchCase::IgnoreCase
            )
        )
        {
            LocalizationKey =
                FName(TEXT("Settings.Back"));
        }
        else
        {
            FString CurrentText =
                TextBlock->GetText().ToString();

            CurrentText.TrimStartAndEndInline();
            CurrentText = CurrentText.ToUpper();

            if (CurrentText == TEXT("RESUME"))
            {
                LocalizationKey =
                    FName(TEXT("Pause.Resume"));
            }
            else if (CurrentText == TEXT("SETTINGS"))
            {
                LocalizationKey =
                    FName(TEXT("Pause.Settings"));
            }
            else if (
                CurrentText == TEXT("RETURN TO TITLE") ||
                CurrentText == TEXT("RETURN TO TITLE SCREEN")
            )
            {
                LocalizationKey =
                    FName(TEXT("Pause.ReturnToTitle"));
            }
            else if (
                CurrentText == TEXT("INVERT X") ||
                CurrentText == TEXT("INVERT X AXIS")
            )
            {
                LocalizationKey =
                    FName(TEXT("Settings.InvertX"));
            }
            else if (
                CurrentText == TEXT("INVERT Y") ||
                CurrentText == TEXT("INVERT Y AXIS")
            )
            {
                LocalizationKey =
                    FName(TEXT("Settings.InvertY"));
            }
            else if (
                CurrentText == TEXT("MOUSE SENSITIVITY")
            )
            {
                LocalizationKey =
                    FName(TEXT("Settings.MouseSensitivity"));
            }
            else if (
                CurrentText == TEXT("GAMEPAD SENSITIVITY") ||
                CurrentText == TEXT("CONTROLLER SENSITIVITY")
            )
            {
                LocalizationKey =
                    FName(TEXT("Settings.GamepadSensitivity"));
            }
            else if (
                CurrentText == TEXT("MOTION BLUR")
            )
            {
                LocalizationKey =
                    FName(TEXT("Settings.MotionBlur"));
            }
            else if (CurrentText == TEXT("BACK"))
            {
                LocalizationKey =
                    FName(TEXT("Settings.Back"));
            }
        }

        if (!LocalizationKey.IsNone())
        {
            TextBlock->SetText(
                LocalizationSubsystem->GetLocalizedText(
                    LocalizationKey
                )
            );
        }
    }
}

void UTRWPauseMenuWidget::RefreshSettingsControls()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        nullptr;

    if (UGameInstance* GameInstance = GetGameInstance())
    {
        LocalizationSubsystem =
            GameInstance->GetSubsystem<
                UTRWLocalizationSubsystem
            >();
    }

    const FText OnText =
        LocalizationSubsystem
            ? LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("Common.On"))
            )
            : FText::FromString(TEXT("ON"));

    const FText OffText =
        LocalizationSubsystem
            ? LocalizationSubsystem->GetLocalizedText(
                FName(TEXT("Common.Off"))
            )
            : FText::FromString(TEXT("OFF"));

    bUpdatingSettingsUI = true;

    if (InvertXValueTextWidget)
    {
        InvertXValueTextWidget->SetText(
            PlayerController->GetInvertXAxis()
                ? OnText
                : OffText
        );
    }

    if (InvertYValueTextWidget)
    {
        InvertYValueTextWidget->SetText(
            PlayerController->GetInvertYAxis()
                ? OnText
                : OffText
        );
    }

    const float MouseSensitivity =
        PlayerController->GetMouseSensitivity();

    if (MouseSensitivityValueTextWidget)
    {
        MouseSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    MouseSensitivity
                )
            )
        );
    }

    const float GamepadSensitivity =
        PlayerController->GetGamepadSensitivity();

    if (GamepadSensitivityValueTextWidget)
    {
        GamepadSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    GamepadSensitivity
                )
            )
        );
    }

    if (MotionBlurValueTextWidget)
    {
        MotionBlurValueTextWidget->SetText(
            PlayerController->GetMotionBlurEnabled()
                ? OnText
                : OffText
        );
    }

    bUpdatingSettingsUI = false;
}

void UTRWPauseMenuWidget::CaptureButtonStyles()
{
    if (bButtonStylesCaptured)
    {
        return;
    }

    if (ResumeButtonWidget)
    {
        OriginalResumeButtonStyle =
            ResumeButtonWidget->GetStyle();
    }

    if (SettingsButtonWidget)
    {
        OriginalSettingsButtonStyle =
            SettingsButtonWidget->GetStyle();
    }

    if (ReturnToTitleButtonWidget)
    {
        OriginalReturnToTitleButtonStyle =
            ReturnToTitleButtonWidget->GetStyle();
    }

    if (InvertXButtonWidget)
    {
        OriginalInvertXButtonStyle =
            InvertXButtonWidget->GetStyle();
    }

    if (InvertYButtonWidget)
    {
        OriginalInvertYButtonStyle =
            InvertYButtonWidget->GetStyle();
    }

    if (MouseSensitivityLeftButtonWidget)
    {
        OriginalMouseSensitivityLeftButtonStyle =
            MouseSensitivityLeftButtonWidget->GetStyle();
    }

    if (MouseSensitivityRightButtonWidget)
    {
        OriginalMouseSensitivityRightButtonStyle =
            MouseSensitivityRightButtonWidget->GetStyle();
    }

    if (GamepadSensitivityLeftButtonWidget)
    {
        OriginalGamepadSensitivityLeftButtonStyle =
            GamepadSensitivityLeftButtonWidget->GetStyle();
    }

    if (GamepadSensitivityRightButtonWidget)
    {
        OriginalGamepadSensitivityRightButtonStyle =
            GamepadSensitivityRightButtonWidget->GetStyle();
    }

    if (MotionBlurButtonWidget)
    {
        OriginalMotionBlurButtonStyle =
            MotionBlurButtonWidget->GetStyle();
    }

    if (SettingsBackButtonWidget)
    {
        OriginalSettingsBackButtonStyle =
            SettingsBackButtonWidget->GetStyle();
    }

    bButtonStylesCaptured = true;
}

void UTRWPauseMenuWidget::UpdateGamepadFocusVisuals()
{
    if (!bButtonStylesCaptured)
    {
        CaptureButtonStyles();
    }

    UpdateButtonFocusVisual(
        ResumeButtonWidget,
        OriginalResumeButtonStyle,
        bResumeButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        SettingsButtonWidget,
        OriginalSettingsButtonStyle,
        bSettingsButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        ReturnToTitleButtonWidget,
        OriginalReturnToTitleButtonStyle,
        bReturnToTitleButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        InvertXButtonWidget,
        OriginalInvertXButtonStyle,
        bInvertXButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        InvertYButtonWidget,
        OriginalInvertYButtonStyle,
        bInvertYButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        MouseSensitivityLeftButtonWidget,
        OriginalMouseSensitivityLeftButtonStyle,
        bMouseSensitivityLeftButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        MouseSensitivityRightButtonWidget,
        OriginalMouseSensitivityRightButtonStyle,
        bMouseSensitivityRightButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        GamepadSensitivityLeftButtonWidget,
        OriginalGamepadSensitivityLeftButtonStyle,
        bGamepadSensitivityLeftButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        GamepadSensitivityRightButtonWidget,
        OriginalGamepadSensitivityRightButtonStyle,
        bGamepadSensitivityRightButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        MotionBlurButtonWidget,
        OriginalMotionBlurButtonStyle,
        bMotionBlurButtonFocusVisualActive
    );

    UpdateButtonFocusVisual(
        SettingsBackButtonWidget,
        OriginalSettingsBackButtonStyle,
        bSettingsBackButtonFocusVisualActive
    );
}

bool UTRWPauseMenuWidget::IsAnyMenuButtonHovered() const
{
    return
        (ResumeButtonWidget &&
            ResumeButtonWidget->IsHovered()) ||
        (SettingsButtonWidget &&
            SettingsButtonWidget->IsHovered()) ||
        (ReturnToTitleButtonWidget &&
            ReturnToTitleButtonWidget->IsHovered()) ||
        (InvertXButtonWidget &&
            InvertXButtonWidget->IsHovered()) ||
        (InvertYButtonWidget &&
            InvertYButtonWidget->IsHovered()) ||
        (MouseSensitivityLeftButtonWidget &&
            MouseSensitivityLeftButtonWidget->IsHovered()) ||
        (MouseSensitivityRightButtonWidget &&
            MouseSensitivityRightButtonWidget->IsHovered()) ||
        (GamepadSensitivityLeftButtonWidget &&
            GamepadSensitivityLeftButtonWidget->IsHovered()) ||
        (GamepadSensitivityRightButtonWidget &&
            GamepadSensitivityRightButtonWidget->IsHovered()) ||
        (MotionBlurButtonWidget &&
            MotionBlurButtonWidget->IsHovered()) ||
        (SettingsBackButtonWidget &&
            SettingsBackButtonWidget->IsHovered());
}

void UTRWPauseMenuWidget::UpdateButtonFocusVisual(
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

    const bool bAnyButtonHovered =
        IsAnyMenuButtonHovered();

    const bool bShouldUseFocusVisual =
        PlayerController &&
        Button->HasAnyUserFocus() &&
        (
            !PlayerController->bShowMouseCursor ||
            !bAnyButtonHovered
        );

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

void UTRWPauseMenuWidget::ConfigureGamepadNavigation()
{
    if (
        ResumeButtonWidget &&
        SettingsButtonWidget &&
        ReturnToTitleButtonWidget
    )
    {
        ResumeButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            ReturnToTitleButtonWidget
        );

        ResumeButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            SettingsButtonWidget
        );

        SettingsButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            ResumeButtonWidget
        );

        SettingsButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            ReturnToTitleButtonWidget
        );

        ReturnToTitleButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            SettingsButtonWidget
        );

        ReturnToTitleButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            ResumeButtonWidget
        );
    }

    if (
        InvertXButtonWidget &&
        InvertYButtonWidget &&
        MouseSensitivityLeftButtonWidget &&
        MouseSensitivityRightButtonWidget &&
        GamepadSensitivityLeftButtonWidget &&
        GamepadSensitivityRightButtonWidget &&
        MotionBlurButtonWidget &&
        SettingsBackButtonWidget
    )
    {
        InvertXButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            SettingsBackButtonWidget
        );

        InvertXButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            InvertYButtonWidget
        );

        InvertYButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            InvertXButtonWidget
        );

        InvertYButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            MouseSensitivityLeftButtonWidget
        );

        MouseSensitivityLeftButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Up,
                InvertYButtonWidget
            );

        MouseSensitivityLeftButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Down,
                GamepadSensitivityLeftButtonWidget
            );

        MouseSensitivityRightButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Up,
                InvertYButtonWidget
            );

        MouseSensitivityRightButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Down,
                GamepadSensitivityLeftButtonWidget
            );

        GamepadSensitivityLeftButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Up,
                MouseSensitivityLeftButtonWidget
            );

        GamepadSensitivityLeftButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Down,
                MotionBlurButtonWidget
            );

        GamepadSensitivityRightButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Up,
                MouseSensitivityLeftButtonWidget
            );

        GamepadSensitivityRightButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Down,
                MotionBlurButtonWidget
            );

        MotionBlurButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Up,
            GamepadSensitivityLeftButtonWidget
        );

        MotionBlurButtonWidget->SetNavigationRuleExplicit(
            EUINavigation::Down,
            SettingsBackButtonWidget
        );

        SettingsBackButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Up,
                MotionBlurButtonWidget
            );

        SettingsBackButtonWidget->
            SetNavigationRuleExplicit(
                EUINavigation::Down,
                InvertXButtonWidget
            );
    }
}

void UTRWPauseMenuWidget::HandleResumeClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    PlayerController->ResumeGame();
}

void UTRWPauseMenuWidget::HandleSettingsClicked()
{
    ShowSettingsPage();
}

void UTRWPauseMenuWidget::HandleReturnToTitleClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    PlayerController->ReturnToTitle();
}

void UTRWPauseMenuWidget::HandleInvertXClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    PlayerController->SetInvertXAxis(
        !PlayerController->GetInvertXAxis()
    );

    RefreshSettingsControls();
}

void UTRWPauseMenuWidget::HandleInvertYClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    PlayerController->SetInvertYAxis(
        !PlayerController->GetInvertYAxis()
    );

    RefreshSettingsControls();
}

void UTRWPauseMenuWidget::
HandleMouseSensitivityLeftClicked()
{
    UE_LOG(
        LogTRWPauseMenu,
        Display,
        TEXT(
            "Mouse sensitivity left button pressed."
        )
    );

    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "Mouse sensitivity left click failed: owning player is not TRWTitlePlayerController."
            )
        );

        return;
    }

    const float NewSensitivity =
        PlayerController->StepMouseSensitivity(
            -1
        );

    if (MouseSensitivityValueTextWidget)
    {
        MouseSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    NewSensitivity
                )
            )
        );
    }
    else
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "MouseSensitivityValueText was not found."
            )
        );
    }
}

void UTRWPauseMenuWidget::
HandleMouseSensitivityRightClicked()
{
    UE_LOG(
        LogTRWPauseMenu,
        Display,
        TEXT(
            "Mouse sensitivity right button pressed."
        )
    );

    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "Mouse sensitivity right click failed: owning player is not TRWTitlePlayerController."
            )
        );

        return;
    }

    const float NewSensitivity =
        PlayerController->StepMouseSensitivity(
            1
        );

    if (MouseSensitivityValueTextWidget)
    {
        MouseSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    NewSensitivity
                )
            )
        );
    }
    else
    {
        UE_LOG(
            LogTRWPauseMenu,
            Error,
            TEXT(
                "MouseSensitivityValueText was not found."
            )
        );
    }
}

void UTRWPauseMenuWidget::
HandleGamepadSensitivityLeftClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    const float NewSensitivity =
        PlayerController->StepGamepadSensitivity(
            -1
        );

    if (GamepadSensitivityValueTextWidget)
    {
        GamepadSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    NewSensitivity
                )
            )
        );
    }
}

void UTRWPauseMenuWidget::
HandleGamepadSensitivityRightClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    const float NewSensitivity =
        PlayerController->StepGamepadSensitivity(
            1
        );

    if (GamepadSensitivityValueTextWidget)
    {
        GamepadSensitivityValueTextWidget->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("%.2f"),
                    NewSensitivity
                )
            )
        );
    }
}

void UTRWPauseMenuWidget::HandleMotionBlurClicked()
{
    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            GetOwningPlayer()
        );

    if (!PlayerController)
    {
        return;
    }

    PlayerController->SetMotionBlurEnabled(
        !PlayerController->GetMotionBlurEnabled()
    );

    RefreshSettingsControls();
}

void UTRWPauseMenuWidget::HandleSettingsBackClicked()
{
    if (bOpenedFromTitle)
    {
        if (ATRWTitlePlayerController* Controller =
            Cast<ATRWTitlePlayerController>(GetOwningPlayer()))
        {
            Controller->ResumeGame();
        }
        return;
    }
    ShowMainPage();

    if (!SettingsButtonWidget)
    {
        FocusDefaultButton();
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        return;
    }

    SettingsButtonWidget->SetUserFocus(
        PlayerController
    );

    SettingsButtonWidget->SetKeyboardFocus();

    UpdateGamepadFocusVisuals();
}
