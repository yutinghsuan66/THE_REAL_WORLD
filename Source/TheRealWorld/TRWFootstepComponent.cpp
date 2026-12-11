#include "TRWFootstepComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UTRWFootstepComponent::UTRWFootstepComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UTRWFootstepComponent::BeginPlay()
{
    Super::BeginPlay();

    OwnerCharacter = Cast<ACharacter>(GetOwner());

    if (!OwnerCharacter)
    {
        SetComponentTickEnabled(false);
        return;
    }

    CharacterMovement =
        OwnerCharacter->GetCharacterMovement();

    if (!CharacterMovement)
    {
        SetComponentTickEnabled(false);
    }
}

void UTRWFootstepComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    if (!OwnerCharacter || !CharacterMovement)
    {
        return;
    }

    const TArray<TObjectPtr<USoundBase>>&
        ActiveFootstepSounds =
        GetActiveFootstepSounds();

    if (ActiveFootstepSounds.IsEmpty())
    {
        return;
    }

    const float HorizontalSpeed =
        OwnerCharacter->GetVelocity().Size2D();

    const bool bCanPlayFootsteps =
        CharacterMovement->IsMovingOnGround()
        && HorizontalSpeed >= MinMoveSpeed;

    if (!bCanPlayFootsteps)
    {
        TimeSinceLastStep = 0.0f;
        return;
    }

    TimeSinceLastStep += DeltaTime;

    const float CurrentStepInterval =
        GetCurrentStepInterval(HorizontalSpeed);

    if (TimeSinceLastStep < CurrentStepInterval)
    {
        return;
    }

    TimeSinceLastStep = 0.0f;
    PlayFootstep();
}

void UTRWFootstepComponent::AddFootstepSoundOverride(
    AActor* SourceActor,
    const TArray<TObjectPtr<USoundBase>>& NewFootstepSounds
)
{
    if (!SourceActor)
    {
        return;
    }

    FootstepSoundOverrides.RemoveAll(
        [SourceActor](
            const FFootstepSoundOverride& Override
            )
        {
            return Override.SourceActor.Get()
                == SourceActor;
        }
    );

    if (!NewFootstepSounds.IsEmpty())
    {
        FFootstepSoundOverride& NewOverride =
            FootstepSoundOverrides.Emplace_GetRef();

        NewOverride.SourceActor = SourceActor;
        NewOverride.Sounds = NewFootstepSounds;
    }

    TimeSinceLastStep = 0.0f;
    LastSoundIndex = INDEX_NONE;
}

void UTRWFootstepComponent::RemoveFootstepSoundOverride(
    AActor* SourceActor
)
{
    if (!SourceActor)
    {
        return;
    }

    FootstepSoundOverrides.RemoveAll(
        [SourceActor](
            const FFootstepSoundOverride& Override
            )
        {
            return Override.SourceActor.Get()
                == SourceActor;
        }
    );

    TimeSinceLastStep = 0.0f;
    LastSoundIndex = INDEX_NONE;
}

const TArray<TObjectPtr<USoundBase>>&
UTRWFootstepComponent::GetActiveFootstepSounds()
{
    for (
        int32 Index =
        FootstepSoundOverrides.Num() - 1;
        Index >= 0;
        --Index
        )
    {
        FFootstepSoundOverride& Override =
            FootstepSoundOverrides[Index];

        if (
            !Override.SourceActor.IsValid()
            || Override.Sounds.IsEmpty()
            )
        {
            FootstepSoundOverrides.RemoveAt(Index);
            continue;
        }

        return Override.Sounds;
    }

    return FootstepSounds;
}

float UTRWFootstepComponent::GetCurrentStepInterval(
    float HorizontalSpeed
) const
{
    const float SafeRunSpeed =
        FMath::Max(
            RunSpeed,
            MinMoveSpeed + 1.0f
        );

    const float SpeedAlpha =
        FMath::GetMappedRangeValueClamped(
            FVector2D(
                MinMoveSpeed,
                SafeRunSpeed
            ),
            FVector2D(
                0.0f,
                1.0f
            ),
            HorizontalSpeed
        );

    return FMath::Lerp(
        WalkStepInterval,
        RunStepInterval,
        SpeedAlpha
    );
}

void UTRWFootstepComponent::PlayFootstep()
{
    const TArray<TObjectPtr<USoundBase>>&
        ActiveFootstepSounds =
        GetActiveFootstepSounds();

    const int32 SoundCount =
        ActiveFootstepSounds.Num();

    if (SoundCount <= 0)
    {
        return;
    }

    int32 SoundIndex = 0;

    if (SoundCount > 1)
    {
        do
        {
            SoundIndex = FMath::RandRange(
                0,
                SoundCount - 1
            );
        } while (SoundIndex == LastSoundIndex);
    }

    USoundBase* SelectedSound =
        ActiveFootstepSounds[SoundIndex].Get();

    if (!SelectedSound)
    {
        return;
    }

    LastSoundIndex = SoundIndex;

    const float SafeMinimumPitch =
        FMath::Min(
            MinimumPitch,
            MaximumPitch
        );

    const float SafeMaximumPitch =
        FMath::Max(
            MinimumPitch,
            MaximumPitch
        );

    const float PitchMultiplier =
        FMath::FRandRange(
            SafeMinimumPitch,
            SafeMaximumPitch
        );

    UGameplayStatics::PlaySoundAtLocation(
        this,
        SelectedSound,
        OwnerCharacter->GetActorLocation(),
        VolumeMultiplier,
        PitchMultiplier,
        0.0f,
        AttenuationSettings
    );
}