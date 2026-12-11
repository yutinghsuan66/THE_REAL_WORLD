#include "TRWMessageTrigger.h"

#include "TRWMessageWidget.h"
#include "TRWTitlePlayerController.h"
#include "TRWLocalizationSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ATRWMessageTrigger::ATRWMessageTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(
        TEXT("TriggerBox")
    );

    SetRootComponent(TriggerBox);

    TriggerBox->SetBoxExtent(
        FVector(100.0f, 100.0f, 100.0f)
    );

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    TriggerBox->SetCollisionObjectType(
        ECC_WorldDynamic
    );

    TriggerBox->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    TriggerBox->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap
    );

    TriggerBox->SetGenerateOverlapEvents(true);

    TextName = NAME_None;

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

void ATRWMessageTrigger::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.RemoveDynamic(
        this,
        &ATRWMessageTrigger::HandleBeginOverlap
    );

    TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWMessageTrigger::HandleBeginOverlap
    );
}

void ATRWMessageTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if (!OtherActor || OtherActor == this)
    {
        return;
    }

    if (ActiveMessageWidget)
    {
        return;
    }

    if (bTriggerOnce && bHasTriggered)
    {
        return;
    }

    APawn* OverlappingPawn =
        Cast<APawn>(OtherActor);

    if (!OverlappingPawn)
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            OverlappingPawn->GetController()
        );

    if (!PlayerController ||
        !PlayerController->IsLocalController())
    {
        return;
    }

    ShowMessage(PlayerController);
}

void ATRWMessageTrigger::ShowMessage(
    APlayerController* PlayerController
)
{
    if (!MessageWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "WBP_Message could not be found "
                "at /Game/UI/WBP_Message."
            )
        );

        return;
    }

    ActiveMessageWidget =
        CreateWidget<UTRWMessageWidget>(
            PlayerController,
            MessageWidgetClass
        );

    if (!ActiveMessageWidget)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "Failed to create the message widget."
            )
        );

        return;
    }

    ActivePlayerController = PlayerController;

    UGameInstance* GameInstance =
        GetGameInstance();

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >()
        : nullptr;

    if (!LocalizationSubsystem)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "TRWLocalizationSubsystem was not found."
            )
        );

        ActiveMessageWidget->RemoveFromParent();
        ActiveMessageWidget = nullptr;
        ActivePlayerController = nullptr;
        return;
    }

    if (TextName.IsNone())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "TextName is not set on message trigger: %s"
            ),
            *GetName()
        );

        ActiveMessageWidget->RemoveFromParent();
        ActiveMessageWidget = nullptr;
        ActivePlayerController = nullptr;
        return;
    }

    ActiveMessageWidget->SetMessageText(
        LocalizationSubsystem->GetLocalizedText(
            TextName
        )
    );

    ActiveMessageWidget->SetMessageScale(
        MessageScale
    );

    ActiveMessageWidget->
        OnMessageClosed.RemoveDynamic(
            this,
            &ATRWMessageTrigger::HandleMessageClosed
        );

    ActiveMessageWidget->
        OnMessageClosed.AddUniqueDynamic(
            this,
            &ATRWMessageTrigger::HandleMessageClosed
        );

    ActiveMessageWidget->AddToViewport(200);

    if (MessageOpenSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            MessageOpenSound,
            MessageSoundVolume,
            MessageSoundPitch
        );
    }

    PlayerController->SetIgnoreMoveInput(true);
    PlayerController->SetIgnoreLookInput(true);
    PlayerController->FlushPressedKeys();

    FInputModeUIOnly InputMode;

    if (UWidget* FocusWidget =
        ActiveMessageWidget->
        GetPreferredFocusWidget())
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

    bHasTriggered = true;
}

void ATRWMessageTrigger::HandleMessageClosed()
{
    if (ActiveMessageWidget)
    {
        ActiveMessageWidget->
            OnMessageClosed.RemoveDynamic(
                this,
                &ATRWMessageTrigger::
                HandleMessageClosed
            );
    }

    if (ActivePlayerController)
    {
        ActivePlayerController->FlushPressedKeys();

        FInputModeGameOnly InputMode;

        ActivePlayerController->SetInputMode(
            InputMode
        );

        ATRWTitlePlayerController::ApplyGameplayCursorPolicy(
            ActivePlayerController
        );

        ActivePlayerController->
            SetIgnoreMoveInput(false);

        ActivePlayerController->
            SetIgnoreLookInput(false);
    }

    ActiveMessageWidget = nullptr;
    ActivePlayerController = nullptr;
}