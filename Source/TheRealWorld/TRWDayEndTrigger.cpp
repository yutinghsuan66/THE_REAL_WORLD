#include "TRWDayEndTrigger.h"

#include "TRWMessageWidget.h"
#include "TRWCollectedItemsWidget.h"
#include "TRWTitlePlayerController.h"
#include "TRWProgressSubsystem.h"
#include "TRWRewindComponent.h"
#include "TRWLocalizationSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWDayEnd,
    Log,
    All
);

namespace
{
    constexpr int32 FinalDay = 3;
}

ATRWDayEndTrigger::ATRWDayEndTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("TriggerBox")
        );

    SetRootComponent(TriggerBox);

    RewindComponent =
        CreateDefaultSubobject<UTRWRewindComponent>(
            TEXT("RewindComponent")
        );

    TriggerBox->SetBoxExtent(
        FVector(
            150.0f,
            150.0f,
            120.0f
        )
    );

    ConfigureTriggerCollision();

    FinalMessages.Add(
        NSLOCTEXT(
            "TRWDayEndTrigger",
            "DefaultFinalMessage",
            "Good Job!"
        )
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

void ATRWDayEndTrigger::BeginPlay()
{
    Super::BeginPlay();

    ConfigureTriggerCollision();

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Day end trigger initialized. "
            "Actor: %s, Location: %s, Extent: %s"
        ),
        *GetName(),
        *GetActorLocation().ToString(),
        *TriggerBox->GetScaledBoxExtent().ToString()
    );

    if (!IsValid(DayStartPoint))
    {
        UE_LOG(
            LogTRWDayEnd,
            Warning,
            TEXT(
                "DayStartPoint is not assigned "
                "on actor: %s"
            ),
            *GetName()
        );
    }

    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "WBP_Message could not be found "
                "at /Game/UI/WBP_Message."
            )
        );
    }
}

void ATRWDayEndTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (bIsTransitioning)
    {
        if (UTRWProgressSubsystem* Progress = GetProgressSubsystem())
        {
            Progress->SetDayTransitionActive(false);
        }
    }
    Super::EndPlay(EndPlayReason);
}

void ATRWDayEndTrigger::NotifyActorBeginOverlap(
    AActor* OtherActor
)
{
    Super::NotifyActorBeginOverlap(OtherActor);

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Actor overlap received. Other actor: %s"
        ),
        OtherActor
        ? *OtherActor->GetName()
        : TEXT("None")
    );

    if (bIsTransitioning ||
        bFinalDayTriggered ||
        bIsReturningToTitle)
    {
        return;
    }

    APawn* PlayerPawn =
        Cast<APawn>(OtherActor);

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            PlayerPawn->GetController()
        );

    if (!PlayerController ||
        !PlayerController->IsLocalController())
    {
        return;
    }

    UTRWProgressSubsystem* ProgressSubsystem =
        GetProgressSubsystem();

    if (!ProgressSubsystem)
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "Progress subsystem was not found."
            )
        );

        return;
    }

    const int32 CurrentDay =
        ProgressSubsystem->GetCurrentDay();

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Player entered day end trigger. "
            "Current day: %d"
        ),
        CurrentDay
    );

    if (CurrentDay >= FinalDay)
    {
        HandleFinalDayReached(
            PlayerPawn,
            PlayerController
        );

        return;
    }

    if (!IsValid(DayStartPoint))
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "Day transition stopped because "
                "DayStartPoint is invalid."
            )
        );

        return;
    }

    BeginDayTransition(
        PlayerPawn,
        PlayerController
    );
}

void ATRWDayEndTrigger::ConfigureTriggerCollision()
{
    if (!TriggerBox)
    {
        return;
    }

    SetActorEnableCollision(true);

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    TriggerBox->SetCollisionObjectType(
        ECC_WorldDynamic
    );

    TriggerBox->SetCollisionResponseToAllChannels(
        ECR_Overlap
    );

    TriggerBox->SetGenerateOverlapEvents(true);

    TriggerBox->SetCanEverAffectNavigation(false);
}

void ATRWDayEndTrigger::BeginDayTransition(
    APawn* PlayerPawn,
    APlayerController* PlayerController
)
{
    if (!IsValid(PlayerPawn) ||
        !PlayerController)
    {
        return;
    }

    bIsTransitioning = true;
    if (UTRWProgressSubsystem* Progress = GetProgressSubsystem())
    {
        Progress->SetDayTransitionActive(true);
    }

    TransitionPawn = PlayerPawn;

    TransitionPlayerController =
        PlayerController;

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    SetPlayerInputLocked(true);

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT("Starting day transition.")
    );

    if (PlayerController->PlayerCameraManager)
    {
        PlayerController->
            PlayerCameraManager->
            StartCameraFade(
                0.0f,
                1.0f,
                FadeDuration,
                FLinearColor::Black,
                false,
                true
            );
    }

    if (FadeDuration <= 0.0f)
    {
        CompleteFadeOut();
        return;
    }

    GetWorldTimerManager().SetTimer(
        FadeOutTimerHandle,
        this,
        &ATRWDayEndTrigger::CompleteFadeOut,
        FadeDuration,
        false
    );
}

void ATRWDayEndTrigger::CompleteFadeOut()
{
    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT("Fade out completed.")
    );

    if (!IsValid(TransitionPawn) ||
        !TransitionPlayerController ||
        !IsValid(DayStartPoint))
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "Transition data became invalid "
                "after fade out."
            )
        );

        StartFadeIn();
        return;
    }

    UTRWProgressSubsystem* ProgressSubsystem =
        GetProgressSubsystem();

    if (!ProgressSubsystem)
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "Progress subsystem became invalid "
                "during transition."
            )
        );

        StartFadeIn();
        return;
    }

    if (!ProgressSubsystem->AdvanceDay())
    {
        UE_LOG(
            LogTRWDayEnd,
            Warning,
            TEXT("AdvanceDay returned false.")
        );

        StartFadeIn();
        return;
    }

    const bool bTeleported =
        TransitionPawn->
        SetActorLocationAndRotation(
            DayStartPoint->GetActorLocation(),
            DayStartPoint->GetActorRotation(),
            false,
            nullptr,
            ETeleportType::TeleportPhysics
        );

    TransitionPlayerController->
        SetControlRotation(
            DayStartPoint->GetActorRotation()
        );

    if (RewindComponent)
    {
        RewindComponent->ClearHistory();
    }

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Player teleport result: %s"
        ),
        bTeleported
        ? TEXT("Success")
        : TEXT("Failed")
    );

    if (BlackHoldDuration <= 0.0f || !bTeleported)
    {
        StartFadeIn();
        return;
    }

    GetWorldTimerManager().SetTimer(
        BlackHoldTimerHandle,
        this,
        &ATRWDayEndTrigger::StartFadeIn,
        BlackHoldDuration,
        false
    );
}

void ATRWDayEndTrigger::StartFadeIn()
{
    if (TransitionPlayerController &&
        TransitionPlayerController->
        PlayerCameraManager)
    {
        TransitionPlayerController->
            PlayerCameraManager->
            StartCameraFade(
                1.0f,
                0.0f,
                FadeDuration,
                FLinearColor::Black,
                false,
                false
            );
    }

    if (FadeDuration <= 0.0f)
    {
        FinishDayTransition();
        return;
    }

    GetWorldTimerManager().SetTimer(
        FadeInTimerHandle,
        this,
        &ATRWDayEndTrigger::FinishDayTransition,
        FadeDuration,
        false
    );
}

void ATRWDayEndTrigger::FinishDayTransition()
{
    SetPlayerInputLocked(false);

    TransitionPawn = nullptr;

    TransitionPlayerController = nullptr;

    bIsTransitioning = false;
    if (UTRWProgressSubsystem* Progress = GetProgressSubsystem())
    {
        Progress->SetDayTransitionActive(false);
    }

    ConfigureTriggerCollision();

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT("Day transition finished.")
    );
}

void ATRWDayEndTrigger::HandleFinalDayReached(
    APawn* PlayerPawn,
    APlayerController* PlayerController
)
{
    if (!IsValid(PlayerPawn) ||
        !PlayerController)
    {
        return;
    }

    bFinalDayTriggered = true;

    TArray<UUserWidget*> CollectedItemsWidgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
        PlayerController, CollectedItemsWidgets,
        UTRWCollectedItemsWidget::StaticClass(), true);
    for (UUserWidget* Widget : CollectedItemsWidgets)
    {
        if (Widget->GetOwningPlayer() == PlayerController)
        {
            Widget->RemoveFromParent();
        }
    }

    TransitionPawn = PlayerPawn;

    TransitionPlayerController =
        PlayerController;

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    SetPlayerInputLocked(true);

    TransitionPlayerController->
        FlushPressedKeys();

    CurrentFinalMessageIndex = 0;

    if (RewindComponent)
    {
        RewindComponent->FreezeRecording();
    }

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT("Final day reached.")
    );

    ShowCurrentFinalMessage();
}

void ATRWDayEndTrigger::ShowCurrentFinalMessage()
{
    if (!TransitionPlayerController)
    {
        BeginReturnToTitle();
        return;
    }

    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "MessageWidgetClass is invalid."
            )
        );

        BeginReturnToTitle();
        return;
    }

    const int32 FinalMessageCount =
        GetFinalMessageCount();

    if (
        CurrentFinalMessageIndex < 0 ||
        CurrentFinalMessageIndex >= FinalMessageCount
    )
    {
        BeginReturnToTitle();
        return;
    }

    const FText CurrentFinalMessage =
        GetFinalMessageText(
            CurrentFinalMessageIndex
        );

    ActiveFinalMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            TransitionPlayerController,
            MessageWidgetClass
        );

    if (!ActiveFinalMessageWidget)
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "Failed to create final "
                "message widget."
            )
        );

        BeginReturnToTitle();
        return;
    }

    ActiveFinalMessageWidget->SetMessageText(
        CurrentFinalMessage
    );

    ActiveFinalMessageWidget->SetMessageScale(
        FinalMessageScale
    );

    FSimpleDelegate CloseCallback;

    CloseCallback.BindUObject(
        this,
        &ATRWDayEndTrigger::
        HandleFinalMessageClosed
    );

    ActiveFinalMessageWidget->
        SetNativeCloseCallback(
            CloseCallback
        );

    ActiveFinalMessageWidget->
        AddToViewport(200);

    if (FinalMessageOpenSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            FinalMessageOpenSound,
            FinalMessageSoundVolume,
            FinalMessageSoundPitch
        );
    }

    ConfigureMessageInput();

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Showing final message %d of %d."
        ),
        CurrentFinalMessageIndex + 1,
        FinalMessageCount
    );
}

void ATRWDayEndTrigger::HandleFinalMessageClosed()
{
    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Native final message close callback "
            "received. Current index: %d."
        ),
        CurrentFinalMessageIndex
    );

    ActiveFinalMessageWidget = nullptr;

    ++CurrentFinalMessageIndex;

    if (
        CurrentFinalMessageIndex >= 0 &&
        CurrentFinalMessageIndex <
            GetFinalMessageCount()
    )
    {
        FTimerDelegate NextMessageDelegate;

        NextMessageDelegate.BindUObject(
            this,
            &ATRWDayEndTrigger::
            ShowCurrentFinalMessage
        );

        GetWorldTimerManager().
            SetTimerForNextTick(
                NextMessageDelegate
            );

        return;
    }

    FTimerDelegate ReturnToTitleDelegate;

    ReturnToTitleDelegate.BindUObject(
        this,
        &ATRWDayEndTrigger::
        BeginReturnToTitle
    );

    GetWorldTimerManager().
        SetTimerForNextTick(
            ReturnToTitleDelegate
        );
}

int32 ATRWDayEndTrigger::GetFinalMessageCount() const
{
    if (!FinalMessageTextNames.IsEmpty())
    {
        return FinalMessageTextNames.Num();
    }

    return FinalMessages.Num();
}

FText ATRWDayEndTrigger::GetFinalMessageText(
    int32 MessageIndex
) const
{
    if (!FinalMessageTextNames.IsEmpty())
    {
        if (!FinalMessageTextNames.IsValidIndex(
            MessageIndex
        ))
        {
            return FText::GetEmpty();
        }

        const FName TextName =
            FinalMessageTextNames[MessageIndex];

        if (!TextName.IsNone())
        {
            UGameInstance* GameInstance =
                GetGameInstance();

            UTRWLocalizationSubsystem*
                LocalizationSubsystem =
                GameInstance
                ? GameInstance->GetSubsystem<
                    UTRWLocalizationSubsystem
                >()
                : nullptr;

            if (LocalizationSubsystem)
            {
                return LocalizationSubsystem->
                    GetLocalizedText(
                        TextName
                    );
            }

            UE_LOG(
                LogTRWDayEnd,
                Error,
                TEXT(
                    "TRWLocalizationSubsystem "
                    "was not found."
                )
            );
        }

        if (FinalMessages.IsValidIndex(
            MessageIndex
        ))
        {
            return FinalMessages[
                MessageIndex
            ];
        }

        return FText::GetEmpty();
    }

    if (FinalMessages.IsValidIndex(
        MessageIndex
    ))
    {
        return FinalMessages[
            MessageIndex
        ];
    }

    return FText::GetEmpty();
}

void ATRWDayEndTrigger::ConfigureMessageInput()
{
    if (!TransitionPlayerController ||
        !ActiveFinalMessageWidget)
    {
        return;
    }

    TransitionPlayerController->
        FlushPressedKeys();

    FInputModeUIOnly InputMode;

    UWidget* FocusWidget =
        ActiveFinalMessageWidget->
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
        SetInputMode(InputMode);

    ATRWTitlePlayerController::ApplyUICursorPolicy(
        TransitionPlayerController
    );

    ActiveFinalMessageWidget->
        FocusCloseButton();
}

void ATRWDayEndTrigger::ConfigureTitleTransitionInput()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    TransitionPlayerController->
        FlushPressedKeys();

    FInputModeGameOnly InputMode;

    TransitionPlayerController->
        SetInputMode(InputMode);

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        TransitionPlayerController
    );
}

void ATRWDayEndTrigger::RestoreGameInput()
{
    if (!TransitionPlayerController)
    {
        return;
    }

    TransitionPlayerController->
        FlushPressedKeys();

    FInputModeGameOnly InputMode;

    TransitionPlayerController->
        SetInputMode(InputMode);

    ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
        TransitionPlayerController
    );

    TransitionPlayerController->
        SetIgnoreMoveInput(false);

    TransitionPlayerController->
        SetIgnoreLookInput(false);
}

void ATRWDayEndTrigger::BeginReturnToTitle()
{
    if (bIsReturningToTitle)
    {
        return;
    }

    bIsReturningToTitle = true;

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Starting title fade transition."
        )
    );

    if (ActiveFinalMessageWidget)
    {
        ActiveFinalMessageWidget->
            ClearNativeCloseCallback();

        ActiveFinalMessageWidget->
            RemoveFromParent();

        ActiveFinalMessageWidget = nullptr;
    }

    ConfigureTitleTransitionInput();

    const float SafeFadeDuration =
        FMath::Max(
            0.0f,
            TitleFadeDuration
        );

    const float SafeHoldDuration =
        FMath::Max(
            0.0f,
            TitleBlackHoldDuration
        );

    if (TransitionPlayerController &&
        TransitionPlayerController->
        PlayerCameraManager)
    {
        if (SafeFadeDuration > 0.0f)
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
        else
        {
            TransitionPlayerController->
                PlayerCameraManager->
                StartCameraFade(
                    1.0f,
                    1.0f,
                    0.0f,
                    FLinearColor::Black,
                    false,
                    true
                );
        }
    }

    const float TotalTransitionDuration =
        SafeFadeDuration +
        SafeHoldDuration;

    if (TotalTransitionDuration <= 0.0f)
    {
        CompleteReturnToTitle();
        return;
    }

    GetWorldTimerManager().SetTimer(
        TitleFadeTimerHandle,
        this,
        &ATRWDayEndTrigger::
        CompleteReturnToTitle,
        TotalTransitionDuration,
        false
    );
}

void ATRWDayEndTrigger::CompleteReturnToTitle()
{
    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Title fade completed. "
            "Returning to title."
        )
    );

    UTRWProgressSubsystem* ProgressSubsystem =
        GetProgressSubsystem();

    if (ProgressSubsystem)
    {
        ProgressSubsystem->ResetProgress();
    }

    FName LevelToOpen =
        TitleLevelName;

    if (LevelToOpen.IsNone())
    {
        const FString CurrentLevelName =
            UGameplayStatics::
            GetCurrentLevelName(
                this,
                true
            );

        if (!CurrentLevelName.IsEmpty())
        {
            LevelToOpen =
                FName(
                    *CurrentLevelName
                );
        }
    }

    if (LevelToOpen.IsNone())
    {
        UE_LOG(
            LogTRWDayEnd,
            Error,
            TEXT(
                "No title level could be determined."
            )
        );

        RestoreGameInput();

        bIsReturningToTitle = false;

        bFinalDayTriggered = false;

        TransitionPawn = nullptr;

        TransitionPlayerController = nullptr;

        ConfigureTriggerCollision();

        return;
    }

    UE_LOG(
        LogTRWDayEnd,
        Display,
        TEXT(
            "Opening title level: %s"
        ),
        *LevelToOpen.ToString()
    );

    UGameplayStatics::OpenLevel(
        this,
        LevelToOpen
    );
}

void ATRWDayEndTrigger::SetPlayerInputLocked(
    bool bLocked
)
{
    if (!TransitionPlayerController)
    {
        return;
    }

    TransitionPlayerController->
        SetIgnoreMoveInput(bLocked);

    TransitionPlayerController->
        SetIgnoreLookInput(bLocked);
}

UTRWProgressSubsystem*
ATRWDayEndTrigger::GetProgressSubsystem() const
{
    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return nullptr;
    }

    return GameInstance->
        GetSubsystem<
        UTRWProgressSubsystem
        >();
}
