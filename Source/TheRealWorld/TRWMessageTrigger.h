#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWMessageTrigger.generated.h"

class APlayerController;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
class UTRWMessageWidget;

UCLASS()
class THEREALWORLD_API ATRWMessageTrigger : public AActor
{
    GENERATED_BODY()

public:
    ATRWMessageTrigger();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
    TObjectPtr<UBoxComponent> TriggerBox;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Message"
    )
    FName TextName;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Message",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
            )
    )
    float MessageScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message")
    bool bTriggerOnce = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Message Sound")
    TObjectPtr<USoundBase> MessageOpenSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Message Sound",
        meta = (ClampMin = "0.0")
    )
    float MessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Message Sound",
        meta = (ClampMin = "0.01")
    )
    float MessageSoundPitch = 1.0f;

private:
    UPROPERTY()
    TSubclassOf<UTRWMessageWidget> MessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget> ActiveMessageWidget;

    UPROPERTY()
    TObjectPtr<APlayerController> ActivePlayerController;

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

    UFUNCTION()
    void HandleMessageClosed();

    void ShowMessage(APlayerController* PlayerController);
};