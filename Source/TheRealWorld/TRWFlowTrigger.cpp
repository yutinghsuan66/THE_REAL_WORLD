#include "TRWFlowTrigger.h"

#include "TRWFlowEventComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWFlowTrigger,
    Log,
    All
);

ATRWFlowTrigger::ATRWFlowTrigger()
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

    FlowEventComponent =
        CreateDefaultSubobject<UTRWFlowEventComponent>(
            TEXT("FlowEventComponent")
        );
}

void ATRWFlowTrigger::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWFlowTrigger::HandleBeginOverlap
    );
}

void ATRWFlowTrigger::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    APawn* OverlappingPawn =
        Cast<APawn>(OtherActor);

    if (!OverlappingPawn ||
        !OverlappingPawn->IsPlayerControlled())
    {
        return;
    }

    if (!FlowEventComponent)
    {
        UE_LOG(
            LogTRWFlowTrigger,
            Warning,
            TEXT(
                "Flow event component is missing on actor: %s"
            ),
            *GetName()
        );

        return;
    }

    const bool bActivated =
        FlowEventComponent->TryActivate();

    if (!bActivated)
    {
        UE_LOG(
            LogTRWFlowTrigger,
            Verbose,
            TEXT(
                "Flow trigger conditions were not met on actor: %s"
            ),
            *GetName()
        );

        return;
    }

    UE_LOG(
        LogTRWFlowTrigger,
        Display,
        TEXT(
            "Flow trigger activated on actor: %s"
        ),
        *GetName()
    );

    OnFlowTriggered();
}