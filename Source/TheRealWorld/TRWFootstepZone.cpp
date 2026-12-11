#include "TRWFootstepZone.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "TRWFootstepComponent.h"

ATRWFootstepZone::ATRWFootstepZone()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("TriggerBox")
        );

    SetRootComponent(TriggerBox);

    TriggerBox->SetBoxExtent(
        FVector(
            200.0f,
            200.0f,
            100.0f
        )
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
}

void ATRWFootstepZone::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.AddDynamic(
        this,
        &ATRWFootstepZone::HandleBeginOverlap
    );

    TriggerBox->OnComponentEndOverlap.AddDynamic(
        this,
        &ATRWFootstepZone::HandleEndOverlap
    );
}

void ATRWFootstepZone::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    ACharacter* Character =
        Cast<ACharacter>(OtherActor);

    if (!Character)
    {
        return;
    }

    UTRWFootstepComponent* FootstepComponent =
        Character->FindComponentByClass<
        UTRWFootstepComponent
        >();

    if (!FootstepComponent)
    {
        return;
    }

    FootstepComponent->AddFootstepSoundOverride(
        this,
        FootstepSounds
    );
}

void ATRWFootstepZone::HandleEndOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex
)
{
    if (
        !OtherActor
        || TriggerBox->IsOverlappingActor(OtherActor)
        )
    {
        return;
    }

    ACharacter* Character =
        Cast<ACharacter>(OtherActor);

    if (!Character)
    {
        return;
    }

    UTRWFootstepComponent* FootstepComponent =
        Character->FindComponentByClass<
        UTRWFootstepComponent
        >();

    if (!FootstepComponent)
    {
        return;
    }

    FootstepComponent->RemoveFootstepSoundOverride(
        this
    );
}