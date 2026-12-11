#include "TRWHorrorTransitionComponent.h"

#include "TRWMessageWidget.h"
#include "TRWCollectedItemsWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "TRWTitlePlayerController.h"
#include "TRWLocalizationSubsystem.h"
#include "TRWRewindSubsystem.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    void SetComputerTransitionInventoryHidden(APlayerController* Controller, bool bHidden)
    {
        if (!Controller) return;

        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
            Controller, Widgets, UTRWCollectedItemsWidget::StaticClass(), true);
        for (UUserWidget* Widget : Widgets)
        {
            if (Widget->GetOwningPlayer() == Controller)
            {
                CastChecked<UTRWCollectedItemsWidget>(Widget)->SetComputerTransitionActive(bHidden);
            }
        }
    }
}

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWHorrorTransition,
    Log,
    All
);

UTRWHorrorTransitionComponent::
UTRWHorrorTransitionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    static ConstructorHelpers::FClassFinder<
        UTRWMessageWidget
    > MessageWidgetClassFinder(
        TEXT("/Game/UI/WBP_Message")
    );

    if (MessageWidgetClassFinder.Succeeded())
    {
        MessageWidgetClass =
            MessageWidgetClassFinder.Class;
    }
}

void UTRWHorrorTransitionComponent::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(
        LogTRWHorrorTransition,
        Display,
        TEXT(
            "Horror transition ready on actor: %s"
        ),
        *GetNameSafe(GetOwner())
    );
}

void UTRWHorrorTransitionComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    UWorld* World = GetWorld();

    if (World)
    {
        World->GetTimerManager().ClearTimer(
            FadeTimerHandle
        );

        World->GetTimerManager().ClearTimer(
            BurstSpawnTimerHandle
        );

        World->GetTimerManager().ClearTimer(
            BurstHoldTimerHandle
        );
    }

    ClearSingleMessage();
    ClearPairMessages();
    ClearBurstMessages();

    if (bTransitionInProgress && EndPlayReason == EEndPlayReason::Destroyed)
    {
        SetComputerTransitionInventoryHidden(TransitionPlayerController, false);
    }

    Super::EndPlay(EndPlayReason);
}

void UTRWHorrorTransitionComponent::StartTransition()
{
    UE_LOG(
        LogTRWHorrorTransition,
        Display,
        TEXT(
            "StartTransition called on actor: %s"
        ),
        *GetNameSafe(GetOwner())
    );

    if (bTransitionInProgress)
    {
        return;
    }

    if (DestinationLevelName.IsNone())
    {
        UE_LOG(
            LogTRWHorrorTransition,
            Error,
            TEXT(
                "DestinationLevelName is empty on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return;
    }

    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTRWHorrorTransition,
            Error,
            TEXT(
                "MessageWidgetClass is not set on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return;
    }

    TransitionPlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    if (!TransitionPlayerController ||
        !TransitionPlayerController->IsLocalController())
    {
        UE_LOG(
            LogTRWHorrorTransition,
            Error,
            TEXT(
                "A local player controller is unavailable on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return;
    }

    UWorld* World = GetWorld();

    UGameInstance* GameInstance =
        World
        ? World->GetGameInstance()
        : nullptr;

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >()
        : nullptr;

    if (!TransitionTextName.IsNone() &&
        LocalizationSubsystem)
    {
        ResolvedTransitionMessage =
            LocalizationSubsystem->GetLocalizedText(
                TransitionTextName
            );

        UE_LOG(
            LogTRWHorrorTransition,
            Display,
            TEXT(
                "Resolved transition text. Key: %s, Text: %s"
            ),
            *TransitionTextName.ToString(),
            *ResolvedTransitionMessage.ToString()
        );
    }
    else
    {
        UE_LOG(
            LogTRWHorrorTransition,
            Warning,
            TEXT(
                "Transition text is not configured on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        ResolvedTransitionMessage =
            FText::FromString(
                TEXT("Message")
            );
    }

    bTransitionInProgress = true;
    SetComputerTransitionInventoryHidden(TransitionPlayerController, true);

    UTRWRewindSubsystem* RewindSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWRewindSubsystem
        >()
        : nullptr;

    if (RewindSubsystem)
    {
        RewindSubsystem->FreezeRecording();
    }

    TransitionPlayerController->FlushPressedKeys();
    TransitionPlayerController->SetIgnoreMoveInput(true);
    TransitionPlayerController->SetIgnoreLookInput(true);
    FInputModeGameOnly InputMode;
    TransitionPlayerController->SetInputMode(InputMode);

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        TransitionPlayerController
    );

    const float SafeFadeDuration =
        FMath::Max(0.0f, FadeDuration);

    if (TransitionPlayerController->PlayerCameraManager)
    {
        TransitionPlayerController->
            PlayerCameraManager->StartCameraFade(
                0.0f,
                1.0f,
                SafeFadeDuration,
                FLinearColor::Black,
                false,
                true
            );
    }

    if (SafeFadeDuration <= 0.0f)
    {
        HandleFadeOutComplete();
        return;
    }

    if (!World)
    {
        return;
    }

    World->GetTimerManager().SetTimer(
        FadeTimerHandle,
        this,
        &UTRWHorrorTransitionComponent::
            HandleFadeOutComplete,
        SafeFadeDuration,
        false
    );
}

void UTRWHorrorTransitionComponent::
HandleFadeOutComplete()
{
    ShowSingleMessage();
}

void UTRWHorrorTransitionComponent::ShowSingleMessage()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    ClearSingleMessage();

    SingleMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            TransitionPlayerController,
            MessageWidgetClass
        );

    if (!SingleMessageWidget)
    {
        return;
    }

    SingleMessageWidget->SetMessageText(
        ResolvedTransitionMessage
    );

    SingleMessageWidget->SetMessageScale(
        MessageScale
    );

    SingleMessageWidget->SetMessageOffset(
        FVector2D::ZeroVector
    );

    SingleMessageWidget->SetMessageOpacity(1.0f);
    SingleMessageWidget->SetCloseButtonVisible(true);
    SingleMessageWidget->SetCloseInteractionEnabled(true);

    FSimpleDelegate CloseCallback;

    CloseCallback.BindUObject(
        this,
        &UTRWHorrorTransitionComponent::
            HandleSingleMessageClosed
    );

    SingleMessageWidget->SetNativeCloseCallback(
        CloseCallback
    );

    SingleMessageWidget->AddToViewport(250);
    SingleMessageWidget->SetMessageOffset(
        FVector2D::ZeroVector
    );

    PlayOpenSound();
    ConfigureUIInput(SingleMessageWidget);
}

void UTRWHorrorTransitionComponent::
HandleSingleMessageClosed()
{
    SingleMessageWidget = nullptr;

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    FTimerDelegate PairDelegate;

    PairDelegate.BindUObject(
        this,
        &UTRWHorrorTransitionComponent::
            ShowMessagePair
    );

    World->GetTimerManager().SetTimerForNextTick(
        PairDelegate
    );
}

void UTRWHorrorTransitionComponent::ShowMessagePair()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    ClearPairMessages();

    for (int32 Index = 0; Index < 2; ++Index)
    {
        UTRWMessageWidget* MessageWidget =
            CreateWidget<UTRWMessageWidget>(
                TransitionPlayerController,
                MessageWidgetClass
            );

        if (!MessageWidget)
        {
            continue;
        }

        MessageWidget->SetMessageText(
            ResolvedTransitionMessage
        );

        MessageWidget->SetMessageScale(
            MessageScale
        );

        MessageWidget->SetMessageOpacity(1.0f);
        MessageWidget->SetCloseButtonVisible(true);
        MessageWidget->SetCloseInteractionEnabled(true);

        FSimpleDelegate CloseCallback;

        CloseCallback.BindUObject(
            this,
            &UTRWHorrorTransitionComponent::
                HandlePairMessageClosed
        );

        MessageWidget->SetNativeCloseCallback(
            CloseCallback
        );

        MessageWidget->AddToViewport(250 + Index);

        const bool bBackMessage = Index == 0;

        MessageWidget->SetMessageOffset(
            bBackMessage
                ? PairMessageOffset
                : FVector2D::ZeroVector
        );

        PairMessageWidgets.Add(MessageWidget);

        PlayOpenSound();
    }

    if (PairMessageWidgets.IsEmpty())
    {
        BeginBurst();
        return;
    }

    ConfigureUIInput(PairMessageWidgets.Last().Get());
}

void UTRWHorrorTransitionComponent::
HandlePairMessageClosed()
{
    PairMessageWidgets.RemoveAll(
        [](
            const TObjectPtr<UTRWMessageWidget>& Widget
        )
        {
            return !Widget || !Widget->IsInViewport();
        }
    );

    if (!PairMessageWidgets.IsEmpty())
    {
        ConfigureUIInput(
            PairMessageWidgets.Last().Get()
        );

        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    FTimerDelegate BurstDelegate;

    BurstDelegate.BindUObject(
        this,
        &UTRWHorrorTransitionComponent::
            BeginBurst
    );

    World->GetTimerManager().SetTimerForNextTick(
        BurstDelegate
    );
}

void UTRWHorrorTransitionComponent::BeginBurst()
{
    ClearBurstMessages();
    SpawnedBurstMessageCount = 0;

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    const float SafeInterval =
        FMath::Max(0.01f, BurstMessageInterval);

    World->GetTimerManager().SetTimer(
        BurstSpawnTimerHandle,
        this,
        &UTRWHorrorTransitionComponent::
            SpawnBurstMessage,
        SafeInterval,
        true
    );

    SpawnBurstMessage();
}

void UTRWHorrorTransitionComponent::
SpawnBurstMessage()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    const int32 SafeMessageCount =
        FMath::Max(1, BurstMessageCount);

    if (SpawnedBurstMessageCount >= SafeMessageCount)
    {
        return;
    }

    UTRWMessageWidget* MessageWidget =
        CreateWidget<UTRWMessageWidget>(
            TransitionPlayerController,
            MessageWidgetClass
        );

    if (!MessageWidget)
    {
        return;
    }

    MessageWidget->SetMessageText(
        ResolvedTransitionMessage
    );

    int32 ViewportWidth = 1920;
    int32 ViewportHeight = 1080;

    TransitionPlayerController->GetViewportSize(
        ViewportWidth,
        ViewportHeight
    );

    const FVector2D RandomOffset(
        FMath::FRandRange(
            -static_cast<float>(ViewportWidth) * 0.38f,
            static_cast<float>(ViewportWidth) * 0.38f
        ),
        FMath::FRandRange(
            -static_cast<float>(ViewportHeight) * 0.32f,
            static_cast<float>(ViewportHeight) * 0.32f
        )
    );

    MessageWidget->SetMessageScale(
        MessageScale
    );

    MessageWidget->SetMessageOpacity(1.0f);
    MessageWidget->SetCloseButtonVisible(true);
    MessageWidget->SetCloseInteractionEnabled(false);

    MessageWidget->AddToViewport(
        300 + SpawnedBurstMessageCount
    );

    MessageWidget->SetMessageOffset(RandomOffset);

    BurstMessageWidgets.Add(MessageWidget);

    ++SpawnedBurstMessageCount;

    PlayOpenSound();

    if (SpawnedBurstMessageCount == 1)
    {
        ConfigureUIInput(MessageWidget);
    }

    if (SpawnedBurstMessageCount < SafeMessageCount)
    {
        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    World->GetTimerManager().ClearTimer(
        BurstSpawnTimerHandle
    );

    const float SafeHoldDuration =
        FMath::Max(0.0f, BurstHoldDuration);

    if (SafeHoldDuration <= 0.0f)
    {
        FinishBurst();
        return;
    }

    World->GetTimerManager().SetTimer(
        BurstHoldTimerHandle,
        this,
        &UTRWHorrorTransitionComponent::FinishBurst,
        SafeHoldDuration,
        false
    );
}

void UTRWHorrorTransitionComponent::FinishBurst()
{
    ClearBurstMessages();
    OpenDestinationLevel();
}

void UTRWHorrorTransitionComponent::ConfigureUIInput(
    UTRWMessageWidget* FocusWidget
)
{
    if (!TransitionPlayerController || !FocusWidget)
    {
        return;
    }

    TransitionPlayerController->FlushPressedKeys();
    FInputModeUIOnly InputMode;

    UWidget* PreferredFocusWidget =
        FocusWidget->GetPreferredFocusWidget();

    if (PreferredFocusWidget)
    {
        InputMode.SetWidgetToFocus(
            PreferredFocusWidget->TakeWidget()
        );
    }

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    TransitionPlayerController->SetInputMode(InputMode);

    ATRWTitlePlayerController::ApplyUICursorPolicy(
        TransitionPlayerController
    );

    FocusWidget->FocusCloseButton();
}

void UTRWHorrorTransitionComponent::PlayOpenSound()
{
    if (!MessageOpenSound)
    {
        return;
    }

    UGameplayStatics::PlaySound2D(
        this,
        MessageOpenSound,
        MessageSoundVolume,
        MessageSoundPitch
    );
}

void UTRWHorrorTransitionComponent::
ClearSingleMessage()
{
    if (!SingleMessageWidget)
    {
        return;
    }

    SingleMessageWidget->ClearNativeCloseCallback();
    SingleMessageWidget->RemoveFromParent();
    SingleMessageWidget = nullptr;
}

void UTRWHorrorTransitionComponent::
ClearPairMessages()
{
    for (
        UTRWMessageWidget* MessageWidget :
        PairMessageWidgets
    )
    {
        if (!MessageWidget)
        {
            continue;
        }

        MessageWidget->ClearNativeCloseCallback();
        MessageWidget->RemoveFromParent();
    }

    PairMessageWidgets.Empty();
}

void UTRWHorrorTransitionComponent::
ClearBurstMessages()
{
    UWorld* World = GetWorld();

    if (World)
    {
        World->GetTimerManager().ClearTimer(
            BurstSpawnTimerHandle
        );

        World->GetTimerManager().ClearTimer(
            BurstHoldTimerHandle
        );
    }

    for (
        UTRWMessageWidget* MessageWidget :
        BurstMessageWidgets
    )
    {
        if (!MessageWidget)
        {
            continue;
        }

        MessageWidget->ClearNativeCloseCallback();
        MessageWidget->RemoveFromParent();
    }

    BurstMessageWidgets.Empty();
    SpawnedBurstMessageCount = 0;
}

void UTRWHorrorTransitionComponent::
OpenDestinationLevel()
{
    if (DestinationLevelName.IsNone())
    {
        return;
    }

    ClearSingleMessage();
    ClearPairMessages();
    ClearBurstMessages();

    UGameplayStatics::OpenLevel(
        this,
        DestinationLevelName
    );
}
