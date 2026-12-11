#include "TRWRouteMapWidget.h"

#include "TRWRouteHistorySubsystem.h"

#include "Engine/GameInstance.h"
#include "Rendering/DrawElements.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWRouteMap,
    Log,
    All
);

void UTRWRouteMapWidget::NativeConstruct()
{
    Super::NativeConstruct();

    UGameInstance* GameInstance =
        GetGameInstance();

    if (GameInstance)
    {
        RouteHistorySubsystem =
            GameInstance->GetSubsystem<
                UTRWRouteHistorySubsystem
            >();
    }

    if (!RouteHistorySubsystem)
    {
        UE_LOG(
            LogTRWRouteMap,
            Warning,
            TEXT(
                "Route history subsystem is unavailable."
            )
        );

        return;
    }

    UE_LOG(
        LogTRWRouteMap,
        Display,
        TEXT(
            "Route map initialized. "
            "Day 1 points: %d, "
            "Day 2 points: %d, "
            "Day 3 points: %d"
        ),
        RouteHistorySubsystem->
            GetRoutePointCount(1),
        RouteHistorySubsystem->
            GetRoutePointCount(2),
        RouteHistorySubsystem->
            GetRoutePointCount(3)
    );
}

int32 UTRWRouteMapWidget::NativePaint(
    const FPaintArgs& Args,
    const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId,
    const FWidgetStyle& InWidgetStyle,
    bool bParentEnabled
) const
{
    int32 CurrentLayerId =
        Super::NativePaint(
            Args,
            AllottedGeometry,
            MyCullingRect,
            OutDrawElements,
            LayerId,
            InWidgetStyle,
            bParentEnabled
        );

    if (!RouteHistorySubsystem)
    {
        return CurrentLayerId;
    }

    const TArray<FVector> Day1Route =
        RouteHistorySubsystem->
            GetRouteForDay(1);

    const TArray<FVector> Day2Route =
        RouteHistorySubsystem->
            GetRouteForDay(2);

    const TArray<FVector> Day3Route =
        RouteHistorySubsystem->
            GetRouteForDay(3);

    CurrentLayerId = DrawRoute(
        Day1Route,
        Day1LineColor,
        AllottedGeometry,
        OutDrawElements,
        CurrentLayerId + 1
    );

    CurrentLayerId = DrawRoute(
        Day2Route,
        Day2LineColor,
        AllottedGeometry,
        OutDrawElements,
        CurrentLayerId + 1
    );

    CurrentLayerId = DrawRoute(
        Day3Route,
        Day3LineColor,
        AllottedGeometry,
        OutDrawElements,
        CurrentLayerId + 1
    );

    return CurrentLayerId;
}

FVector2D UTRWRouteMapWidget::WorldToMapPosition(
    const FVector& WorldLocation,
    const FVector2D& WidgetSize
) const
{
    const float WorldWidth =
        MapWorldMax.X - MapWorldMin.X;

    const float WorldHeight =
        MapWorldMax.Y - MapWorldMin.Y;

    if (FMath::IsNearlyZero(WorldWidth) ||
        FMath::IsNearlyZero(WorldHeight))
    {
        return FVector2D::ZeroVector;
    }

    float NormalizedX =
        (WorldLocation.X - MapWorldMin.X) /
        WorldWidth;

    float NormalizedY =
        (WorldLocation.Y - MapWorldMin.Y) /
        WorldHeight;

    NormalizedX =
        FMath::Clamp(
            NormalizedX,
            0.0f,
            1.0f
        );

    NormalizedY =
        FMath::Clamp(
            NormalizedY,
            0.0f,
            1.0f
        );

    if (bFlipHorizontal)
    {
        NormalizedX =
            1.0f - NormalizedX;
    }

    if (bFlipVertical)
    {
        NormalizedY =
            1.0f - NormalizedY;
    }

    const float SafePadding =
        FMath::Max(
            MapPadding,
            0.0f
        );

    const FVector2D DrawableSize(
        FMath::Max(
            WidgetSize.X -
                SafePadding * 2.0f,
            0.0f
        ),
        FMath::Max(
            WidgetSize.Y -
                SafePadding * 2.0f,
            0.0f
        )
    );

    return FVector2D(
        SafePadding +
            NormalizedX *
                DrawableSize.X,
        SafePadding +
            NormalizedY *
                DrawableSize.Y
    );
}

int32 UTRWRouteMapWidget::DrawRoute(
    const TArray<FVector>& Route,
    const FLinearColor& LineColor,
    const FGeometry& AllottedGeometry,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId
) const
{
    if (Route.Num() < 2)
    {
        return LayerId;
    }

    const FVector2D WidgetSize =
        AllottedGeometry.GetLocalSize();

    if (WidgetSize.X <= 0.0f ||
        WidgetSize.Y <= 0.0f)
    {
        return LayerId;
    }

    TArray<FVector2D> LinePoints;
    LinePoints.Reserve(Route.Num());

    for (const FVector& WorldLocation : Route)
    {
        LinePoints.Add(
            WorldToMapPosition(
                WorldLocation,
                WidgetSize
            )
        );
    }

    FSlateDrawElement::MakeLines(
        OutDrawElements,
        LayerId,
        AllottedGeometry.ToPaintGeometry(),
        LinePoints,
        ESlateDrawEffect::None,
        LineColor,
        true,
        FMath::Max(
            LineThickness,
            0.5f
        )
    );

    return LayerId;
}
