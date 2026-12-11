#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWPickupComponent.generated.h"

class AActor;
class APlayerController;
class USoundBase;
class UUserWidget;
class UTexture2D;
class UTRWCollectedItemsWidget;

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWPickupComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Collected Items")
    void RemoveCollectedItemIcon(UTexture2D* ItemIcon);

    UTRWPickupComponent();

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
        Category = "Pickup",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float PickupDistance = 200.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Pickup",
        meta = (
            ClampMin = "0.1",
            ClampMax = "89.0",
            UIMin = "0.1",
            UIMax = "45.0"
        )
    )
    float PickupAngleDegrees = 8.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Interaction Search",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float InteractionSearchDistance = 1000.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Pickup Debug"
    )
    bool bDrawPickupDebug = false;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Pickup Prompt"
    )
    float PromptHeightOffset = 20.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Pickup Sound"
    )
    TObjectPtr<USoundBase> PickupSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Pickup Sound",
        meta = (ClampMin = "0.0")
    )
    float PickupSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Pickup Sound",
        meta = (ClampMin = "0.01")
    )
    float PickupSoundPitch = 1.0f;

private:
    UPROPERTY()
    TObjectPtr<class UMaterialParameterCollection> FocusedOutlineParameters;

    UPROPERTY()
    TObjectPtr<AActor> OwnerActor;

    UPROPERTY()
    TObjectPtr<APlayerController> PlayerController;

    UPROPERTY()
    TSubclassOf<UUserWidget> PickupPromptWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> PickupPromptWidget;

    UPROPERTY()
    TObjectPtr<AActor> CurrentPickupActor;

    UPROPERTY(
        EditAnywhere,
        Category = "Collected Items UI"
    )
    TSoftClassPtr<UTRWCollectedItemsWidget>
        CollectedItemsWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWCollectedItemsWidget>
        CollectedItemsWidget;

    AActor* FindLookedAtPickupActor() const;

    void EnsurePromptWidgetCreated();

    void UpdatePromptPosition();

    void HidePrompt();

    void EnsureCollectedItemsWidgetCreated();

    void AddPickupToCollectedItemsUI(
        AActor* PickupActor
    );

    void TryUseCurrentActor();

    void TryPickup();
};

