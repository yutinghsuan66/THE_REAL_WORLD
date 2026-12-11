#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWFlowTrigger.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class UTRWFlowEventComponent;

UCLASS()
class THEREALWORLD_API ATRWFlowTrigger : public AActor
{
    GENERATED_BODY()

public:
    ATRWFlowTrigger();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flow")
    TObjectPtr<UTRWFlowEventComponent> FlowEventComponent;

    UFUNCTION(BlueprintImplementableEvent, Category = "TRW|Flow")
    void OnFlowTriggered();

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
};