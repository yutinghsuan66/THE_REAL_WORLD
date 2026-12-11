#include "TRWGlitchArea.h"

#include "TRWProgressSubsystem.h"

#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

ATRWGlitchArea::ATRWGlitchArea()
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
            150.0f
        )
    );

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    TriggerBox->SetGenerateOverlapEvents(false);

    GlitchPostProcess =
        CreateDefaultSubobject<
            UPostProcessComponent
        >(
            TEXT("GlitchPostProcess")
        );

    GlitchPostProcess->SetupAttachment(
        TriggerBox
    );

    GlitchPostProcess->bUnbound = true;

    GlitchPostProcess->BlendWeight = 0.0f;

    GlitchPostProcess->Priority = 100.0f;
}

void ATRWGlitchArea::BeginPlay()
{
    Super::BeginPlay();

    GlitchPostProcess->
        Settings.
        WeightedBlendables.
        Array.
        Reset();

    if (GlitchMaterial)
    {
        GlitchPostProcess->
            Settings.
            WeightedBlendables.
            Array.
            Add(
                FWeightedBlendable(
                    1.0f,
                    GlitchMaterial
                )
            );
    }

    GetWorldTimerManager().SetTimer(
        CheckTimerHandle,
        this,
        &ATRWGlitchArea::CheckPlayerPosition,
        0.05f,
        true
    );
}

void ATRWGlitchArea::CheckPlayerPosition()
{
    if (bHasTriggered)
    {
        return;
    }

    if (!GlitchMaterial)
    {
        return;
    }

    if (!IsCorrectDay())
    {
        return;
    }

    if (!IsPlayerInsideArea())
    {
        return;
    }

    StartFlashSequence();
}

bool ATRWGlitchArea::IsPlayerInsideArea() const
{
    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(
            this,
            0
        );

    if (!IsValid(PlayerPawn) ||
        !TriggerBox)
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
        TriggerBox->
        GetUnscaledBoxExtent();

    return
        FMath::Abs(LocalPlayerLocation.X) <=
            BoxExtent.X &&
        FMath::Abs(LocalPlayerLocation.Y) <=
            BoxExtent.Y &&
        FMath::Abs(LocalPlayerLocation.Z) <=
            BoxExtent.Z;
}

bool ATRWGlitchArea::IsCorrectDay() const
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

void ATRWGlitchArea::StartFlashSequence()
{
    bHasTriggered = true;

    CompletedFlashCount = 0;

    GetWorldTimerManager().ClearTimer(
        CheckTimerHandle
    );

    if (GlitchSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            GlitchSound,
            GlitchSoundVolume,
            GlitchSoundPitch
        );
    }

    TurnGlitchOn();
}

void ATRWGlitchArea::TurnGlitchOn()
{
    GlitchPostProcess->BlendWeight = 1.0f;

    GetWorldTimerManager().SetTimer(
        FlashTimerHandle,
        this,
        &ATRWGlitchArea::TurnGlitchOff,
        FMath::Max(
            0.01f,
            OnDuration
        ),
        false
    );
}

void ATRWGlitchArea::TurnGlitchOff()
{
    GlitchPostProcess->BlendWeight = 0.0f;

    ++CompletedFlashCount;

    if (CompletedFlashCount >=
        FMath::Max(
            1,
            FlashCount
        ))
    {
        FinishFlashSequence();
        return;
    }

    if (OffDuration <= 0.0f)
    {
        TurnGlitchOn();
        return;
    }

    GetWorldTimerManager().SetTimer(
        FlashTimerHandle,
        this,
        &ATRWGlitchArea::TurnGlitchOn,
        OffDuration,
        false
    );
}

void ATRWGlitchArea::FinishFlashSequence()
{
    GlitchPostProcess->BlendWeight = 0.0f;

    GetWorldTimerManager().ClearTimer(
        FlashTimerHandle
    );
}
