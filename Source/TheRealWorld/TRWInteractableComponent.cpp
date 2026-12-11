#include "TRWInteractableComponent.h"

#include "TRWFlowEventComponent.h"
#include "TRWHorrorTransitionComponent.h"
#include "TRWLocalizationSubsystem.h"
#include "TRWMessageWidget.h"
#include "TRWTitlePlayerController.h"
#include "TRWPhysicalUICloseComponent.h"
#include "TRWInspectionSequenceComponent.h"

#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWInteractable,
    Log,
    All
);

UTRWInteractableComponent::UTRWInteractableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    FailureTextName = NAME_None;

    static ConstructorHelpers::FClassFinder<UTRWMessageWidget>
        MessageWidgetClassFinder(
            TEXT("/Game/UI/WBP_Message")
        );

    if (MessageWidgetClassFinder.Succeeded())
    {
        MessageWidgetClass =
            MessageWidgetClassFinder.Class;
    }
}

bool UTRWInteractableComponent::TryInteract()
{
    if (!IsActive())
    {
        return false;
    }

    if (ActiveMessageWidget)
    {
        return false;
    }

    AActor* OwnerActor = GetOwner();

    if (!OwnerActor)
    {
        UE_LOG(
            LogTRWInteractable,
            Warning,
            TEXT("Interactable component has no owner.")
        );

        return false;
    }

    UTRWFlowEventComponent* FlowEventComponent =
        OwnerActor->FindComponentByClass<
        UTRWFlowEventComponent
        >();

    if (!FlowEventComponent)
    {
        UE_LOG(
            LogTRWInteractable,
            Warning,
            TEXT(
                "Flow event component is missing on actor: %s"
            ),
            *OwnerActor->GetName()
        );

        return false;
    }

    if (!FlowEventComponent->TryActivate())
    {
        UE_LOG(
            LogTRWInteractable,
            Display,
            TEXT(
                "Interaction conditions were not met on actor: %s"
            ),
            *OwnerActor->GetName()
        );

        OnInteractionFailed.Broadcast();

        ShowFailureMessage();

        return false;
    }

    UE_LOG(
        LogTRWInteractable,
        Display,
        TEXT(
            "Interaction succeeded on actor: %s, component: %s"
        ),
        *OwnerActor->GetName(),
        *GetNameSafe(this)
    );

    UTRWHorrorTransitionComponent* HorrorTransitionComponent =
        OwnerActor->FindComponentByClass<
            UTRWHorrorTransitionComponent
        >();

    if (HorrorTransitionComponent)
    {
        UE_LOG(
            LogTRWInteractable,
            Display,
            TEXT(
                "Starting horror transition directly from "
                "interactable on actor: %s"
            ),
            *OwnerActor->GetName()
        );

        HorrorTransitionComponent->StartTransition();
    }

    UTRWPhysicalUICloseComponent* PhysicalUICloseComponent =
        OwnerActor->FindComponentByClass<
            UTRWPhysicalUICloseComponent
        >();

    if (PhysicalUICloseComponent)
    {
        UE_LOG(
            LogTRWInteractable,
            Display,
            TEXT(
                "Closing physical UI directly from "
                "interactable on actor: %s"
            ),
            *OwnerActor->GetName()
        );

        PhysicalUICloseComponent->ClosePhysicalUI();
    }

    UTRWInspectionSequenceComponent* InspectionSequenceComponent =
        OwnerActor->FindComponentByClass<
            UTRWInspectionSequenceComponent
        >();

    if (InspectionSequenceComponent)
    {
        UE_LOG(
            LogTRWInteractable,
            Display,
            TEXT(
                "Starting inspection directly from "
                "interactable on actor: %s"
            ),
            *OwnerActor->GetName()
        );

        InspectionSequenceComponent->StartInspection();
    }

    OnInteractionSucceeded.Broadcast();

    if (bDisableAfterSuccess)
    {
        Deactivate();
    }

    if (!HorrorTransitionComponent)
    {
        BeginSuccessMessageSequence();
    }
    else
    {
        UE_LOG(
            LogTRWInteractable,
            Display,
            TEXT(
                "Generic success message skipped because "
                "TRWHorrorTransitionComponent owns the "
                "success presentation on actor: %s"
            ),
            *OwnerActor->GetName()
        );
    }

    return true;
}

void UTRWInteractableComponent::
BeginSuccessMessageSequence()
{
    if (GetSuccessMessageCount() <= 0)
    {
        return;
    }

    bShowingSuccessMessages = true;
    CurrentSuccessMessageIndex = 0;

    if (!ShowCurrentSuccessMessage())
    {
        bShowingSuccessMessages = false;
        CurrentSuccessMessageIndex = INDEX_NONE;

        RestorePlayerInput();
    }
}

bool UTRWInteractableComponent::
ShowCurrentSuccessMessage()
{
    FText CurrentMessage;

    if (SuccessTextNames.Num() > 0)
    {
        if (!SuccessTextNames.IsValidIndex(
            CurrentSuccessMessageIndex
        ))
        {
            return false;
        }

        const FName TextName =
            SuccessTextNames[CurrentSuccessMessageIndex];

        if (TextName.IsNone())
        {
            UE_LOG(
                LogTRWInteractable,
                Warning,
                TEXT(
                    "Success text name is not set on actor: %s"
                ),
                *GetNameSafe(GetOwner())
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
                LogTRWInteractable,
                Error,
                TEXT(
                    "TRWLocalizationSubsystem was not found."
                )
            );

            return false;
        }

        CurrentMessage =
            LocalizationSubsystem->GetLocalizedText(
                TextName
            );
    }
    else
    {
        if (!SuccessMessages.IsValidIndex(
            CurrentSuccessMessageIndex
        ))
        {
            return false;
        }

        CurrentMessage =
            SuccessMessages[CurrentSuccessMessageIndex];
    }

    return ShowMessage(
        CurrentMessage,
        SuccessMessageScale,
        SuccessMessageSound,
        SuccessMessageSoundVolume,
        SuccessMessageSoundPitch
    );
}

int32 UTRWInteractableComponent::
GetSuccessMessageCount() const
{
    if (SuccessTextNames.Num() > 0)
    {
        return SuccessTextNames.Num();
    }

    return SuccessMessages.Num();
}

void UTRWInteractableComponent::ShowFailureMessage()
{
    bShowingSuccessMessages = false;
    CurrentSuccessMessageIndex = INDEX_NONE;

    if (FailureTextName.IsNone())
    {
        UE_LOG(
            LogTRWInteractable,
            Warning,
            TEXT(
                "FailureTextName is not set on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        return;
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
            LogTRWInteractable,
            Error,
            TEXT(
                "TRWLocalizationSubsystem was not found."
            )
        );

        return;
    }

    ShowMessage(
        LocalizationSubsystem->GetLocalizedText(
            FailureTextName
        ),
        FailureMessageScale,
        FailureMessageSound,
        FailureMessageSoundVolume,
        FailureMessageSoundPitch
    );
}

bool UTRWInteractableComponent::ShowMessage(
    const FText& Message,
    float MessageScale,
    USoundBase* MessageSound,
    float MessageSoundVolume,
    float MessageSoundPitch
)
{
    if (ActiveMessageWidget)
    {
        return false;
    }

    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTRWInteractable,
            Error,
            TEXT(
                "WBP_Message could not be found at "
                "/Game/UI/WBP_Message."
            )
        );

        return false;
    }

    APlayerController* PlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    if (!PlayerController ||
        !PlayerController->IsLocalController())
    {
        return false;
    }

    ActiveMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            PlayerController,
            MessageWidgetClass
        );

    if (!ActiveMessageWidget)
    {
        UE_LOG(
            LogTRWInteractable,
            Error,
            TEXT("Failed to create the message widget.")
        );

        return false;
    }

    const bool bNeedsInputLock =
        !ActivePlayerController;

    ActivePlayerController =
        PlayerController;

    ActiveMessageWidget->SetMessageText(
        Message
    );

    ActiveMessageWidget->SetMessageScale(
        MessageScale
    );

    ActiveMessageWidget->OnMessageClosed.AddUniqueDynamic(
        this,
        &UTRWInteractableComponent::HandleMessageClosed
    );

    ActiveMessageWidget->AddToViewport(
        200
    );

    if (MessageSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            MessageSound,
            MessageSoundVolume,
            MessageSoundPitch
        );
    }

    if (bNeedsInputLock)
    {
        PlayerController->SetIgnoreMoveInput(
            true
        );

        PlayerController->SetIgnoreLookInput(
            true
        );
    }

    PlayerController->FlushPressedKeys();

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

    PlayerController->SetInputMode(
        InputMode
    );

    ATRWTitlePlayerController::ApplyUICursorPolicy(
        PlayerController
    );

    ActiveMessageWidget->FocusCloseButton();

    return true;
}

void UTRWInteractableComponent::
HandleMessageClosed()
{
    if (ActiveMessageWidget)
    {
        ActiveMessageWidget->
            OnMessageClosed.RemoveDynamic(
                this,
                &UTRWInteractableComponent::
                HandleMessageClosed
            );
    }

    ActiveMessageWidget =
        nullptr;

    if (bShowingSuccessMessages)
    {
        ++CurrentSuccessMessageIndex;

        if (CurrentSuccessMessageIndex <
            GetSuccessMessageCount())
        {
            if (ShowCurrentSuccessMessage())
            {
                return;
            }
        }

        bShowingSuccessMessages = false;
        CurrentSuccessMessageIndex = INDEX_NONE;
    }

    RestorePlayerInput();
}

void UTRWInteractableComponent::
RestorePlayerInput()
{
    if (!ActivePlayerController)
    {
        return;
    }

    ActivePlayerController->FlushPressedKeys();

    FInputModeGameOnly InputMode;

    ActivePlayerController->SetInputMode(
        InputMode
    );

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        ActivePlayerController
    );

    ActivePlayerController->SetIgnoreMoveInput(
        false
    );

    ActivePlayerController->SetIgnoreLookInput(
        false
    );

    ActivePlayerController =
        nullptr;
}

void UTRWInteractableComponent::PostLoad()
{
    Super::PostLoad();

    if (OutlineWidth > 0.0f || HighlightThickness != ETRWHighlightThickness::Normal)
    {
        NumericOutlineWidth = OutlineWidth > 0.0f
            ? OutlineWidth
            : TRWLegacyOutlineWidth(HighlightThickness);
        OutlineWidth = 0.0f;
        HighlightThickness = ETRWHighlightThickness::Normal;
    }
}
