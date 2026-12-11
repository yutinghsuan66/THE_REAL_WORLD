#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TRWDatePaper.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UTRWProgressSubsystem;

UCLASS()
class THEREALWORLD_API ATRWDatePaper
    : public AActor
{
    GENERATED_BODY()

public:
    ATRWDatePaper();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper"
    )
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper"
    )
    TObjectPtr<UStaticMeshComponent> PaperMesh;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper"
    )
    TObjectPtr<UTextRenderComponent> DateText;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper"
    )
    TObjectPtr<UTextRenderComponent> LastDayText;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper|Text"
    )
    FText DayOneText;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper|Text"
    )
    FText DayTwoText;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper|Text"
    )
    FText DayThreeText;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Date Paper|Text"
    )
    FText LastDayLabelText;

private:
    UFUNCTION()
    void HandleDayChanged(
        int32 CurrentDay
    );

    void UpdateDateText(
        int32 CurrentDay
    );

    UPROPERTY(Transient)
    TObjectPtr<UTRWProgressSubsystem> ProgressSubsystem;
};
