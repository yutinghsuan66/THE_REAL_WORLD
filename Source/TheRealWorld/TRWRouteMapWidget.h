#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TRWRouteMapWidget.generated.h"

class UTRWRouteHistorySubsystem;

UCLASS()
class THEREALWORLD_API UTRWRouteMapWidget
    : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    virtual int32 NativePaint(
        const FPaintArgs& Args,
        const FGeometry& AllottedGeometry,
        const FSlateRect& MyCullingRect,
        FSlateWindowElementList& OutDrawElements,
        int32 LayerId,
        const FWidgetStyle& InWidgetStyle,
        bool bParentEnabled
    ) const override;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map"
    )
    FVector2D MapWorldMin =
        FVector2D(-5000.0f, -5000.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map"
    )
    FVector2D MapWorldMax =
        FVector2D(5000.0f, 5000.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map"
    )
    bool bFlipHorizontal = false;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map"
    )
    bool bFlipVertical = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float MapPadding = 8.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map|Day 1"
    )
    FLinearColor Day1LineColor =
        FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map|Day 2"
    )
    FLinearColor Day2LineColor =
        FLinearColor(0.2f, 0.8f, 1.0f, 1.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map|Day 3"
    )
    FLinearColor Day3LineColor =
        FLinearColor(1.0f, 0.85f, 0.2f, 1.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Route Map",
        meta = (
            ClampMin = "0.5",
            UIMin = "1.0",
            UIMax = "12.0"
        )
    )
    float LineThickness = 3.0f;

private:
    FVector2D WorldToMapPosition(
        const FVector& WorldLocation,
        const FVector2D& WidgetSize
    ) const;

    int32 DrawRoute(
        const TArray<FVector>& Route,
        const FLinearColor& LineColor,
        const FGeometry& AllottedGeometry,
        FSlateWindowElementList& OutDrawElements,
        int32 LayerId
    ) const;

    UPROPERTY()
    TObjectPtr<UTRWRouteHistorySubsystem>
        RouteHistorySubsystem;
};
