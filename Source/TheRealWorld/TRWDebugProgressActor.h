#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "TRWDebugProgressActor.generated.h"

UCLASS()
class THEREALWORLD_API ATRWDebugProgressActor
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWDebugProgressActor();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Debug"
    )
    FGameplayTagContainer InitialProgressTags;
};
