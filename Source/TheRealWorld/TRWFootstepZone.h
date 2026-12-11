#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWFootstepZone.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;

UCLASS()
class THEREALWORLD_API ATRWFootstepZone
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWFootstepZone();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Footsteps",
        meta = (AllowPrivateAccess = "true")
    )
    TArray<TObjectPtr<USoundBase>> FootstepSounds;

    UFUNCTION()
    void HandleBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    UFUNCTION()
    void HandleEndOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex
    );
};