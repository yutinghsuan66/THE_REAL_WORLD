#include "TRWUIRealitySequence.h"

#include "TRWLocalizationSubsystem.h"
#include "TRWMessageWidget.h"
#include "TRWTitlePlayerController.h"
#include "TRWPhysicalUI.h"

#include "Blueprint/UserWidget.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWUIRealitySequence,
    Log,
    All
);

ATRWUIRealitySequence::ATRWUIRealitySequence()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    SequenceTrigger =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("SequenceTrigger")
        );

    SetRootComponent(
        SequenceTrigger
    );

    InitialFacingDirection =
        CreateDefaultSubobject<UArrowComponent>(
            TEXT("InitialFacingDirection")
        );

    InitialFacingDirection->SetupAttachment(
        SequenceTrigger
    );

    InitialFacingDirection->SetArrowSize(
        1.5f
    );

    SequenceTrigger->SetBoxExtent(
        FVector(
            150.0f,
            150.0f,
            120.0f
        )
    );

    SequenceTrigger->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    SequenceTrigger->SetCollisionObjectType(
        ECC_WorldDynamic
    );

    SequenceTrigger->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    SequenceTrigger->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap
    );

    SequenceTrigger->SetGenerateOverlapEvents(
        true
    );

    WarningTextName = NAME_None;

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

void ATRWUIRealitySequence::BeginPlay()
{
    Super::BeginPlay();

    SequenceTrigger->OnComponentBeginOverlap.RemoveDynamic(
        this,
        &ATRWUIRealitySequence::HandleBeginOverlap
    );

    SequenceTrigger->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWUIRealitySequence::HandleBeginOverlap
    );

    for (ATRWPhysicalUI* PhysicalUI :
         PhysicalUIActors)
    {
        if (IsValid(PhysicalUI))
        {
            PhysicalUI->SetPhysicalUIActive(
                false
            );
        }
    }

    SetActorsToShowAfterWarningActive(
        false
    );
}


void ATRWUIRealitySequence::Tick(
    float DeltaSeconds
)
{
    Super::Tick(
        DeltaSeconds
    );

    if (
        SequenceState ==
        ETRWUIRealitySequenceState::
        WaitingForInitialFacing
    )
    {
        UpdateInitialFacing();
        return;
    }

    if (
        SequenceState ==
            ETRWUIRealitySequenceState::
            WaitingForLookBack ||
        SequenceState ==
            ETRWUIRealitySequenceState::
            WaitingForLookForward
    )
    {
        UpdateLookDirection();
        return;
    }

    if (
        SequenceState ==
        ETRWUIRealitySequenceState::
        PhysicalUIActive
    )
    {
        UpdateCompletionState();
    }
}

void ATRWUIRealitySequence::SetSequenceEnabled(
    bool bEnabled
)
{
    bSequenceEnabled = bEnabled;
}

void ATRWUIRealitySequence::CompleteSequence()
{
    if (
        SequenceState ==
        ETRWUIRealitySequenceState::Completed
    )
    {
        return;
    }

    for (AActor* ActorToHide :
         SequenceStartBlockers)
    {
        if (IsValid(ActorToHide))
        {
            ActorToHide->SetActorHiddenInGame(
                true
            );

            ActorToHide->SetActorEnableCollision(
                false
            );
        }
    }

    SequenceState =
        ETRWUIRealitySequenceState::Completed;

    SetActorTickEnabled(
        false
    );

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "UI reality sequence completed. "
            "Actors hidden after final interaction: %d"
        ),
        SequenceStartBlockers.Num()
    );
}

ETRWUIRealitySequenceState
ATRWUIRealitySequence::GetSequenceState() const
{
    return SequenceState;
}

void ATRWUIRealitySequence::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if (
        !bSequenceEnabled ||
        !OtherActor ||
        OtherActor == this
    )
    {
        return;
    }

    if (
        bTriggerOnce &&
        bHasTriggered
    )
    {
        return;
    }

    APawn* OverlappingPawn =
        Cast<APawn>(
            OtherActor
        );

    if (!OverlappingPawn)
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            OverlappingPawn->GetController()
        );

    if (
        !PlayerController ||
        !PlayerController->IsLocalController()
    )
    {
        return;
    }

    StartSequence(
        PlayerController
    );
}

void ATRWUIRealitySequence::StartSequence(
    APlayerController* PlayerController
)
{
    if (
        !PlayerController ||
        SequenceState !=
            ETRWUIRealitySequenceState::Idle
    )
    {
        return;
    }

    bHasTriggered = true;

    ActivePlayerController =
        PlayerController;

    SequenceState =
        ETRWUIRealitySequenceState::
        WaitingForInitialFacing;

    SetActorTickEnabled(
        true
    );

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "UI reality sequence armed. "
            "Waiting for initial facing direction."
        )
    );
}

bool ATRWUIRealitySequence::ShowWarningMessage(
    APlayerController* PlayerController
)
{
    if (
        !PlayerController ||
        !MessageWidgetClass
    )
    {
        UE_LOG(
            LogTRWUIRealitySequence,
            Warning,
            TEXT(
                "Warning message cannot be shown."
            )
        );

        return false;
    }

    UGameInstance* GameInstance =
        GetGameInstance();

    UTRWLocalizationSubsystem*
        LocalizationSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >()
        : nullptr;

    if (
        !LocalizationSubsystem ||
        WarningTextName.IsNone()
    )
    {
        UE_LOG(
            LogTRWUIRealitySequence,
            Warning,
            TEXT(
                "WarningTextName or localization "
                "subsystem is missing."
            )
        );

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
            LogTRWUIRealitySequence,
            Error,
            TEXT(
                "Failed to create warning "
                "message widget."
            )
        );

        return false;
    }

    ActiveMessageWidget->SetMessageText(
        LocalizationSubsystem->
        GetLocalizedText(
            WarningTextName
        )
    );

    ActiveMessageWidget->SetMessageScale(
        WarningMessageScale
    );

    ActiveMessageWidget->ClearNativeCloseCallback();

    ActiveMessageWidget->SetNativeCloseCallback(
        FSimpleDelegate::CreateUObject(
            this,
            &ATRWUIRealitySequence::HandleMessageClosed
        )
    );

    ActiveMessageWidget->AddToViewport(
        200
    );

    SetActorsToShowAfterWarningActive(
        true
    );

    if (WarningMessageSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            WarningMessageSound,
            WarningMessageSoundVolume,
            WarningMessageSoundPitch
        );
    }

    PlayerController->SetIgnoreMoveInput(
        true
    );

    PlayerController->SetIgnoreLookInput(
        true
    );

    PlayerController->FlushPressedKeys();

    FInputModeUIOnly InputMode;

    if (
        UWidget* FocusWidget =
            ActiveMessageWidget->
            GetPreferredFocusWidget()
    )
    {
        InputMode.SetWidgetToFocus(
            FocusWidget->TakeWidget()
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

void ATRWUIRealitySequence::HandleMessageClosed()
{
    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT("Warning message close callback received.")
    );

    if (ActiveMessageWidget)
    {
        ActiveMessageWidget->ClearNativeCloseCallback();
    }

    RestorePlayerInput();

    ActiveMessageWidget = nullptr;

    BeginLookBackDetection();
}

void ATRWUIRealitySequence::UpdateCompletionState()
{
    if (!IsValid(CompletionInteractableActor))
    {
        return;
    }

    ATRWPhysicalUI* CompletionPhysicalUI =
        Cast<ATRWPhysicalUI>(
            CompletionInteractableActor
        );

    if (!CompletionPhysicalUI)
    {
        return;
    }

    if (
        CompletionPhysicalUI->
            IsPhysicalUIActive()
    )
    {
        return;
    }

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "Completion physical UI was closed."
        )
    );

    CompleteSequence();
}

void ATRWUIRealitySequence::BeginLookBackDetection()
{
    if (!ActivePlayerController)
    {
        UE_LOG(
            LogTRWUIRealitySequence,
            Error,
            TEXT(
                "Player controller is missing "
                "before look-back detection."
            )
        );

        return;
    }

    SequenceState =
        ETRWUIRealitySequenceState::
        WaitingForLookBack;

    SetActorTickEnabled(
        true
    );

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "Waiting for the player "
            "to look back."
        )
    );
}

void ATRWUIRealitySequence::UpdateInitialFacing()
{
    if (
        !ActivePlayerController ||
        !InitialFacingDirection
    )
    {
        return;
    }

    APawn* PlayerPawn =
        ActivePlayerController->GetPawn();

    if (
        !PlayerPawn ||
        !SequenceTrigger->IsOverlappingActor(
            PlayerPawn
        )
    )
    {
        return;
    }

    const FVector CurrentForward =
        GetFlatViewForward();

    const FVector TargetForward =
        GetFlatInitialFacingDirection();

    const float FacingDot =
        FMath::Clamp(
            FVector::DotProduct(
                CurrentForward,
                TargetForward
            ),
            -1.0f,
            1.0f
        );

    const float FacingThreshold =
        FMath::Cos(
            FMath::DegreesToRadians(
                InitialFacingAngleDegrees
            )
        );

    if (
        FacingDot <
        FacingThreshold
    )
    {
        return;
    }

    InitialForward =
        TargetForward;

    SequenceState =
        ETRWUIRealitySequenceState::
        ShowingWarning;

    SetActorTickEnabled(
        false
    );

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "Initial facing direction matched. "
            "Showing warning message."
        )
    );

    if (
        !ShowWarningMessage(
            ActivePlayerController
        )
    )
    {
        BeginLookBackDetection();
    }
}

void ATRWUIRealitySequence::UpdateLookDirection()
{
    if (!ActivePlayerController)
    {
        return;
    }

    APawn* PlayerPawn =
        ActivePlayerController->GetPawn();

    if (
        !PlayerPawn ||
        !SequenceTrigger->IsOverlappingActor(
            PlayerPawn
        )
    )
    {
        return;
    }

    const FVector CurrentForward =
        GetFlatViewForward();

    const float ForwardDot =
        FMath::Clamp(
            FVector::DotProduct(
                InitialForward,
                CurrentForward
            ),
            -1.0f,
            1.0f
        );

    if (
        SequenceState ==
        ETRWUIRealitySequenceState::
        WaitingForLookBack
    )
    {
        const float LookBackThreshold =
            FMath::Cos(
                FMath::DegreesToRadians(
                    LookBackAngleDegrees
                )
            );

        if (
            ForwardDot <=
            LookBackThreshold
        )
        {
            SequenceState =
                ETRWUIRealitySequenceState::
                WaitingForLookForward;

            UE_LOG(
                LogTRWUIRealitySequence,
                Display,
                TEXT(
                    "Player looked back inside "
                    "the sequence trigger."
                )
            );
        }

        return;
    }

    if (
        SequenceState ==
        ETRWUIRealitySequenceState::
        WaitingForLookForward
    )
    {
        const float LookForwardThreshold =
            FMath::Cos(
                FMath::DegreesToRadians(
                    LookForwardAngleDegrees
                )
            );

        if (
            ForwardDot >=
            LookForwardThreshold
        )
        {
            ActivatePhysicalUI();
        }
    }
}

FVector ATRWUIRealitySequence::GetFlatViewForward() const
{
    if (!ActivePlayerController)
    {
        return FVector::ForwardVector;
    }

    FVector Forward =
        ActivePlayerController->
        GetControlRotation().
        Vector();

    Forward.Z = 0.0f;

    if (!Forward.Normalize())
    {
        return FVector::ForwardVector;
    }

    return Forward;
}

FVector ATRWUIRealitySequence::
GetFlatInitialFacingDirection() const
{
    if (!InitialFacingDirection)
    {
        return FVector::ForwardVector;
    }

    FVector Forward =
        InitialFacingDirection->
            GetForwardVector();

    Forward.Z = 0.0f;

    if (!Forward.Normalize())
    {
        return FVector::ForwardVector;
    }

    return Forward;
}

void ATRWUIRealitySequence::ActivatePhysicalUI()
{
    SequenceState =
        ETRWUIRealitySequenceState::
        PhysicalUIActive;

    SetActorTickEnabled(
        true
    );

    for (ATRWPhysicalUI* PhysicalUI :
         PhysicalUIActors)
    {
        if (IsValid(PhysicalUI))
        {
            PhysicalUI->SetPhysicalUIActive(
                true
            );
        }
    }

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "Physical UI actors activated."
        )
    );
}

void ATRWUIRealitySequence::
SetActorsToShowAfterWarningActive(
    bool bActive
)
{
    for (AActor* ActorToShow :
         ActorsToShowAfterWarning)
    {
        if (!IsValid(ActorToShow))
        {
            continue;
        }

        ActorToShow->SetActorHiddenInGame(
            !bActive
        );

        ActorToShow->SetActorEnableCollision(
            bActive
        );
    }
}

void ATRWUIRealitySequence::RestorePlayerInput()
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

    ActivePlayerController->
        ResetIgnoreMoveInput();

    ActivePlayerController->
        ResetIgnoreLookInput();

    UE_LOG(
        LogTRWUIRealitySequence,
        Display,
        TEXT(
            "Player input restored after warning message."
        )
    );
}
