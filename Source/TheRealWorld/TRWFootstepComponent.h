#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWFootstepComponent.generated.h"

class AActor;
class ACharacter;
class UCharacterMovementComponent;
class USoundAttenuation;
class USoundBase;

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWFootstepComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWFootstepComponent();

    void AddFootstepSoundOverride(
        AActor* SourceActor,
        const TArray<TObjectPtr<USoundBase>>& NewFootstepSounds
    );

    void RemoveFootstepSoundOverride(
        AActor* SourceActor
    );

protected:
    virtual void BeginPlay() override;

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps"
    )
    TArray<TObjectPtr<USoundBase>> FootstepSounds;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.0")
    )
    float MinMoveSpeed = 10.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.05")
    )
    float WalkStepInterval = 0.52f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.05")
    )
    float RunStepInterval = 0.32f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "1.0")
    )
    float RunSpeed = 450.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.0")
    )
    float VolumeMultiplier = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.01")
    )
    float MinimumPitch = 0.95f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (ClampMin = "0.01")
    )
    float MaximumPitch = 1.05f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps"
    )
    TObjectPtr<USoundAttenuation> AttenuationSettings;

private:
    struct FFootstepSoundOverride
    {
        TWeakObjectPtr<AActor> SourceActor;
        TArray<TObjectPtr<USoundBase>> Sounds;
    };

    UPROPERTY()
    TObjectPtr<ACharacter> OwnerCharacter;

    UPROPERTY()
    TObjectPtr<UCharacterMovementComponent> CharacterMovement;

    TArray<FFootstepSoundOverride> FootstepSoundOverrides;

    float TimeSinceLastStep = 0.0f;
    int32 LastSoundIndex = INDEX_NONE;

    void PlayFootstep();

    float GetCurrentStepInterval(
        float HorizontalSpeed
    ) const;

    const TArray<TObjectPtr<USoundBase>>&
        GetActiveFootstepSounds();
};