#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWSoundTrigger.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class THEREALWORLD_API ATRWSoundTrigger : public AActor
{
    GENERATED_BODY()

public:
    ATRWSoundTrigger();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> SoundToPlay;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Sound",
        meta = (ClampMin = "0.0")
    )
    float VolumeMultiplier = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Sound",
        meta = (ClampMin = "0.01")
    )
    float PitchMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundAttenuation> AttenuationSettings;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
    bool bTriggerOnce = true;

private:
    bool bHasTriggered = false;

    UFUNCTION()
    void HandleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );
};