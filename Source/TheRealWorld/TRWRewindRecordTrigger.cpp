#include "TRWRewindRecordTrigger.h"

#include "TRWRewindSubsystem.h"

#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRewindRecordTrigger,
    Log,
    All
);

ATRWRewindRecordTrigger::
ATRWRewindRecordTrigger()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("TriggerBox")
        );

    SetRootComponent(TriggerBox);

    TriggerBox->SetBoxExtent(
        FVector(
            150.0f,
            150.0f,
            120.0f
        )
    );

    ConfigureTriggerCollision();
}

void ATRWRewindRecordTrigger::BeginPlay()
{
    Super::BeginPlay();

    ConfigureTriggerCollision();
}

void ATRWRewindRecordTrigger::
NotifyActorBeginOverlap(
    AActor* OtherActor
)
{
    Super::NotifyActorBeginOverlap(
        OtherActor
    );

    if (bHasTriggered)
    {
        return;
    }

    APawn* PlayerPawn =
        Cast<APawn>(
            OtherActor
        );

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

    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return;
    }

    UTRWRewindSubsystem* RewindSubsystem =
        GameInstance->GetSubsystem<
            UTRWRewindSubsystem
        >();

    if (!RewindSubsystem)
    {
        return;
    }

    if (!RewindSubsystem->StartRecording())
    {
        return;
    }

    bHasTriggered = true;

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    UE_LOG(
        LogTRWRewindRecordTrigger,
        Display,
        TEXT(
            "Rewind recording trigger activated. Actor: %s"
        ),
        *GetName()
    );
}

void ATRWRewindRecordTrigger::
ConfigureTriggerCollision()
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
