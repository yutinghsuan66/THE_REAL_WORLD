#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateTypes.h"
#include "TRWTitleMenuWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UWidget;

UCLASS()
class THEREALWORLD_API UTRWTitleMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void FocusDefaultButton();

    void FocusSettingsButton();

    UWidget* GetPreferredFocusWidget() const;

protected:
    virtual void NativeConstruct() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Title Menu",
        meta = (ClampMin = "0.01")
    )
    float FadeOutDuration = 0.4f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio"
    )
    TObjectPtr<class USoundBase> StartButtonSound;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio",
        meta = (ClampMin = "0.0")
    )
    float StartButtonSoundVolume = 1.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio",
        meta = (ClampMin = "0.01")
    )
    float StartButtonSoundPitch = 1.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio"
    )
    TObjectPtr<class USoundBase> StartAfterButtonSound;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio",
        meta = (ClampMin = "0.0")
    )
    float StartAfterButtonSoundVolume = 1.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Title Menu|Start Audio",
        meta = (ClampMin = "0.01")
    )
    float StartAfterButtonSoundPitch = 1.0f;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> StartButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> StartText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> LanguageLeftButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> LanguageRightButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> LanguageText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> QuitButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> QuitText;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> TitleDropImage;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> TitleFlickerImage;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Title Menu|Intro",
        meta = (ClampMin = "0.0")
    )
    float TitleDropDistance = 700.0f;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Title Menu|Intro",
        meta = (ClampMin = "0.01")
    )
    float TitleDropDuration = 1.2f;

    UPROPERTY(
        EditDefaultsOnly,
        Category = "Title Menu|Intro",
        meta = (ClampMin = "0.01")
    )
    float TitleRevealDuration = 0.8f;

private:
    UFUNCTION()
    void HandleSettingsClicked();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> TitleSettingsButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TitleSettingsText;

    FButtonStyle OriginalTitleSettingsButtonStyle;
    bool bTitleSettingsFocusVisualActive = false;

    UFUNCTION()
    void HandleStartClicked();

    UFUNCTION()
    void HandleStartButtonSoundFinished();

    void PlayStartAfterButtonSound();

    UFUNCTION()
    void HandleLanguageLeftClicked();

    UFUNCTION()
    void HandleLanguageRightClicked();

    UFUNCTION()
    void HandleQuitClicked();

    void ChangeLanguage(
        int32 Direction
    );

    bool ApplyLanguage(
        int32 LanguageIndex
    );

    void RefreshLanguageText();

    void RefreshLocalizedMenuText();

    int32 GetCurrentLanguageIndex() const;

    void FinishStartTransition();

    UImage* ResolveTitleFlickerImage();

    void UpdateTitleIntro(
        float InDeltaTime
    );

    void UpdateTitleFlicker(
        float InDeltaTime
    );

    float CalculateTitleFlickerOpacity(
        float TimeInCycle
    ) const;

    void GenerateTitleFlickerTiming();

    void CaptureButtonStyles();

    void UpdateGamepadFocusVisuals();

    bool IsAnyMenuButtonHovered() const;

    void UpdateButtonFocusVisual(
        UButton* Button,
        const FButtonStyle& BaseStyle,
        bool& bFocusVisualActive
    );

    FButtonStyle OriginalStartButtonStyle;
    FButtonStyle OriginalLanguageLeftButtonStyle;
    FButtonStyle OriginalLanguageRightButtonStyle;
    FButtonStyle OriginalQuitButtonStyle;

    bool bButtonStylesCaptured = false;
    bool bStartButtonFocusVisualActive = false;
    bool bLanguageLeftButtonFocusVisualActive = false;
    bool bLanguageRightButtonFocusVisualActive = false;
    bool bQuitButtonFocusVisualActive = false;

    UPROPERTY()
    TObjectPtr<class UAudioComponent> ActiveStartButtonAudioComponent;

    bool bIsStarting = false;

    float FadeElapsedTime = 0.0f;

    bool bTitleIntroFinished = false;

    float TitleIntroElapsedTime = 0.0f;

    FVector2D TitleDropStartTranslation = FVector2D::ZeroVector;

    FVector2D TitleDropFinalTranslation = FVector2D::ZeroVector;

    float TitleFlickerElapsedTime = 0.0f;

    float CurrentFlickerCycleDuration = 9.0f;

    float FirstFlickerStartTime = 2.0f;
    float FirstFlickerDuration = 0.07f;

    float DoubleFlickerStartTime = 4.5f;
    float DoubleFirstDuration = 0.05f;
    float DoubleGapDuration = 0.065f;
    float DoubleSecondDuration = 0.09f;

    bool bLoggedMissingTitleFlickerImage = false;

    bool bLoggedResolvedTitleFlickerImage = false;

    int32 CurrentLanguageIndex = 0;

    static constexpr int32 LanguageCount = 3;
};
