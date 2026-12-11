#include "TRWMessageWidget.h"

#include "TRWLocalizationSubsystem.h"
#include "TRWTitlePlayerController.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/InputDeviceLibrary.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWMessageWidget,
    Log,
    All
);

void UTRWMessageWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshLocalizedText();

    if (!CloseButton)
    {
        UE_LOG(
            LogTRWMessageWidget,
            Error,
            TEXT(
                "CloseButton is not bound in WBP_Message."
            )
        );

        return;
    }

    CloseButton->OnClicked.RemoveDynamic(
        this,
        &UTRWMessageWidget::HandleCloseClicked
    );

    CloseButton->OnClicked.AddUniqueDynamic(
        this,
        &UTRWMessageWidget::HandleCloseClicked
    );

    UE_LOG(
        LogTRWMessageWidget,
        Display,
        TEXT(
            "Message widget constructed and "
            "CloseButton bound."
        )
    );
}

FReply UTRWMessageWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent
)
{
    if (InKeyEvent.GetKey() != EKeys::Enter)
    {
        return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
    }

    if (!InKeyEvent.IsRepeat() && CloseButton &&
        CloseButton->IsVisible() && CloseButton->GetIsEnabled() &&
        bCloseInteractionEnabled)
    {
        HandleCloseClicked();
    }

    return FReply::Handled();
}

FReply UTRWMessageWidget::NativeOnMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent
)
{
    FReply Reply = Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
    if (!Reply.IsEventHandled() && CloseButton &&
        CloseButton->IsVisible() && CloseButton->GetIsEnabled())
    {
        return FReply::Handled().SetUserFocus(CloseButton->TakeWidget(), EFocusCause::Mouse);
    }

    return Reply;
}

void UTRWMessageWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(
        MyGeometry,
        InDeltaTime
    );

    if (
        CloseButton &&
        CloseButton->HasAnyUserFocus()
    )
    {
        ApplyInputDeviceCursorState();
    }
}

void UTRWMessageWidget::RefreshLocalizedText()
{
    if (!MissionText)
    {
        return;
    }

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
        return;
    }

    MissionText->SetText(
        LocalizationSubsystem->GetLocalizedText(
            FName(TEXT("UI.001"))
        )
    );
}

void UTRWMessageWidget::SetMessageText(
    const FText& NewMessageText
)
{
    if (!MessageText)
    {
        UE_LOG(
            LogTRWMessageWidget,
            Error,
            TEXT(
                "MessageText is not bound in WBP_Message."
            )
        );

        return;
    }

    MessageText->SetText(
        NewMessageText
    );
}

void UTRWMessageWidget::SetMessageScale(
    float NewScale
)
{
    if (!MessagePanel)
    {
        UE_LOG(
            LogTRWMessageWidget,
            Warning,
            TEXT(
                "MessagePanel is not bound in WBP_Message."
            )
        );

        return;
    }

    const float SafeScale =
        FMath::Clamp(
            NewScale,
            0.1f,
            3.0f
        );

    MessagePanel->SetRenderTransformPivot(
        FVector2D(
            0.5f,
            0.5f
        )
    );

    MessagePanel->SetRenderScale(
        FVector2D(
            SafeScale,
            SafeScale
        )
    );
}

void UTRWMessageWidget::SetMessageOffset(
    const FVector2D& NewOffset
)
{
    SetRenderTranslation(
        NewOffset
    );
}

void UTRWMessageWidget::SetMessageOpacity(
    float NewOpacity
)
{
    if (!MessagePanel)
    {
        return;
    }

    MessagePanel->SetRenderOpacity(
        FMath::Clamp(
            NewOpacity,
            0.0f,
            1.0f
        )
    );
}

void UTRWMessageWidget::SetCloseButtonVisible(
    bool bVisible
)
{
    if (!CloseButton)
    {
        return;
    }

    CloseButton->SetVisibility(
        bVisible
        ? ESlateVisibility::Visible
        : ESlateVisibility::Collapsed
    );

    CloseButton->SetIsEnabled(
        bVisible
    );
}

void UTRWMessageWidget::SetCloseInteractionEnabled(
    bool bEnabled
)
{
    bCloseInteractionEnabled = bEnabled;

    if (CloseButton)
    {
        CloseButton->SetIsEnabled(true);
    }
}

UWidget* UTRWMessageWidget::GetPreferredFocusWidget()
{
    if (CloseButton)
    {
        return CloseButton;
    }

    return this;
}

void UTRWMessageWidget::FocusCloseButton()
{
    if (!CloseButton)
    {
        return;
    }

    APlayerController* PlayerController =
        GetOwningPlayer();

    if (PlayerController)
    {
        CloseButton->SetUserFocus(
            PlayerController
        );
    }

    CloseButton->SetKeyboardFocus();

    ApplyInputDeviceCursorState();

    UE_LOG(
        LogTRWMessageWidget,
        Display,
        TEXT(
            "Input focus assigned to CloseButton."
        )
    );
}

bool UTRWMessageWidget::HasConnectedGamepad() const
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

void UTRWMessageWidget::ApplyInputDeviceCursorState()
{
    APlayerController* PlayerController =
        GetOwningPlayer();

    if (!PlayerController)
    {
        return;
    }

    bool bUseGamepad = false;

    if (const ATRWTitlePlayerController* TRWController =
        Cast<ATRWTitlePlayerController>(PlayerController))
    {
        bUseGamepad =
            TRWController->IsGamepadDetected();
    }

    if (!bUseGamepad)
    {
        bUseGamepad =
            HasConnectedGamepad();
    }

    PlayerController->bShowMouseCursor =
        !bUseGamepad;

    PlayerController->bEnableClickEvents =
        !bUseGamepad;

    PlayerController->bEnableMouseOverEvents =
        !bUseGamepad;

    if (
        !bCursorStateInitialized ||
        bLastGamepadState != bUseGamepad
    )
    {
        bCursorStateInitialized = true;
        bLastGamepadState = bUseGamepad;

        UE_LOG(
            LogTRWMessageWidget,
            Display,
            TEXT(
                "Message cursor state: Gamepad=%s CursorVisible=%s"
            ),
            bUseGamepad ? TEXT("true") : TEXT("false"),
            PlayerController->bShowMouseCursor
                ? TEXT("true")
                : TEXT("false")
        );
    }
}

void UTRWMessageWidget::SetNativeCloseCallback(
    const FSimpleDelegate& NewCallback
)
{
    NativeCloseCallback =
        NewCallback;
}

void UTRWMessageWidget::ClearNativeCloseCallback()
{
    NativeCloseCallback.Unbind();
}

void UTRWMessageWidget::HandleCloseClicked()
{
    if (!bCloseInteractionEnabled)
    {
        UE_LOG(
            LogTRWMessageWidget,
            Verbose,
            TEXT(
                "Close interaction is disabled."
            )
        );

        return;
    }

    UE_LOG(
        LogTRWMessageWidget,
        Display,
        TEXT(
            "CloseButton clicked."
        )
    );

    FSimpleDelegate CallbackToExecute =
        NativeCloseCallback;

    NativeCloseCallback.Unbind();

    RemoveFromParent();

    OnMessageClosed.Broadcast();

    if (CallbackToExecute.IsBound())
    {
        CallbackToExecute.Execute();
    }
}
