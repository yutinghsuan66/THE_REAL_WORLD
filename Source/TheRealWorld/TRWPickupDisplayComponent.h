#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWInteractableComponent.h"
#include "TRWPickupDisplayComponent.generated.h"

class UTexture2D;
class UStaticMesh;

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWPickupDisplayComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWPickupDisplayComponent();

    UFUNCTION(
        BlueprintPure,
        Category = "Collected Item UI"
    )
    bool ShouldShowInCollectedUI() const;

    UFUNCTION(
        BlueprintPure,
        Category = "Collected Item UI"
    )
    UTexture2D* GetItemIcon() const;

    UFUNCTION(
        BlueprintPure,
        Category = "Collected Item UI"
    )
    FText GetDisplayName() const;

    UStaticMesh* ResolvePreviewMesh() const;
    FRotator GetPreviewRotation() const { return PreviewRotation; }
    float GetPreviewZoom() const { return PreviewZoom; }

    float GetOutlineWidth() const { return NumericOutlineWidth; }
    virtual void PostLoad() override;

    int32 GetHighlightStencilValue() const
    {
        return TRWHighlightStencilValue(HighlightThickness);
    }

protected:
    UPROPERTY()
    ETRWHighlightThickness HighlightThickness = ETRWHighlightThickness::Normal;

    UPROPERTY()
    float OutlineWidth = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TRW|Highlight",
        meta = (DisplayName = "Outline Width", ClampMin = "0.0", ClampMax = "12.0",
            ToolTip = "Width of this actor's focus outline. Zero hides the outline."))
    float NumericOutlineWidth = 6.0f;


    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup Preview")
    TObjectPtr<UStaticMesh> PreviewMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup Preview")
    FRotator PreviewRotation = FRotator(0.0, -35.0, -12.0);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup Preview", meta = (ClampMin = "0.25", ClampMax = "2.0"))
    float PreviewZoom = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Collected Item UI"
    )
    bool bShowInCollectedUI = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Collected Item UI"
    )
    TObjectPtr<UTexture2D> ItemIcon;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collected Item UI",
        meta = (ToolTip = "Row name in DT_Localization for this item's name. Leave empty to use Display Name."))
    FName DisplayNameTextName = NAME_None;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Collected Item UI"
    )
    FText DisplayName;
};
