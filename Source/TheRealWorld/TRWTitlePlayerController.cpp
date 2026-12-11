#include "TRWTitlePlayerController.h"

#include "TRWPauseMenuWidget.h"
#include "TRWProgressSubsystem.h"
#include "TRWRewindSubsystem.h"
#include "TRWRouteHistorySubsystem.h"
#include "Engine/GameInstance.h"
#include "TRWSettingsSaveGame.h"
#include "TRWTitleMenuWidget.h"

#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "GameFramework/InputDeviceLibrary.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWTitlePlayerController,
    Log,
    All
);


namespace
{
    constexpr float SensitivityOptions[] =
    {
        0.50f,
        0.75f,
        1.00f,
        1.25f,
        1.50f
    };

    constexpr int32 SensitivityOptionCount =
        UE_ARRAY_COUNT(SensitivityOptions);

    int32 FindNearestSensitivityIndex(
        float Sensitivity
    )
    {
        int32 BestIndex = 0;
        float BestDistance = MAX_flt;

        for (
            int32 Index = 0;
            Index < SensitivityOptionCount;
            ++Index
        )
        {
            const float Distance =
                FMath::Abs(
                    Sensitivity -
                    SensitivityOptions[Index]
                );

            if (Distance < BestDistance)
            {
                BestDistance = Distance;
                BestIndex = Index;
            }
        }

        return BestIndex;
    }

    float SnapSensitivity(
        float Sensitivity
    )
    {
        return SensitivityOptions[
            FindNearestSensitivityIndex(
                Sensitivity
            )
        ];
    }
}

ATRWTitlePlayerController::
ATRWTitlePlayerController()
{
    static ConstructorHelpers::FClassFinder<
        UTRWTitleMenuWidget
    > TitleMenuWidgetClassFinder(
        TEXT("/Game/UI/WBP_TitleMenu")
    );

    if (TitleMenuWidgetClassFinder.Succeeded())
    {
        TitleMenuWidgetClass =
            TitleMenuWidgetClassFinder.Class;
    }

    static ConstructorHelpers::FClassFinder<
        UTRWPauseMenuWidget
    > PauseMenuWidgetClassFinder(
        TEXT("/Game/UI/WBP_PauseMenu")
    );

    if (PauseMenuWidgetClassFinder.Succeeded())
    {
        PauseMenuWidgetClass =
            PauseMenuWidgetClassFinder.Class;
    }

    static ConstructorHelpers::FClassFinder<
        UUserWidget
    > CursorWidgetClassFinder(
        TEXT("/Game/UI/WBP_CursorDot")
    );

    if (CursorWidgetClassFinder.Succeeded())
    {
        CursorWidgetClass =
            CursorWidgetClassFinder.Class;
    }
}

void ATRWTitlePlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    LoadPlayerSettings();

    EnsureCustomCursorWidget();

    RefreshConnectedGamepadState();

    GetWorldTimerManager().SetTimer(
        InputDeviceCheckTimerHandle,
        this,
        &ATRWTitlePlayerController::RefreshConnectedGamepadState,
        0.25f,
        true
    );

    if (!ShouldShowTitleMenu())
    {
        ApplyGameplayCursorPolicy(this);

        FlushPressedKeys();

        FInputModeGameOnly InputMode;

        SetInputMode(
            InputMode
        );

        UE_LOG(
            LogTRWTitlePlayerController,
            Display,
            TEXT(
                "Title menu skipped on level: %s"
            ),
            *UGameplayStatics::GetCurrentLevelName(
                this,
                true
            )
        );

        return;
    }

    if (!TitleMenuWidgetClass)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT(
                "WBP_TitleMenu could not be found "
                "at /Game/UI/WBP_TitleMenu."
            )
        );

        return;
    }

    TitleMenuWidget =
        CreateWidget<UTRWTitleMenuWidget>(
            this,
            TitleMenuWidgetClass
        );

    if (!TitleMenuWidget)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT(
                "Failed to create the title menu widget."
            )
        );

        return;
    }

    TitleMenuWidget->AddToViewport(
        100
    );

    SetIgnoreMoveInput(
        true
    );

    SetIgnoreLookInput(
        true
    );

    FlushPressedKeys();

    FInputModeUIOnly InputMode;

    if (UWidget* FocusWidget =
        TitleMenuWidget->GetPreferredFocusWidget())
    {
        InputMode.SetWidgetToFocus(
            FocusWidget->TakeWidget()
        );
    }

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    SetInputMode(
        InputMode
    );

    ApplyMenuInputDeviceState();
    TitleMenuWidget->FocusDefaultButton();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Title menu input state: Gamepad=%s CursorVisible=%s"
        ),
        bGamepadDetected ? TEXT("true") : TEXT("false"),
        bShowMouseCursor ? TEXT("true") : TEXT("false")
    );

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Title menu displayed on level: %s"
        ),
        *UGameplayStatics::GetCurrentLevelName(
            this,
            true
        )
    );
}

void ATRWTitlePlayerController::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    GetWorldTimerManager().ClearTimer(
        InputDeviceCheckTimerHandle
    );

    Super::EndPlay(
        EndPlayReason
    );
}

void ATRWTitlePlayerController::
SetupInputComponent()
{
    Super::SetupInputComponent();

    if (!InputComponent)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT("InputComponent is null.")
        );

        return;
    }

    FInputKeyBinding& KeyboardPauseBinding =
        InputComponent->BindKey(
            EKeys::Escape,
            IE_Pressed,
            this,
            &ATRWTitlePlayerController::HandlePausePressed
        );

    KeyboardPauseBinding.bExecuteWhenPaused = true;

#if WITH_EDITOR
    FInputKeyBinding& EditorPauseBinding =
        InputComponent->BindKey(
            EKeys::P,
            IE_Pressed,
            this,
            &ATRWTitlePlayerController::HandlePausePressed
        );

    EditorPauseBinding.bExecuteWhenPaused = true;
#endif

    FInputKeyBinding& GamepadPauseBinding =
        InputComponent->BindKey(
            EKeys::Gamepad_Special_Right,
            IE_Pressed,
            this,
            &ATRWTitlePlayerController::HandlePausePressed
        );

    GamepadPauseBinding.bExecuteWhenPaused = true;

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("Pause input bindings created.")
    );
}

bool ATRWTitlePlayerController::InputKey(
    const FInputKeyParams& Params
)
{
    const double AxisDelta =
        Params.Get1DAxisDelta();

    if (FMath::Abs(AxisDelta) > KINDA_SMALL_NUMBER)
    {
        if (
            Params.Key == EKeys::MouseX ||
            Params.Key == EKeys::MouseY
        )
        {
            bLastLookInputWasGamepad = false;
        }
        else if (
            Params.Key == EKeys::Gamepad_RightX ||
            Params.Key == EKeys::Gamepad_RightY
        )
        {
            bLastLookInputWasGamepad = true;
        }
    }

    return Super::InputKey(Params);
}

void ATRWTitlePlayerController::SetInvertXAxis(
    bool bNewInvertXAxis
)
{
    if (bInvertXAxis == bNewInvertXAxis)
    {
        return;
    }

    bInvertXAxis = bNewInvertXAxis;

    SavePlayerSettings();
}

void ATRWTitlePlayerController::SetInvertYAxis(
    bool bNewInvertYAxis
)
{
    if (bInvertYAxis == bNewInvertYAxis)
    {
        return;
    }

    bInvertYAxis = bNewInvertYAxis;

    SavePlayerSettings();
}

void ATRWTitlePlayerController::SetMouseSensitivity(
    float NewMouseSensitivity
)
{
    const float SnappedSensitivity =
        SnapSensitivity(
            NewMouseSensitivity
        );

    if (FMath::IsNearlyEqual(
        MouseSensitivity,
        SnappedSensitivity
    ))
    {
        return;
    }

    MouseSensitivity = SnappedSensitivity;

    SavePlayerSettings();
}

float ATRWTitlePlayerController::StepMouseSensitivity(
    int32 Direction
)
{
    if (Direction == 0)
    {
        return MouseSensitivity;
    }

    const int32 CurrentIndex =
        FindNearestSensitivityIndex(
            MouseSensitivity
        );

    const int32 NewIndex =
        FMath::Clamp(
            CurrentIndex +
                (Direction > 0 ? 1 : -1),
            0,
            SensitivityOptionCount - 1
        );

    MouseSensitivity =
        SensitivityOptions[NewIndex];

    SavePlayerSettings();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Mouse sensitivity changed to %.2f"
        ),
        MouseSensitivity
    );

    return MouseSensitivity;
}

void ATRWTitlePlayerController::SetGamepadSensitivity(
    float NewGamepadSensitivity
)
{
    const float SnappedSensitivity =
        SnapSensitivity(
            NewGamepadSensitivity
        );

    if (FMath::IsNearlyEqual(
        GamepadSensitivity,
        SnappedSensitivity
    ))
    {
        return;
    }

    GamepadSensitivity = SnappedSensitivity;

    SavePlayerSettings();
}

float ATRWTitlePlayerController::StepGamepadSensitivity(
    int32 Direction
)
{
    if (Direction == 0)
    {
        return GamepadSensitivity;
    }

    const int32 CurrentIndex =
        FindNearestSensitivityIndex(
            GamepadSensitivity
        );

    const int32 NewIndex =
        FMath::Clamp(
            CurrentIndex +
                (Direction > 0 ? 1 : -1),
            0,
            SensitivityOptionCount - 1
        );

    GamepadSensitivity =
        SensitivityOptions[NewIndex];

    SavePlayerSettings();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Gamepad sensitivity changed to %.2f"
        ),
        GamepadSensitivity
    );

    return GamepadSensitivity;
}

void ATRWTitlePlayerController::SetMotionBlurEnabled(
    bool bNewMotionBlurEnabled
)
{
    if (bMotionBlurEnabled == bNewMotionBlurEnabled)
    {
        return;
    }

    bMotionBlurEnabled = bNewMotionBlurEnabled;

    ApplyMotionBlurSetting();
    SavePlayerSettings();
}

void ATRWTitlePlayerController::ApplyMotionBlurSetting()
{
    IConsoleVariable* MotionBlurQuality =
        IConsoleManager::Get().FindConsoleVariable(
            TEXT("r.MotionBlurQuality")
        );

    if (!MotionBlurQuality)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Warning,
            TEXT(
                "r.MotionBlurQuality console variable was not found."
            )
        );

        return;
    }

    MotionBlurQuality->Set(
        bMotionBlurEnabled ? 4 : 0,
        ECVF_SetByGameOverride,
        NAME_None
    );

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Motion blur changed to %s"
        ),
        bMotionBlurEnabled ? TEXT("ON") : TEXT("OFF")
    );
}

void ATRWTitlePlayerController::ApplyLookInput(
    UObject* WorldContextObject,
    FVector2D RawLookInput
)
{
    if (!WorldContextObject)
    {
        return;
    }

    ATRWTitlePlayerController* PlayerController =
        Cast<ATRWTitlePlayerController>(
            UGameplayStatics::GetPlayerController(
                WorldContextObject,
                0
            )
        );

    if (!PlayerController)
    {
        return;
    }

    APawn* ControlledPawn =
        PlayerController->GetPawn();

    if (!ControlledPawn)
    {
        return;
    }

    FVector2D AdjustedLookInput =
        RawLookInput;

    if (PlayerController->bLastLookInputWasGamepad)
    {
        AdjustedLookInput *=
            PlayerController->GamepadSensitivity;
    }
    else
    {
        AdjustedLookInput *=
            PlayerController->MouseSensitivity;
    }

    if (PlayerController->bInvertXAxis)
    {
        AdjustedLookInput.X *= -1.0f;
    }

    if (PlayerController->bInvertYAxis)
    {
        AdjustedLookInput.Y *= -1.0f;
    }

    ControlledPawn->AddControllerYawInput(
        AdjustedLookInput.X
    );

    ControlledPawn->AddControllerPitchInput(
        AdjustedLookInput.Y
    );
}

void ATRWTitlePlayerController::LoadPlayerSettings()
{
    static const FString SettingsSlotName =
        TEXT("TRWPlayerSettings");

    constexpr int32 SettingsUserIndex = 0;

    SettingsSaveGame =
        Cast<UTRWSettingsSaveGame>(
            UGameplayStatics::LoadGameFromSlot(
                SettingsSlotName,
                SettingsUserIndex
            )
        );

    if (!SettingsSaveGame)
    {
        SettingsSaveGame =
            Cast<UTRWSettingsSaveGame>(
                UGameplayStatics::CreateSaveGameObject(
                    UTRWSettingsSaveGame::StaticClass()
                )
            );
    }

    if (!SettingsSaveGame)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT("Failed to create player settings save data.")
        );

        return;
    }

    bInvertXAxis =
        SettingsSaveGame->bInvertXAxis;

    bInvertYAxis =
        SettingsSaveGame->bInvertYAxis;

    MouseSensitivity =
        SnapSensitivity(
            SettingsSaveGame->MouseSensitivity
        );

    GamepadSensitivity =
        SnapSensitivity(
            SettingsSaveGame->GamepadSensitivity
        );

    bMotionBlurEnabled =
        SettingsSaveGame->bMotionBlurEnabled;

    SettingsSaveGame->MouseSensitivity =
        MouseSensitivity;

    SettingsSaveGame->GamepadSensitivity =
        GamepadSensitivity;

    SettingsSaveGame->bMotionBlurEnabled =
        bMotionBlurEnabled;

    ApplyMotionBlurSetting();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Player settings loaded. InvertX=%s InvertY=%s MouseSensitivity=%.2f GamepadSensitivity=%.2f MotionBlur=%s"
        ),
        bInvertXAxis ? TEXT("true") : TEXT("false"),
        bInvertYAxis ? TEXT("true") : TEXT("false"),
        MouseSensitivity,
        GamepadSensitivity,
        bMotionBlurEnabled ? TEXT("ON") : TEXT("OFF")
    );
}

void ATRWTitlePlayerController::SavePlayerSettings()
{
    static const FString SettingsSlotName =
        TEXT("TRWPlayerSettings");

    constexpr int32 SettingsUserIndex = 0;

    if (!SettingsSaveGame)
    {
        SettingsSaveGame =
            Cast<UTRWSettingsSaveGame>(
                UGameplayStatics::CreateSaveGameObject(
                    UTRWSettingsSaveGame::StaticClass()
                )
            );
    }

    if (!SettingsSaveGame)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT("Failed to create player settings save data.")
        );

        return;
    }

    SettingsSaveGame->bInvertXAxis =
        bInvertXAxis;

    SettingsSaveGame->bInvertYAxis =
        bInvertYAxis;

    SettingsSaveGame->MouseSensitivity =
        MouseSensitivity;

    SettingsSaveGame->GamepadSensitivity =
        GamepadSensitivity;

    SettingsSaveGame->bMotionBlurEnabled =
        bMotionBlurEnabled;

    const bool bSaved =
        UGameplayStatics::SaveGameToSlot(
            SettingsSaveGame,
            SettingsSlotName,
            SettingsUserIndex
        );

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Player settings saved: %s"
        ),
        bSaved ? TEXT("true") : TEXT("false")
    );
}

void ATRWTitlePlayerController::
HandlePausePressed()
{
    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("Pause key pressed.")
    );

    if (!IsLocalController())
    {
        return;
    }

    if (IsTitleMenuVisible() && !bTitleSettingsOpen)
    {
        return;
    }

    if (
        PauseMenuWidget &&
        PauseMenuWidget->IsInViewport()
    )
    {
        ResumeGame();
        return;
    }

    if (UGameplayStatics::IsGamePaused(this))
    {
        ResumeGame();
        return;
    }

    ShowPauseMenu();
}

void ATRWTitlePlayerController::
ShowPauseMenu()
{
    if (!EnsurePauseMenuClassLoaded())
    {
        return;
    }

    if (!PauseMenuWidget)
    {
        PauseMenuWidget =
            CreateWidget<UTRWPauseMenuWidget>(
                this,
                PauseMenuWidgetClass
            );
    }

    if (!PauseMenuWidget)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT(
                "Failed to create WBP_PauseMenu."
            )
        );

        return;
    }

    if (!PauseMenuWidget->IsInViewport())
    {
        PauseMenuWidget->AddToViewport(
            200
        );
    }

    FlushPressedKeys();

    UGameplayStatics::SetGamePaused(
        this,
        true
    );

    bGamepadDetected =
        HasConnectedGamepad();

    PauseMenuWidget->ResetTitleSettingsContext();
    ApplyMenuInputDeviceState();
    PauseMenuWidget->FocusDefaultButton();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT(
            "Pause menu opened. Gamepad=%s CursorVisible=%s"
        ),
        bGamepadDetected ? TEXT("true") : TEXT("false"),
        bShowMouseCursor ? TEXT("true") : TEXT("false")
    );
}

void ATRWTitlePlayerController::OpenTitleSettings()
{
    if (!IsLocalController() || !IsTitleMenuVisible() || bTitleSettingsOpen)
    {
        return;
    }
    ShowPauseMenu();
    if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
    {
        bTitleSettingsOpen = true;
        TitleMenuWidget->SetVisibility(ESlateVisibility::Hidden);
        PauseMenuWidget->OpenTitleSettings();
        UE_LOG(LogTRWTitlePlayerController, Display, TEXT("Title settings opened."));
    }
}

void ATRWTitlePlayerController::ResumeGame()
{
    if (!IsLocalController())
    {
        return;
    }

    UGameplayStatics::SetGamePaused(
        this,
        false
    );

    if (PauseMenuWidget)
    {
        PauseMenuWidget->RemoveFromParent();
    }

    FlushPressedKeys();

    if (bTitleSettingsOpen && TitleMenuWidget)
    {
        bTitleSettingsOpen = false;
        TitleMenuWidget->SetVisibility(ESlateVisibility::Visible);
        FInputModeUIOnly TitleInputMode;
        TitleInputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(TitleInputMode);
        ApplyMenuInputDeviceState();
        TitleMenuWidget->FocusSettingsButton();
        UE_LOG(LogTRWTitlePlayerController, Display, TEXT("Returned to title from settings."));
        return;
    }

    FInputModeGameOnly InputMode;

    SetInputMode(
        InputMode
    );

    ApplyGameplayCursorPolicy(this);

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("Game resumed.")
    );
}

void ATRWTitlePlayerController::ReturnToTitle()
{
    if (!IsLocalController())
    {
        return;
    }

    UGameplayStatics::SetGamePaused(
        this,
        false
    );

    if (PauseMenuWidget)
    {
        PauseMenuWidget->RemoveFromParent();
    }

    if (UGameInstance* GameInstance = GetGameInstance())
    {
        if (UTRWProgressSubsystem* ProgressSubsystem = GameInstance->GetSubsystem<UTRWProgressSubsystem>())
        {
            ProgressSubsystem->ResetProgress();
        }

        if (UTRWRewindSubsystem* RewindSubsystem = GameInstance->GetSubsystem<UTRWRewindSubsystem>())
        {
            RewindSubsystem->ResetRecordingState();
        }

        if (UTRWRouteHistorySubsystem* RouteHistorySubsystem = GameInstance->GetSubsystem<UTRWRouteHistorySubsystem>())
        {
            RouteHistorySubsystem->ResetRouteHistory();
        }
    }

    FlushPressedKeys();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("Returning to title.")
    );

    UGameplayStatics::OpenLevel(
        this,
        FName(TEXT("L_Game"))
    );
}

void ATRWTitlePlayerController::
RefreshConnectedGamepadState()
{
    const bool bNewGamepadDetected =
        HasConnectedGamepad();

    if (bGamepadDetected == bNewGamepadDetected)
    {
        return;
    }

    bGamepadDetected = bNewGamepadDetected;

    ApplyMenuInputDeviceState();

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("Gamepad attached state changed: %s"),
        bGamepadDetected ? TEXT("true") : TEXT("false")
    );

    if (bGamepadDetected)
    {
        if (IsTitleMenuVisible() && TitleMenuWidget && !bTitleSettingsOpen)
        {
            TitleMenuWidget->FocusDefaultButton();
        }
        else if (
            PauseMenuWidget &&
            PauseMenuWidget->IsInViewport()
        )
        {
            PauseMenuWidget->FocusDefaultButton();
        }
    }
}

bool ATRWTitlePlayerController::IsGamepadConnected()
{
    if (
        FSlateApplication::IsInitialized() &&
        FSlateApplication::Get().IsGamepadAttached()
    )
    {
        return true;
    }

    if (!GEngine)
    {
        return false;
    }

    UInputDeviceSubsystem* InputDeviceSubsystem =
        GEngine->GetEngineSubsystem<
            UInputDeviceSubsystem
        >();

    if (!InputDeviceSubsystem)
    {
        return false;
    }

    TArray<FInputDeviceId> ConnectedInputDevices;

    UInputDeviceLibrary::GetAllConnectedInputDevices(
        ConnectedInputDevices
    );

    for (const FInputDeviceId& InputDeviceId :
        ConnectedInputDevices)
    {
        const FHardwareDeviceIdentifier HardwareDevice =
            InputDeviceSubsystem->
                GetInputDeviceHardwareIdentifier(
                    InputDeviceId
                );

        if (
            HardwareDevice.PrimaryDeviceType ==
                EHardwareDevicePrimaryType::Gamepad ||
            HardwareDevice.HasAnySupportedFeatures(
                EHardwareDeviceSupportedFeatures::Gamepad
            )
        )
        {
            return true;
        }
    }

    return false;
}

void ATRWTitlePlayerController::EnsureCustomCursorWidget()
{
    if (!IsLocalController())
    {
        return;
    }

    if (!CursorWidgetClass)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Warning,
            TEXT(
                "WBP_CursorDot could not be found "
                "at /Game/UI/WBP_CursorDot."
            )
        );

        return;
    }

    if (!CursorWidget)
    {
        CursorWidget =
            CreateWidget<UUserWidget>(
                this,
                CursorWidgetClass
            );
    }

    if (!CursorWidget)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT(
                "Failed to create WBP_CursorDot."
            )
        );

        return;
    }

    SetMouseCursorWidget(
        EMouseCursor::Default,
        CursorWidget
    );
}

void ATRWTitlePlayerController::ApplyUICursorPolicy(
    APlayerController* PlayerController
)
{
    if (!PlayerController)
    {
        return;
    }

    const bool bUseGamepad =
        IsGamepadConnected();

    PlayerController->bShowMouseCursor =
        !bUseGamepad;

    PlayerController->bEnableClickEvents =
        !bUseGamepad;

    PlayerController->bEnableMouseOverEvents =
        !bUseGamepad;

    PlayerController->DefaultMouseCursor =
        bUseGamepad
        ? EMouseCursor::None
        : EMouseCursor::Default;

    PlayerController->CurrentMouseCursor =
        bUseGamepad
        ? EMouseCursor::None
        : EMouseCursor::Default;

    if (ATRWTitlePlayerController* TRWController =
        Cast<ATRWTitlePlayerController>(
            PlayerController
        ))
    {
        TRWController->bGamepadDetected =
            bUseGamepad;

        if (!bUseGamepad)
        {
            TRWController->EnsureCustomCursorWidget();
        }
    }
}

void ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
    APlayerController* PlayerController
)
{
    if (!PlayerController)
    {
        return;
    }

    PlayerController->bShowMouseCursor = false;
    PlayerController->bEnableClickEvents = false;
    PlayerController->bEnableMouseOverEvents = false;
    PlayerController->DefaultMouseCursor =
        EMouseCursor::None;
    PlayerController->CurrentMouseCursor =
        EMouseCursor::None;
}

bool ATRWTitlePlayerController::
HasConnectedGamepad() const
{
    return IsGamepadConnected();
}

void ATRWTitlePlayerController::
ApplyMenuInputDeviceState()
{
    const bool bTitleVisible =
        IsTitleMenuVisible();

    const bool bPauseVisible =
        PauseMenuWidget &&
        PauseMenuWidget->IsInViewport();

    if (!bTitleVisible && !bPauseVisible)
    {
        return;
    }

    if (bPauseVisible)
    {
        if (bGamepadDetected)
        {
            FInputModeUIOnly InputMode;

            SetInputMode(
                InputMode
            );

            ApplyGameplayCursorPolicy(
                this
            );
        }
        else
        {
            FInputModeGameAndUI InputMode;

            InputMode.SetLockMouseToViewportBehavior(
                EMouseLockMode::DoNotLock
            );

            InputMode.SetHideCursorDuringCapture(
                false
            );

            SetInputMode(
                InputMode
            );

            ApplyUICursorPolicy(
                this
            );
        }

        return;
    }

    ApplyUICursorPolicy(
        this
    );
}

bool ATRWTitlePlayerController::
EnsurePauseMenuClassLoaded()
{
    if (PauseMenuWidgetClass)
    {
        return true;
    }

    UClass* LoadedClass =
        LoadClass<UTRWPauseMenuWidget>(
            nullptr,
            TEXT(
                "/Game/UI/WBP_PauseMenu."
                "WBP_PauseMenu_C"
            )
        );

    if (!LoadedClass)
    {
        UE_LOG(
            LogTRWTitlePlayerController,
            Error,
            TEXT(
                "WBP_PauseMenu could not be loaded "
                "from /Game/UI/WBP_PauseMenu."
            )
        );

        return false;
    }

    PauseMenuWidgetClass = LoadedClass;

    UE_LOG(
        LogTRWTitlePlayerController,
        Display,
        TEXT("WBP_PauseMenu loaded successfully.")
    );

    return true;
}

bool ATRWTitlePlayerController::
IsTitleMenuVisible() const
{
    return
        TitleMenuWidget &&
        TitleMenuWidget->IsInViewport();
}

bool ATRWTitlePlayerController::
ShouldShowTitleMenu() const
{
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(
            this,
            true
        );

    return CurrentLevelName.Equals(
        TEXT("L_Game"),
        ESearchCase::CaseSensitive
    );
}
