#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateTypes.h"
#include "TRWPauseMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UWidget;

UCLASS()
class THEREALWORLD_API UTRWPauseMenuWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:
    void FocusDefaultButton();

    void OpenTitleSettings();
    void ResetTitleSettingsContext();

protected:
    virtual FReply NativeOnKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    virtual void NativeConstruct() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    virtual FNavigationReply NativeOnNavigation(
        const FGeometry& InGeometry,
        const FNavigationEvent& InNavigationEvent
    ) override;

private:
    UPROPERTY()
    TObjectPtr<UWidget> MainMenuContentWidget;

    UPROPERTY()
    TObjectPtr<UWidget> SettingsContentWidget;

    UPROPERTY()
    TObjectPtr<UButton> ResumeButtonWidget;

    UPROPERTY()
    TObjectPtr<UButton> SettingsButtonWidget;

    UPROPERTY()
    TObjectPtr<UButton> ReturnToTitleButtonWidget;

    UPROPERTY()
    TObjectPtr<UButton> InvertXButtonWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> InvertXValueTextWidget;

    UPROPERTY()
    TObjectPtr<UButton> InvertYButtonWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> InvertYValueTextWidget;

    UPROPERTY()
    TObjectPtr<UButton> MouseSensitivityLeftButtonWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> MouseSensitivityValueTextWidget;

    UPROPERTY()
    TObjectPtr<UButton> MouseSensitivityRightButtonWidget;

    UPROPERTY()
    TObjectPtr<UButton> GamepadSensitivityLeftButtonWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> GamepadSensitivityValueTextWidget;

    UPROPERTY()
    TObjectPtr<UButton> GamepadSensitivityRightButtonWidget;

    UPROPERTY()
    TObjectPtr<UButton> MotionBlurButtonWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> MotionBlurValueTextWidget;

    UPROPERTY()
    TObjectPtr<UButton> SettingsBackButtonWidget;

    UFUNCTION()
    void HandleResumeClicked();

    UFUNCTION()
    void HandleSettingsClicked();

    UFUNCTION()
    void HandleReturnToTitleClicked();

    UFUNCTION()
    void HandleInvertXClicked();

    UFUNCTION()
    void HandleInvertYClicked();

    UFUNCTION()
    void HandleMouseSensitivityLeftClicked();

    UFUNCTION()
    void HandleMouseSensitivityRightClicked();

    UFUNCTION()
    void HandleGamepadSensitivityLeftClicked();

    UFUNCTION()
    void HandleGamepadSensitivityRightClicked();

    UFUNCTION()
    void HandleMotionBlurClicked();

    UFUNCTION()
    void HandleSettingsBackClicked();

    void ShowMainPage();

    void ShowSettingsPage();

    void RefreshLocalizedText();

    void RefreshSettingsControls();

    void FocusSettingsDefaultButton();

    bool IsAnySettingsWidgetFocused() const;

    bool IsMouseSensitivityRowFocused() const;

    bool IsGamepadSensitivityRowFocused() const;

    void ConfigureGamepadNavigation();

    void CaptureButtonStyles();

    void UpdateGamepadFocusVisuals();

    bool IsAnyMenuButtonHovered() const;

    void UpdateButtonFocusVisual(
        UButton* Button,
        const FButtonStyle& BaseStyle,
        bool& bFocusVisualActive
    );

    FButtonStyle OriginalResumeButtonStyle;
    FButtonStyle OriginalSettingsButtonStyle;
    FButtonStyle OriginalReturnToTitleButtonStyle;
    FButtonStyle OriginalInvertXButtonStyle;
    FButtonStyle OriginalInvertYButtonStyle;
    FButtonStyle OriginalMouseSensitivityLeftButtonStyle;
    FButtonStyle OriginalMouseSensitivityRightButtonStyle;
    FButtonStyle OriginalGamepadSensitivityLeftButtonStyle;
    FButtonStyle OriginalGamepadSensitivityRightButtonStyle;
    FButtonStyle OriginalMotionBlurButtonStyle;
    FButtonStyle OriginalSettingsBackButtonStyle;

    bool bButtonStylesCaptured = false;
    bool bResumeButtonFocusVisualActive = false;
    bool bSettingsButtonFocusVisualActive = false;
    bool bReturnToTitleButtonFocusVisualActive = false;
    bool bInvertXButtonFocusVisualActive = false;
    bool bInvertYButtonFocusVisualActive = false;
    bool bMouseSensitivityLeftButtonFocusVisualActive = false;
    bool bMouseSensitivityRightButtonFocusVisualActive = false;
    bool bGamepadSensitivityLeftButtonFocusVisualActive = false;
    bool bGamepadSensitivityRightButtonFocusVisualActive = false;
    bool bMotionBlurButtonFocusVisualActive = false;
    bool bSettingsBackButtonFocusVisualActive = false;

    bool bSettingsPageOpen = false;
    bool bOpenedFromTitle = false;
    bool bUpdatingSettingsUI = false;
};
