#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWRewindRecordTrigger.generated.h"

class UBoxComponent;

UCLASS()
class THEREALWORLD_API ATRWRewindRecordTrigger
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWRewindRecordTrigger();

protected:
    virtual void BeginPlay() override;

    virtual void NotifyActorBeginOverlap(
        AActor* OtherActor
    ) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Rewind"
    )
    TObjectPtr<UBoxComponent> TriggerBox;

private:
    void ConfigureTriggerCollision();

    bool bHasTriggered = false;
};
