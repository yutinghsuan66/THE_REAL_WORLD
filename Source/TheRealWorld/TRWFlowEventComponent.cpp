#include "TRWFlowEventComponent.h"

#include "TRWMessageWidget.h"
#include "TRWProgressSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWFlowEvent,
    Log,
    All
);

UTRWFlowEventComponent::UTRWFlowEventComponent()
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

bool UTRWFlowEventComponent::TryActivate()
{
    UTRWProgressSubsystem* ProgressSubsystem =
        GetProgressSubsystem();

    if (!ProgressSubsystem)
    {
        UE_LOG(
            LogTRWFlowEvent,
            Warning,
            TEXT(
                "Progress subsystem is unavailable on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (bTransitionInProgress)
    {
        UE_LOG(
            LogTRWFlowEvent,
            Verbose,
            TEXT(
                "A level transition is already active on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (bTriggerOnce && bHasActivated)
    {
        UE_LOG(
            LogTRWFlowEvent,
            Verbose,
            TEXT(
                "Flow event has already activated on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!RequiredTags.IsEmpty() &&
        !ProgressSubsystem->HasAllProgressTags(
            RequiredTags
        ))
    {
        UE_LOG(
            LogTRWFlowEvent,
            Display,
            TEXT(
                "Flow event is missing required tags on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (!BlockedTags.IsEmpty() &&
        ProgressSubsystem->HasAnyProgressTags(
            BlockedTags
        ))
    {
        UE_LOG(
            LogTRWFlowEvent,
            Display,
            TEXT(
                "Flow event is blocked on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (bUseLevelTransition &&
        DestinationLevelName.IsNone())
    {
        UE_LOG(
            LogTRWFlowEvent,
            Error,
            TEXT(
                "DestinationLevelName is empty on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return false;
    }

    if (bUseLevelTransition)
    {
        APlayerController* PlayerController =
            UGameplayStatics::GetPlayerController(
                this,
                0
            );

        if (!PlayerController ||
            !PlayerController->IsLocalController())
        {
            UE_LOG(
                LogTRWFlowEvent,
                Error,
                TEXT(
                    "Local player controller is unavailable "
                    "on actor: %s"
                ),
                *GetNameSafe(GetOwner())
            );

            return false;
        }

        if (!TransitionMessages.IsEmpty() &&
            !MessageWidgetClass)
        {
            UE_LOG(
                LogTRWFlowEvent,
                Error,
                TEXT(
                    "WBP_Message could not be found "
                    "at /Game/UI/WBP_Message."
                )
            );

            return false;
        }
    }

    TArray<FGameplayTag> GrantedTagArray;

    GrantedTags.GetGameplayTagArray(
        GrantedTagArray
    );

    for (const FGameplayTag& GrantedTag :
        GrantedTagArray)
    {
        ProgressSubsystem->AddProgressTag(
            GrantedTag
        );
    }

    bHasActivated = true;

    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Flow event activated on actor: %s"
        ),
        *GetNameSafe(GetOwner())
    );

    OnFlowEventActivated.Broadcast();

    if (bUseLevelTransition)
    {
        BeginLevelTransition();
    }

    return true;
}

bool UTRWFlowEventComponent::CanActivate() const
{
    const UTRWProgressSubsystem*
        ProgressSubsystem =
        GetProgressSubsystem();

    if (!ProgressSubsystem)
    {
        return false;
    }

    if (bTransitionInProgress)
    {
        return false;
    }

    if (bTriggerOnce && bHasActivated)
    {
        return false;
    }

    if (!RequiredTags.IsEmpty() &&
        !ProgressSubsystem->HasAllProgressTags(
            RequiredTags
        ))
    {
        return false;
    }

    if (!BlockedTags.IsEmpty() &&
        ProgressSubsystem->HasAnyProgressTags(
            BlockedTags
        ))
    {
        return false;
    }

    if (bUseLevelTransition &&
        DestinationLevelName.IsNone())
    {
        return false;
    }

    if (bUseLevelTransition &&
        !TransitionMessages.IsEmpty() &&
        !MessageWidgetClass)
    {
        return false;
    }

    return true;
}

bool UTRWFlowEventComponent::HasActivated() const
{
    return bHasActivated;
}

void UTRWFlowEventComponent::BeginLevelTransition()
{
    if (bTransitionInProgress)
    {
        return;
    }

    TransitionPlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    if (!TransitionPlayerController)
    {
        UE_LOG(
            LogTRWFlowEvent,
            Error,
            TEXT(
                "Cannot begin level transition because "
                "the player controller is unavailable."
            )
        );

        return;
    }

    bTransitionInProgress = true;

    TransitionPlayerController->
        FlushPressedKeys();

    TransitionPlayerController->
        SetIgnoreMoveInput(
            true
        );

    TransitionPlayerController->
        SetIgnoreLookInput(
            true
        );

    TransitionPlayerController->
        bShowMouseCursor = false;

    TransitionPlayerController->
        bEnableClickEvents = false;

    TransitionPlayerController->
        bEnableMouseOverEvents = false;

    FInputModeGameOnly InputMode;

    TransitionPlayerController->
        SetInputMode(
            InputMode
        );

    const float SafeFadeDuration =
        FMath::Max(
            0.0f,
            TransitionFadeDuration
        );

    if (TransitionPlayerController->
        PlayerCameraManager)
    {
        TransitionPlayerController->
            PlayerCameraManager->
            StartCameraFade(
                0.0f,
                1.0f,
                SafeFadeDuration,
                FLinearColor::Black,
                false,
                true
            );
    }

    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Starting level transition fade on actor: %s"
        ),
        *GetNameSafe(GetOwner())
    );

    if (SafeFadeDuration <= 0.0f)
    {
        HandleTransitionFadeOutComplete();
        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    World->GetTimerManager().SetTimer(
        TransitionFadeTimerHandle,
        this,
        &UTRWFlowEventComponent::
        HandleTransitionFadeOutComplete,
        SafeFadeDuration,
        false
    );
}

void UTRWFlowEventComponent::
HandleTransitionFadeOutComplete()
{
    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Level transition fade completed on actor: %s"
        ),
        *GetNameSafe(GetOwner())
    );

    if (TransitionMessages.IsEmpty())
    {
        OpenDestinationLevel();
        return;
    }

    CurrentTransitionMessageIndex = 0;

    ShowCurrentTransitionMessage();
}

void UTRWFlowEventComponent::
ShowCurrentTransitionMessage()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    if (!TransitionMessages.IsValidIndex(
        CurrentTransitionMessageIndex
    ))
    {
        OpenDestinationLevel();
        return;
    }

    ActiveTransitionMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            TransitionPlayerController,
            MessageWidgetClass
        );

    if (!ActiveTransitionMessageWidget)
    {
        UE_LOG(
            LogTRWFlowEvent,
            Error,
            TEXT(
                "Failed to create the transition "
                "message widget."
            )
        );

        return;
    }

    ActiveTransitionMessageWidget->
        SetMessageText(
            TransitionMessages[
                CurrentTransitionMessageIndex
            ]
        );

    ActiveTransitionMessageWidget->
        SetMessageScale(
            TransitionMessageScale
        );

    FSimpleDelegate CloseCallback;

    CloseCallback.BindUObject(
        this,
        &UTRWFlowEventComponent::
        HandleTransitionMessageClosed
    );

    ActiveTransitionMessageWidget->
        SetNativeCloseCallback(
            CloseCallback
        );

    ActiveTransitionMessageWidget->
        AddToViewport(
            250
        );

    if (TransitionMessageOpenSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            TransitionMessageOpenSound,
            TransitionMessageSoundVolume,
            TransitionMessageSoundPitch
        );
    }

    ConfigureTransitionMessageInput();

    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Showing transition message %d of %d "
            "on actor: %s"
        ),
        CurrentTransitionMessageIndex + 1,
        TransitionMessages.Num(),
        *GetNameSafe(GetOwner())
    );
}

void UTRWFlowEventComponent::
HandleTransitionMessageClosed()
{
    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Transition message closed. "
            "Current index: %d"
        ),
        CurrentTransitionMessageIndex
    );

    ActiveTransitionMessageWidget = nullptr;

    ++CurrentTransitionMessageIndex;

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    if (TransitionMessages.IsValidIndex(
        CurrentTransitionMessageIndex
    ))
    {
        FTimerDelegate NextMessageDelegate;

        NextMessageDelegate.BindUObject(
            this,
            &UTRWFlowEventComponent::
            ShowCurrentTransitionMessage
        );

        World->GetTimerManager().
            SetTimerForNextTick(
                NextMessageDelegate
            );

        return;
    }

    FTimerDelegate OpenLevelDelegate;

    OpenLevelDelegate.BindUObject(
        this,
        &UTRWFlowEventComponent::
        OpenDestinationLevel
    );

    World->GetTimerManager().
        SetTimerForNextTick(
            OpenLevelDelegate
        );
}

void UTRWFlowEventComponent::
ConfigureTransitionMessageInput()
{
    if (!TransitionPlayerController ||
        !ActiveTransitionMessageWidget)
    {
        return;
    }

    TransitionPlayerController->
        FlushPressedKeys();

    TransitionPlayerController->
        bShowMouseCursor = true;

    TransitionPlayerController->
        bEnableClickEvents = true;

    TransitionPlayerController->
        bEnableMouseOverEvents = true;

    FInputModeUIOnly InputMode;

    UWidget* FocusWidget =
        ActiveTransitionMessageWidget->
        GetPreferredFocusWidget();

    if (FocusWidget)
    {
        InputMode.SetWidgetToFocus(
            FocusWidget->TakeWidget()
        );
    }

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    TransitionPlayerController->
        SetInputMode(
            InputMode
        );

    ActiveTransitionMessageWidget->
        FocusCloseButton();
}

void UTRWFlowEventComponent::
OpenDestinationLevel()
{
    if (DestinationLevelName.IsNone())
    {
        UE_LOG(
            LogTRWFlowEvent,
            Error,
            TEXT(
                "Cannot open the destination level "
                "because DestinationLevelName is empty."
            )
        );

        return;
    }

    if (ActiveTransitionMessageWidget)
    {
        ActiveTransitionMessageWidget->
            ClearNativeCloseCallback();

        ActiveTransitionMessageWidget->
            RemoveFromParent();

        ActiveTransitionMessageWidget = nullptr;
    }

    UE_LOG(
        LogTRWFlowEvent,
        Display,
        TEXT(
            "Opening destination level: %s"
        ),
        *DestinationLevelName.ToString()
    );

    UGameplayStatics::OpenLevel(
        this,
        DestinationLevelName
    );
}

UTRWProgressSubsystem*
UTRWFlowEventComponent::
GetProgressSubsystem() const
{
    const UWorld* World = GetWorld();

    if (!World)
    {
        return nullptr;
    }

    UGameInstance* GameInstance =
        World->GetGameInstance();

    if (!GameInstance)
    {
        return nullptr;
    }

    return GameInstance->GetSubsystem<
        UTRWProgressSubsystem
    >();
}