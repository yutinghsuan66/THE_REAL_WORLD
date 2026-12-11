#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWBGMZone.generated.h"

class APawn;
class UAudioComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;

UCLASS()
class THEREALWORLD_API ATRWBGMZone : public AActor
{
    GENERATED_BODY()

public:
    ATRWBGMZone();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|BGM Zone"
    )
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|BGM Zone"
    )
    TObjectPtr<USoundBase> BGM;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|BGM Zone",
        meta = (ClampMin = "0.0")
    )
    float BGMVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|BGM Zone",
        meta = (ClampMin = "0.01")
    )
    float BGMPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|BGM Zone"
    )
    bool bLoopWhileInside = true;

private:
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

    UFUNCTION()
    void HandleBGMFinished();

    bool IsLocalPlayerPawn(
        AActor* Actor,
        APawn*& OutPawn
    ) const;

    void StartBGM();

    void StopBGM();

    UPROPERTY()
    TObjectPtr<UAudioComponent> ActiveBGMComponent;

    TWeakObjectPtr<APawn> ActivePlayerPawn;
};
