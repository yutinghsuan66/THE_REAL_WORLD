#include "TRWSoundTrigger.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ATRWSoundTrigger::ATRWSoundTrigger()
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
}

void ATRWSoundTrigger::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWSoundTrigger::HandleBeginOverlap
    );
}

void ATRWSoundTrigger::HandleBeginOverlap(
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

    if (bTriggerOnce && bHasTriggered)
    {
        return;
    }

    APawn* OverlappingPawn = Cast<APawn>(OtherActor);

    if (!OverlappingPawn || !OverlappingPawn->IsPlayerControlled())
    {
        return;
    }

    if (!SoundToPlay)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("SoundToPlay is not assigned on %s."),
            *GetName()
        );

        return;
    }

    bHasTriggered = true;

    UGameplayStatics::PlaySoundAtLocation(
        this,
        SoundToPlay,
        GetActorLocation(),
        VolumeMultiplier,
        PitchMultiplier,
        0.0f,
        AttenuationSettings
    );
}