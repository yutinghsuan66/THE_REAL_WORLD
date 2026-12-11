#include "TRWEndingSequenceComponent.h"

#include "TRWInteractableComponent.h"
#include "TRWLocalizationSubsystem.h"
#include "TRWMessageWidget.h"
#include "TRWTitlePlayerController.h"
#include "TRWRewindSubsystem.h"

#include "Blueprint/UserWidget.h"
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

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWEndingSequence,
    Log,
    All
);

UTRWEndingSequenceComponent::UTRWEndingSequenceComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    EndingTextNames.Add(
        FName(TEXT("Text.007"))
    );
    EndingTextNames.Add(
        FName(TEXT("Text.008"))
    );
    EndingTextNames.Add(
        FName(TEXT("Text.009"))
    );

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

void UTRWEndingSequenceComponent::BeginPlay()
{
    Super::BeginPlay();

    AActor* OwnerActor = GetOwner();

    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Ending component BeginPlay on actor: %s"
        ),
        *GetNameSafe(OwnerActor)
    );

    if (!OwnerActor)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Warning,
            TEXT(
                "Ending sequence component has no owner."
            )
        );

        return;
    }

    TArray<UTRWInteractableComponent*>
        FoundInteractableComponents;

    OwnerActor->GetComponents<
        UTRWInteractableComponent
    >(
        FoundInteractableComponents
    );

    for (
        UTRWInteractableComponent*
        FoundInteractableComponent :
        FoundInteractableComponents
    )
    {
        if (!IsValid(FoundInteractableComponent))
        {
            continue;
        }

        FoundInteractableComponent->SetActive(false);

        UE_LOG(
            LogTRWEndingSequence,
            Display,
            TEXT(
                "Disabled legacy ending interaction component: %s"
            ),
            *GetNameSafe(
                FoundInteractableComponent
            )
        );
    }
}

void UTRWEndingSequenceComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    UWorld* World = GetWorld();

    if (World)
    {
        World->GetTimerManager().ClearTimer(
            MessageDelayTimerHandle
        );
    }

    if (ActiveMessageWidget)
    {
        ActiveMessageWidget->
            OnMessageClosed.RemoveDynamic(
                this,
                &UTRWEndingSequenceComponent::HandleMessageClosed
            );

        ActiveMessageWidget->RemoveFromParent();
        ActiveMessageWidget = nullptr;
    }

    if (
        EndPlayReason !=
        EEndPlayReason::LevelTransition
    )
    {
        RestorePlayerInput();
    }

    Super::EndPlay(
        EndPlayReason
    );
}

void UTRWEndingSequenceComponent::
StartEndingSequenceFromBlack()
{
    if (bSequenceActive)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Warning,
            TEXT(
                "Ending sequence is already active."
            )
        );

        return;
    }

    ActivePlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    if (
        !ActivePlayerController ||
        !ActivePlayerController->
            IsLocalController()
    )
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "Ending sequence could not find "
                "a local player controller."
            )
        );

        ActivePlayerController = nullptr;
        return;
    }

    bSequenceActive = true;
    CurrentMessageIndex = 0;

    LockPlayerInput();

    if (
        ActivePlayerController->
            PlayerCameraManager
    )
    {
        ActivePlayerController->
            PlayerCameraManager->
            SetManualCameraFade(
                1.0f,
                FLinearColor::Black,
                false
            );

        UE_LOG(
            LogTRWEndingSequence,
            Display,
            TEXT(
                "Ending sequence received an already-black screen."
            )
        );
    }
    else
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "PlayerCameraManager is missing."
            )
        );
    }

    const float TotalDelay =
        FMath::Max(
            BlackScreenDelay,
            0.0f
        );

    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Ending messages will start "
            "after %.2f seconds."
        ),
        TotalDelay
    );

    UWorld* World = GetWorld();

    if (
        !World ||
        TotalDelay <= KINDA_SMALL_NUMBER
    )
    {
        BeginMessageSequence();
        return;
    }

    World->GetTimerManager().SetTimer(
        MessageDelayTimerHandle,
        this,
        &UTRWEndingSequenceComponent::BeginMessageSequence,
        TotalDelay,
        false
    );
}

void UTRWEndingSequenceComponent::
BeginMessageSequence()
{
    const int32 MessageCount =
        GetEndingMessageCount();

    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Beginning ending message sequence. "
            "Message count: %d"
        ),
        MessageCount
    );

    if (!bSequenceActive)
    {
        return;
    }

    if (
        CurrentMessageIndex < 0 ||
        CurrentMessageIndex >= MessageCount
        )
    {
        UE_LOG(
            LogTRWEndingSequence,
            Warning,
            TEXT(
                "No valid ending message was found."
            )
        );

        FinishEndingSequence();
        return;
    }

    ShowNextMessage();
}

void UTRWEndingSequenceComponent::
ShowNextMessage()
{
    if (!bSequenceActive)
    {
        return;
    }

    const int32 MessageCount =
        GetEndingMessageCount();

    if (
        CurrentMessageIndex < 0 ||
        CurrentMessageIndex >= MessageCount
        )
    {
        FinishEndingSequence();
        return;
    }

    if (!ShowCurrentMessage())
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "Failed to show the current "
                "ending message."
            )
        );

        FinishEndingSequence();
    }
}

bool UTRWEndingSequenceComponent::
ShowCurrentMessage()
{
    if (ActiveMessageWidget)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Warning,
            TEXT(
                "An ending message widget "
                "is already active."
            )
        );

        return false;
    }

    const int32 MessageCount =
        GetEndingMessageCount();

    if (
        CurrentMessageIndex < 0 ||
        CurrentMessageIndex >= MessageCount
        )
    {
        return false;
    }

    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "WBP_Message could not be found at "
                "/Game/UI/WBP_Message."
            )
        );

        return false;
    }

    if (!ActivePlayerController)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "Active player controller is missing."
            )
        );

        return false;
    }

    FText CurrentMessage;

    if (!GetEndingMessageText(
        CurrentMessageIndex,
        CurrentMessage
    ))
    {
        return false;
    }

    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Creating ending message %d of %d. "
            "Text: %s"
        ),
        CurrentMessageIndex + 1,
        MessageCount,
        *CurrentMessage.ToString()
    );

    ActiveMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            ActivePlayerController,
            MessageWidgetClass
        );

    if (!ActiveMessageWidget)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "Failed to create the ending "
                "message widget."
            )
        );

        return false;
    }

    ActiveMessageWidget->
        OnMessageClosed.AddUniqueDynamic(
            this,
            &UTRWEndingSequenceComponent::HandleMessageClosed
        );

    ActiveMessageWidget->AddToViewport(
        200
    );

    ActiveMessageWidget->SetMessageText(
        CurrentMessage
    );

    ActiveMessageWidget->SetMessageScale(
        EndingMessageScale
    );

    ActiveMessageWidget->SetVisibility(
        ESlateVisibility::Visible
    );

    ActiveMessageWidget->ForceLayoutPrepass();

    if (EndingMessageSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            EndingMessageSound,
            EndingMessageSoundVolume,
            EndingMessageSoundPitch
        );
    }

    ActivePlayerController->
        FlushPressedKeys();

    FInputModeUIOnly InputMode;

    UWidget* FocusWidget =
        ActiveMessageWidget->
        GetPreferredFocusWidget();

    if (FocusWidget)
    {
        InputMode.SetWidgetToFocus(
            FocusWidget->TakeWidget()
        );
    }
    else
    {
        InputMode.SetWidgetToFocus(
            ActiveMessageWidget->TakeWidget()
        );
    }

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    ActivePlayerController->SetInputMode(
        InputMode
    );

    ATRWTitlePlayerController::ApplyUICursorPolicy(
        ActivePlayerController
    );

    ActiveMessageWidget->FocusCloseButton();

    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Showing ending message %d of %d."
        ),
        CurrentMessageIndex + 1,
        MessageCount
    );

    return true;
}

int32 UTRWEndingSequenceComponent::
GetEndingMessageCount() const
{
    return EndingTextNames.Num();
}

bool UTRWEndingSequenceComponent::
GetEndingMessageText(
    int32 MessageIndex,
    FText& OutMessage
) const
{
    if (!EndingTextNames.IsValidIndex(
        MessageIndex
    ))
    {
        return false;
    }

    const FName TextName =
        EndingTextNames[MessageIndex];

    if (TextName.IsNone())
    {
        UE_LOG(
            LogTRWEndingSequence,
            Warning,
            TEXT(
                "Ending text name is not set at index: %d"
            ),
            MessageIndex
        );

        return false;
    }

    UGameInstance* GameInstance =
        GetWorld()
        ? GetWorld()->GetGameInstance()
        : nullptr;

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >()
        : nullptr;

    if (!LocalizationSubsystem)
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "TRWLocalizationSubsystem was not found."
            )
        );

        return false;
    }

    OutMessage =
        LocalizationSubsystem->GetLocalizedText(
            TextName
        );

    return true;
}

void UTRWEndingSequenceComponent::
HandleMessageClosed()
{
    UE_LOG(
        LogTRWEndingSequence,
        Display,
        TEXT(
            "Ending message %d was closed."
        ),
        CurrentMessageIndex + 1
    );

    UTRWMessageWidget* ClosedWidget =
        ActiveMessageWidget;

    if (ClosedWidget)
    {
        ClosedWidget->
            OnMessageClosed.RemoveDynamic(
                this,
                &UTRWEndingSequenceComponent::HandleMessageClosed
            );

        ClosedWidget->RemoveFromParent();
    }

    ActiveMessageWidget = nullptr;

    ++CurrentMessageIndex;

    if (
        CurrentMessageIndex < 0 ||
        CurrentMessageIndex >=
            GetEndingMessageCount()
        )
    {
        FinishEndingSequence();
        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        ShowNextMessage();
        return;
    }

    World->GetTimerManager().
        SetTimerForNextTick(
            this,
            &UTRWEndingSequenceComponent::ShowNextMessage
        );
}

void UTRWEndingSequenceComponent::
FinishEndingSequence()
{
    UWorld* World = GetWorld();

    if (World)
    {
        World->GetTimerManager().ClearTimer(
            MessageDelayTimerHandle
        );
    }

    if (ActiveMessageWidget)
    {
        ActiveMessageWidget->
            OnMessageClosed.RemoveDynamic(
                this,
                &UTRWEndingSequenceComponent::HandleMessageClosed
            );

        ActiveMessageWidget->RemoveFromParent();
        ActiveMessageWidget = nullptr;
    }

    if (ReturnLevelName.IsNone())
    {
        UE_LOG(
            LogTRWEndingSequence,
            Error,
            TEXT(
                "ReturnLevelName is not set."
            )
        );

        bSequenceActive = false;
        CurrentMessageIndex = INDEX_NONE;

        ReleaseBlackScreen();
        RestorePlayerInput();

        return;
    }

    bSequenceActive = false;
    CurrentMessageIndex = INDEX_NONE;

    UGameInstance* GameInstance =
        World
        ? World->GetGameInstance()
        : nullptr;

    UTRWRewindSubsystem* RewindSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWRewindSubsystem
        >()
        : nullptr;

    if (RewindSubsystem &&
        RewindSubsystem->RequestFinalReplay(
            ReturnLevelName,
            RewindSound,
            RewindSoundVolume,
            RewindSoundPitch
        ))
    {
        const FName RewindSourceLevel =
            RewindSubsystem->
                GetSourceLevelName();

        if (!RewindSourceLevel.IsNone())
        {
            UE_LOG(
                LogTRWEndingSequence,
                Display,
                TEXT(
                    "Opening rewind source level: %s"
                ),
                *RewindSourceLevel.ToString()
            );

            UGameplayStatics::OpenLevel(
                this,
                RewindSourceLevel
            );

            return;
        }
    }

    UE_LOG(
        LogTRWEndingSequence,
        Warning,
        TEXT(
            "Final rewind is unavailable. Opening return level directly: %s"
        ),
        *ReturnLevelName.ToString()
    );

    UGameplayStatics::OpenLevel(
        this,
        ReturnLevelName
    );
}

void UTRWEndingSequenceComponent::
LockPlayerInput()
{
    if (!ActivePlayerController)
    {
        return;
    }

    ActivePlayerController->
        FlushPressedKeys();

    ActivePlayerController->
        SetIgnoreMoveInput(
            true
        );

    ActivePlayerController->
        SetIgnoreLookInput(
            true
        );

    FInputModeGameOnly InputMode;

    ActivePlayerController->SetInputMode(
        InputMode
    );

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        ActivePlayerController
    );
}

void UTRWEndingSequenceComponent::
RestorePlayerInput()
{
    if (!ActivePlayerController)
    {
        return;
    }

    ActivePlayerController->
        FlushPressedKeys();

    FInputModeGameOnly InputMode;

    ActivePlayerController->SetInputMode(
        InputMode
    );

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        ActivePlayerController
    );

    ActivePlayerController->
        SetIgnoreMoveInput(
            false
        );

    ActivePlayerController->
        SetIgnoreLookInput(
            false
        );

    ActivePlayerController = nullptr;
}

void UTRWEndingSequenceComponent::
ReleaseBlackScreen()
{
    if (
        !ActivePlayerController ||
        !ActivePlayerController->
        PlayerCameraManager
        )
    {
        return;
    }

    ActivePlayerController->
        PlayerCameraManager->
        StartCameraFade(
            1.0f,
            0.0f,
            0.25f,
            FLinearColor::Black,
            false,
            false
        );
}