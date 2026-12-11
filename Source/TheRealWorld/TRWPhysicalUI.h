#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWPhysicalUI.generated.h"

class USceneComponent;

UCLASS()
class THEREALWORLD_API ATRWPhysicalUI
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWPhysicalUI();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Physical UI"
    )
    virtual void SetPhysicalUIActive(
        bool bActive
    );

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Physical UI"
    )
    bool IsPhysicalUIActive() const;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI"
    )
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI"
    )
    bool bStartActive = false;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Physical UI"
    )
    FName PhysicalTextName = NAME_None;

private:
    void RefreshLocalizedText();

    bool bPhysicalUIActive = false;
};
