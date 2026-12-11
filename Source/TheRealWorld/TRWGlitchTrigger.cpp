#include "TRWGlitchTrigger.h"

#include "TRWProgressSubsystem.h"

#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

ATRWGlitchTrigger::ATRWGlitchTrigger()
{
    PrimaryActorTick.bCanEverTick = true;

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

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    TriggerBox->SetGenerateOverlapEvents(false);
}

void ATRWGlitchTrigger::Tick(
    float DeltaTime
)
{
    Super::Tick(DeltaTime);

    if (bHasTriggered)
    {
        return;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            this,
            0
        );

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    if (!IsPlayerInsideTrigger(PlayerPawn))
    {
        return;
    }

    if (!CanTriggerOnCurrentDay())
    {
        return;
    }

    if (!IsValid(GlitchPostProcessVolume))
    {
        return;
    }

    StartGlitch();
}

bool ATRWGlitchTrigger::IsPlayerInsideTrigger(
    const APawn* PlayerPawn
) const
{
    if (!TriggerBox ||
        !IsValid(PlayerPawn))
    {
        return false;
    }

    const FVector LocalPlayerLocation =
        TriggerBox->
        GetComponentTransform().
        InverseTransformPosition(
            PlayerPawn->GetActorLocation()
        );

    const FVector BoxExtent =
        TriggerBox->GetUnscaledBoxExtent();

    return
        FMath::Abs(LocalPlayerLocation.X) <= BoxExtent.X &&
        FMath::Abs(LocalPlayerLocation.Y) <= BoxExtent.Y &&
        FMath::Abs(LocalPlayerLocation.Z) <= BoxExtent.Z;
}

bool ATRWGlitchTrigger::CanTriggerOnCurrentDay() const
{
    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return false;
    }

    UTRWProgressSubsystem* ProgressSubsystem =
        GameInstance->GetSubsystem<
            UTRWProgressSubsystem
        >();

    if (!ProgressSubsystem)
    {
        return false;
    }

    return
        ProgressSubsystem->GetCurrentDay() ==
        TriggerDay;
}

void ATRWGlitchTrigger::StartGlitch()
{
    bHasTriggered = true;

    SetActorTickEnabled(false);

    if (GlitchSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            GlitchSound,
            GlitchSoundVolume,
            GlitchSoundPitch
        );
    }

    OriginalBlendWeight =
        GlitchPostProcessVolume->BlendWeight;

    bOriginalUnbound =
        GlitchPostProcessVolume->bUnbound;

    GlitchPostProcessVolume->bUnbound = true;

    GlitchPostProcessVolume->BlendWeight = 1.0f;

    if (EffectDuration <= 0.0f)
    {
        EndGlitch();
        return;
    }

    GetWorldTimerManager().SetTimer(
        GlitchTimerHandle,
        this,
        &ATRWGlitchTrigger::EndGlitch,
        EffectDuration,
        false
    );
}

void ATRWGlitchTrigger::EndGlitch()
{
    if (!IsValid(GlitchPostProcessVolume))
    {
        return;
    }

    GlitchPostProcessVolume->BlendWeight =
        OriginalBlendWeight;

    GlitchPostProcessVolume->bUnbound =
        bOriginalUnbound;
}
