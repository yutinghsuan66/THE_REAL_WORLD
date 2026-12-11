#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWLevelFadeInActor.generated.h"

class APlayerController;

UCLASS()
class THEREALWORLD_API ATRWLevelFadeInActor
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWLevelFadeInActor();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Fade In",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float FadeDelay = 0.1f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Fade In",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
            )
    )
    float FadeDuration = 0.5f;

private:
    void StartFadeIn();

    void FinishFadeIn();

    UPROPERTY()
    TObjectPtr<APlayerController>
        PlayerController;

    FTimerHandle FadeDelayTimerHandle;

    FTimerHandle FadeCompleteTimerHandle;
};