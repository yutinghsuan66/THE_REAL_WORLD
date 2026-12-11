#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWPhysicalUICloseComponent.generated.h"

class ATRWPhysicalUI;
class USoundBase;

UCLASS(
    ClassGroup = (TRW),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWPhysicalUICloseComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWPhysicalUICloseComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Physical UI Close"
    )
    void ClosePhysicalUI();

protected:
    UPROPERTY(
        EditInstanceOnly,
        BlueprintReadOnly,
        Category = "TRW|Physical UI Close"
    )
    TObjectPtr<ATRWPhysicalUI> TargetPhysicalUI;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI Close|Sound"
    )
    TObjectPtr<USoundBase> CloseSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI Close|Sound",
        meta = (ClampMin = "0.0")
    )
    float CloseSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI Close|Sound",
        meta = (ClampMin = "0.01")
    )
    float CloseSoundPitch = 1.0f;
};
