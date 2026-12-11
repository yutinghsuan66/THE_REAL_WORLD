#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TRWTitlePlayerController.generated.h"

class UTRWPauseMenuWidget;
class UTRWSettingsSaveGame;
class UTRWTitleMenuWidget;
class UUserWidget;

UCLASS()
class THEREALWORLD_API ATRWTitlePlayerController
    : public APlayerController
{
    GENERATED_BODY()

public:
    ATRWTitlePlayerController();

    void OpenTitleSettings();

    UFUNCTION(BlueprintCallable, Category = "TRW|Pause")
    void ResumeGame();

    UFUNCTION(BlueprintCallable, Category = "TRW|Pause")
    void ReturnToTitle();

    UFUNCTION(BlueprintPure, Category = "TRW|Input")
    bool IsGamepadDetected() const
    {
        return bGamepadDetected;
    }

    static bool IsGamepadConnected();

    static void ApplyUICursorPolicy(
        APlayerController* PlayerController
    );

    static void ApplyGameplayCursorPolicy(
        APlayerController* PlayerController
    );

    UFUNCTION(BlueprintPure, Category = "TRW|Settings")
    bool GetInvertXAxis() const
    {
        return bInvertXAxis;
    }

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    void SetInvertXAxis(bool bNewInvertXAxis);

    UFUNCTION(BlueprintPure, Category = "TRW|Settings")
    bool GetInvertYAxis() const
    {
        return bInvertYAxis;
    }

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    void SetInvertYAxis(bool bNewInvertYAxis);

    UFUNCTION(BlueprintPure, Category = "TRW|Settings")
    float GetMouseSensitivity() const
    {
        return MouseSensitivity;
    }

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    void SetMouseSensitivity(float NewMouseSensitivity);

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    float StepMouseSensitivity(int32 Direction);

    UFUNCTION(BlueprintPure, Category = "TRW|Settings")
    float GetGamepadSensitivity() const
    {
        return GamepadSensitivity;
    }

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    void SetGamepadSensitivity(float NewGamepadSensitivity);

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    float StepGamepadSensitivity(int32 Direction);

    UFUNCTION(BlueprintPure, Category = "TRW|Settings")
    bool GetMotionBlurEnabled() const
    {
        return bMotionBlurEnabled;
    }

    UFUNCTION(BlueprintCallable, Category = "TRW|Settings")
    void SetMotionBlurEnabled(bool bNewMotionBlurEnabled);

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Settings",
        meta = (
            WorldContext = "WorldContextObject",
            HidePin = "WorldContextObject",
            DefaultToSelf = "WorldContextObject"
        )
    )
    static void ApplyLookInput(
        UObject* WorldContextObject,
        FVector2D RawLookInput
    );

    static constexpr float MouseSensitivityMin = 0.5f;
    static constexpr float MouseSensitivityMax = 1.5f;

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    virtual void SetupInputComponent() override;

    virtual bool InputKey(
        const FInputKeyParams& Params
    ) override;

private:
    bool ShouldShowTitleMenu() const;

    bool IsTitleMenuVisible() const;

    void HandlePausePressed();

    void ShowPauseMenu();

    bool EnsurePauseMenuClassLoaded();

    void RefreshConnectedGamepadState();

    bool HasConnectedGamepad() const;

    void ApplyMenuInputDeviceState();

    void LoadPlayerSettings();

    void SavePlayerSettings();

    void ApplyMotionBlurSetting();

    void EnsureCustomCursorWidget();

    bool bInvertXAxis = false;
    bool bTitleSettingsOpen = false;

    bool bInvertYAxis = false;

    float MouseSensitivity = 1.0f;

    float GamepadSensitivity = 1.0f;

    bool bMotionBlurEnabled = false;

    bool bLastLookInputWasGamepad = false;

    UPROPERTY()
    TObjectPtr<UTRWSettingsSaveGame>
        SettingsSaveGame;

    bool bGamepadDetected = false;

    FTimerHandle InputDeviceCheckTimerHandle;

    UPROPERTY()
    TSubclassOf<UTRWTitleMenuWidget>
        TitleMenuWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWTitleMenuWidget>
        TitleMenuWidget;

    UPROPERTY()
    TSubclassOf<UUserWidget>
        CursorWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget>
        CursorWidget;

    UPROPERTY()
    TSubclassOf<UTRWPauseMenuWidget>
        PauseMenuWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWPauseMenuWidget>
        PauseMenuWidget;
};
