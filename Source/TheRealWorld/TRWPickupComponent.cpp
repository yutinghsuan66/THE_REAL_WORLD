#include "TRWPickupComponent.h"

#include "TRWFlowEventComponent.h"
#include "TRWInteractableComponent.h"
#include "TRWCollectedItemsWidget.h"
#include "TRWPickupDisplayComponent.h"
#include "TRWTitlePlayerController.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PrimitiveComponent.h"
#include "Components/Widget.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "SceneView.h"
#include "UnrealClient.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FVector2D PromptAlignment(0.5, 1.0);
    constexpr int32 DefaultHighlightStencilValue = 1;
    constexpr int32 CustomHighlightStencilValue = 4;
    const FName FocusedOutlineWidthName(TEXT("FocusedOutlineWidth"));

    bool GetInteractionTargetLocation(
        AActor* Actor,
        FVector& OutLocation,
        FVector& OutExtent
    )
    {
        if (!IsValid(Actor))
        {
            return false;
        }

        TArray<UPrimitiveComponent*> PrimitiveComponents;

        Actor->GetComponents<UPrimitiveComponent>(
            PrimitiveComponents
        );

        for (UPrimitiveComponent* PrimitiveComponent :
            PrimitiveComponents)
        {
            if (!IsValid(PrimitiveComponent))
            {
                continue;
            }

            if (PrimitiveComponent->GetFName() ==
                TEXT("InteractionBounds"))
            {
                OutLocation =
                    PrimitiveComponent->GetComponentLocation();

                OutExtent =
                    PrimitiveComponent->Bounds.BoxExtent;

                return true;
            }
        }

        Actor->GetActorBounds(
            false,
            OutLocation,
            OutExtent
        );

        return true;
    }

    void SetActorPickupHighlight(
        AActor* Actor,
        bool bHighlighted,
        UMaterialParameterCollection* OutlineParameters = nullptr
    )
    {
        if (!IsValid(Actor))
        {
            return;
        }

        int32 HighlightStencilValue =
            DefaultHighlightStencilValue;

        if (bHighlighted)
        {
            float OutlineWidth = 6.0f;
            UTRWInteractableComponent* InteractableComponent =
                Actor->FindComponentByClass<
                    UTRWInteractableComponent
                >();

            if (IsValid(InteractableComponent))
            {
                OutlineWidth = InteractableComponent->GetOutlineWidth();
            }
            else if (const UTRWPickupDisplayComponent* PickupDisplay =
                Actor->FindComponentByClass<UTRWPickupDisplayComponent>())
            {
                OutlineWidth = PickupDisplay->GetOutlineWidth();
            }

            if (OutlineParameters)
            {
                // Only the focused actor uses the custom stencil.
                OutlineWidth = FMath::Clamp(OutlineWidth, 0.0f, 12.0f);
                UKismetMaterialLibrary::SetScalarParameterValue(
                    Actor, OutlineParameters, FocusedOutlineWidthName, OutlineWidth);
                HighlightStencilValue = CustomHighlightStencilValue;
            }
        }

        TArray<UPrimitiveComponent*> PrimitiveComponents;

        Actor->GetComponents<UPrimitiveComponent>(
            PrimitiveComponents
        );

        for (UPrimitiveComponent* PrimitiveComponent :
            PrimitiveComponents)
        {
            if (!IsValid(PrimitiveComponent))
            {
                continue;
            }

            if (bHighlighted)
            {
                PrimitiveComponent->SetCustomDepthStencilValue(
                    HighlightStencilValue
                );
            }

            PrimitiveComponent->SetRenderCustomDepth(
                bHighlighted
            );
        }
    }

    void UpdatePickupPromptInputDeviceVisibility(
        UUserWidget* PickupPromptWidget
    )
    {
        if (!PickupPromptWidget)
        {
            return;
        }

        UWidget* KeyboardPromptRoot =
            PickupPromptWidget->GetWidgetFromName(
                TEXT("KeyboardPromptRoot")
            );

        UWidget* GamepadPromptRoot =
            PickupPromptWidget->GetWidgetFromName(
                TEXT("GamepadPromptRoot")
            );

        const bool bGamepadConnected =
            ATRWTitlePlayerController::
                IsGamepadConnected();

        if (KeyboardPromptRoot)
        {
            KeyboardPromptRoot->SetVisibility(
                bGamepadConnected
                ? ESlateVisibility::Collapsed
                : ESlateVisibility::Visible
            );
        }

        if (GamepadPromptRoot)
        {
            GamepadPromptRoot->SetVisibility(
                bGamepadConnected
                ? ESlateVisibility::Visible
                : ESlateVisibility::Collapsed
            );
        }
    }
}

UTRWPickupComponent::UTRWPickupComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    // Project the interaction prompt after the player camera has updated.
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

    static ConstructorHelpers::FObjectFinder<UMaterialParameterCollection> OutlineParametersFinder(
        TEXT("/Game/Material/MPC_FocusedOutline.MPC_FocusedOutline"));
    FocusedOutlineParameters = OutlineParametersFinder.Object;

    static ConstructorHelpers::FClassFinder<UUserWidget>
        PickupPromptWidgetClassFinder(
            TEXT("/Game/UI/WBP_PickupPrompt")
        );

    if (PickupPromptWidgetClassFinder.Succeeded())
    {
        PickupPromptWidgetClass =
            PickupPromptWidgetClassFinder.Class;
    }

    CollectedItemsWidgetClass =
        TSoftClassPtr<UTRWCollectedItemsWidget>(
            FSoftObjectPath(
                TEXT(
                    "/Game/UI/WBP_CollectedItems."
                    "WBP_CollectedItems_C"
                )
            )
        );
}

void UTRWPickupComponent::BeginPlay()
{
    Super::BeginPlay();

    OwnerActor = GetOwner();

    if (!OwnerActor)
    {
        SetComponentTickEnabled(false);
        return;
    }

    APawn* OwnerPawn = Cast<APawn>(
        OwnerActor
    );

    if (OwnerPawn)
    {
        PlayerController = Cast<APlayerController>(
            OwnerPawn->GetController()
        );
    }
}

void UTRWPickupComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    if (!OwnerActor)
    {
        return;
    }

    if (!PlayerController)
    {
        APawn* OwnerPawn = Cast<APawn>(
            OwnerActor
        );

        if (OwnerPawn)
        {
            PlayerController = Cast<APlayerController>(
                OwnerPawn->GetController()
            );
        }
    }

    if (!PlayerController)
    {
        return;
    }

    if (!PlayerController->IsLocalController())
    {
        return;
    }

    EnsurePromptWidgetCreated();

    UpdatePickupPromptInputDeviceVisibility(
        PickupPromptWidget
    );

    AActor* PreviousPickupActor =
        CurrentPickupActor;

    AActor* NewPickupActor =
        FindLookedAtPickupActor();

    if (PreviousPickupActor != NewPickupActor)
    {
        SetActorPickupHighlight(
            PreviousPickupActor,
            false
        );

        SetActorPickupHighlight(
            NewPickupActor,
            true,
            FocusedOutlineParameters
        );
    }

    CurrentPickupActor =
        NewPickupActor;

    if (CurrentPickupActor)
    {
        UpdatePromptPosition();
    }
    else
    {
        HidePrompt();
    }

    const bool bKeyboardInteractPressed =
        PlayerController->WasInputKeyJustPressed(
            EKeys::E
        );

    const bool bGamepadInteractPressed =
        PlayerController->WasInputKeyJustPressed(
            EKeys::Gamepad_FaceButton_Bottom
        );

    if (
        bKeyboardInteractPressed ||
        bGamepadInteractPressed
    )
    {
        TryUseCurrentActor();
    }
}

AActor* UTRWPickupComponent::FindLookedAtPickupActor() const
{
    if (!OwnerActor ||
        !PlayerController)
    {
        return nullptr;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return nullptr;
    }

    const float ClampedPickupDistance =
        FMath::Max(
            PickupDistance,
            0.0f
        );

    const float ClampedInteractionSearchDistance =
        FMath::Max(
            InteractionSearchDistance,
            0.0f
        );

    const float SearchDistance =
        FMath::Max(
            ClampedPickupDistance,
            ClampedInteractionSearchDistance
        );

    if (SearchDistance <= KINDA_SMALL_NUMBER)
    {
        return nullptr;
    }

    FVector ViewLocation;
    FRotator ViewRotation;

    PlayerController->GetPlayerViewPoint(
        ViewLocation,
        ViewRotation
    );

    const FVector ViewDirection =
        ViewRotation.Vector().GetSafeNormal();

    if (ViewDirection.IsNearlyZero())
    {
        return nullptr;
    }

    const float ClampedAngleDegrees =
        FMath::Clamp(
            PickupAngleDegrees,
            0.1f,
            89.0f
        );

    FCollisionObjectQueryParams ObjectQueryParams;

    ObjectQueryParams.AddObjectTypesToQuery(
        ECC_WorldStatic
    );

    ObjectQueryParams.AddObjectTypesToQuery(
        ECC_WorldDynamic
    );

    ObjectQueryParams.AddObjectTypesToQuery(
        ECC_PhysicsBody
    );

    FCollisionQueryParams OverlapQueryParams;

    OverlapQueryParams.AddIgnoredActor(
        OwnerActor
    );

    OverlapQueryParams.bTraceComplex = false;

    const FCollisionShape DistanceShape =
        FCollisionShape::MakeSphere(
            SearchDistance
        );

    TArray<FOverlapResult> OverlapResults;

    World->OverlapMultiByObjectType(
        OverlapResults,
        ViewLocation,
        FQuat::Identity,
        ObjectQueryParams,
        DistanceShape,
        OverlapQueryParams
    );

    AActor* BestPickupActor =
        nullptr;

    FVector BestPickupLocation =
        FVector::ZeroVector;

    float BestViewDot =
        -1.0f;

    float BestDistanceSquared =
        TNumericLimits<float>::Max();

    TSet<AActor*> CheckedActors;

    for (const FOverlapResult& OverlapResult :
        OverlapResults)
    {
        AActor* CandidateActor =
            OverlapResult.GetActor();

        if (!IsValid(CandidateActor) ||
            CandidateActor == OwnerActor ||
            CandidateActor->IsHidden() ||
            CheckedActors.Contains(CandidateActor))
        {
            continue;
        }

        CheckedActors.Add(
            CandidateActor
        );

        const bool bIsPickup =
            IsValid(CandidateActor->FindComponentByClass<UTRWPickupDisplayComponent>());

        UTRWInteractableComponent* InteractableComponent =
            CandidateActor->FindComponentByClass<
                UTRWInteractableComponent
            >();

        const bool bIsInteractable =
            IsValid(InteractableComponent) &&
            InteractableComponent->IsActive();

        if (!bIsPickup &&
            !bIsInteractable)
        {
            continue;
        }

        FVector BoundsOrigin;
        FVector BoundsExtent;

        if (!GetInteractionTargetLocation(
                CandidateActor,
                BoundsOrigin,
                BoundsExtent
            ))
        {
            continue;
        }

        const float CandidateDistance =
            bIsInteractable
            ? FMath::Max(
                InteractableComponent->
                    GetInteractionDistance(),
                0.0f
            )
            : ClampedPickupDistance;

        const float CandidateAngleDegrees =
            bIsInteractable
            ? FMath::Clamp(
                InteractableComponent->
                    GetInteractionAngleDegrees(),
                0.1f,
                89.0f
            )
            : ClampedAngleDegrees;

        if (CandidateDistance <= KINDA_SMALL_NUMBER)
        {
            continue;
        }

        const float CandidateMaximumDistanceSquared =
            FMath::Square(
                CandidateDistance
            );

        const float CandidateMinimumViewDot =
            FMath::Cos(
                FMath::DegreesToRadians(
                    CandidateAngleDegrees
                )
            );

        const FVector ToTarget =
            BoundsOrigin - ViewLocation;

        const float DistanceSquared =
            ToTarget.SizeSquared();

        if (DistanceSquared <= KINDA_SMALL_NUMBER ||
            DistanceSquared >
                CandidateMaximumDistanceSquared)
        {
            continue;
        }

        const float Distance =
            FMath::Sqrt(
                DistanceSquared
            );

        const FVector DirectionToTarget =
            ToTarget / Distance;

        const float ViewDot =
            FVector::DotProduct(
                ViewDirection,
                DirectionToTarget
            );

        if (ViewDot < CandidateMinimumViewDot)
        {
            continue;
        }

        const bool bMoreCentered =
            ViewDot >
            BestViewDot + KINDA_SMALL_NUMBER;

        const bool bSameAngleAndCloser =
            FMath::IsNearlyEqual(
                ViewDot,
                BestViewDot,
                KINDA_SMALL_NUMBER
            ) &&
            DistanceSquared < BestDistanceSquared;

        if (!bMoreCentered &&
            !bSameAngleAndCloser)
        {
            continue;
        }

        BestPickupActor =
            CandidateActor;

        BestPickupLocation =
            BoundsOrigin;

        BestViewDot =
            ViewDot;

        BestDistanceSquared =
            DistanceSquared;
    }

    bool bBlocked =
        false;

    FHitResult VisibilityHit;

    if (IsValid(BestPickupActor))
    {
        FCollisionQueryParams VisibilityParams;

        VisibilityParams.AddIgnoredActor(
            OwnerActor
        );

        VisibilityParams.bTraceComplex = false;

        const bool bVisibilityHit =
            World->LineTraceSingleByChannel(
                VisibilityHit,
                ViewLocation,
                BestPickupLocation,
                ECC_Visibility,
                VisibilityParams
            );

        bBlocked =
            bVisibilityHit &&
            VisibilityHit.GetActor() != BestPickupActor;
    }

    if (bDrawPickupDebug && IsValid(BestPickupActor))
    {
        const FVector TraceEnd = bBlocked ? VisibilityHit.ImpactPoint : BestPickupLocation;
        const FColor TraceColor = bBlocked ? FColor(255, 92, 98) : FColor(93, 220, 168);
        const FVector ScreenRight = ViewRotation.RotateVector(FVector::RightVector);
        const FVector ScreenUp = ViewRotation.RotateVector(FVector::UpVector);
        const float MarkerRadius = FMath::Clamp(FVector::Dist(ViewLocation, TraceEnd) * 0.025f, 2.0f, 8.0f);

        DrawDebugLine(World, ViewLocation + ViewDirection * 15.0f, TraceEnd,
            TraceColor, false, 0.0f, SDPG_Foreground, 1.25f);
        DrawDebugCircle(World, TraceEnd, MarkerRadius, 24,
            TraceColor, false, 0.0f, SDPG_Foreground, 1.5f, ScreenRight, ScreenUp, false);

        const FString Status = FString::Printf(TEXT("%s - %s"),
            bBlocked ? TEXT("BLOCKED") : TEXT("CLEAR"),
            *BestPickupActor->GetActorNameOrLabel());
        DrawDebugString(World, TraceEnd + ScreenUp * (MarkerRadius + 7.0f),
            Status, nullptr, TraceColor, 0.0f, true);
    }

    if (!IsValid(BestPickupActor) ||
        bBlocked)
    {
        return nullptr;
    }

    return BestPickupActor;
}

void UTRWPickupComponent::EnsurePromptWidgetCreated()
{
    if (PickupPromptWidget)
    {
        return;
    }

    if (!PlayerController ||
        !PickupPromptWidgetClass)
    {
        return;
    }

    PickupPromptWidget =
        CreateWidget<UUserWidget>(
            PlayerController,
            PickupPromptWidgetClass
        );

    if (!PickupPromptWidget)
    {
        return;
    }

    PickupPromptWidget->AddToViewport(
        150
    );

    PickupPromptWidget->SetAlignmentInViewport(PromptAlignment);

    UpdatePickupPromptInputDeviceVisibility(
        PickupPromptWidget
    );

    PickupPromptWidget->SetVisibility(
        ESlateVisibility::Hidden
    );
}

void UTRWPickupComponent::UpdatePromptPosition()
{
    if (!PickupPromptWidget ||
        !PlayerController ||
        !IsValid(CurrentPickupActor))
    {
        HidePrompt();
        return;
    }

    FVector BoundsOrigin;
    FVector BoundsExtent;

    if (!GetInteractionTargetLocation(
            CurrentPickupActor,
            BoundsOrigin,
            BoundsExtent
        ))
    {
        HidePrompt();
        return;
    }

    const FVector PromptWorldLocation =
        BoundsOrigin
        + FVector(
            0.0f,
            0.0f,
            BoundsExtent.Z + PromptHeightOffset
        );

    const ULocalPlayer* Player = PlayerController->GetLocalPlayer();
    FViewport* Viewport = Player && Player->ViewportClient ? Player->ViewportClient->Viewport : nullptr;
    FSceneViewProjectionData Projection;
    if (!Viewport || !Player->GetProjectionData(Viewport, Projection))
    {
        HidePrompt();
        return;
    }

    const FIntRect& ViewRect = Projection.GetConstrainedViewRect();
    FVector2D ScreenPosition;
    if (!FSceneView::ProjectWorldToScreen(
            PromptWorldLocation, ViewRect, Projection.ComputeViewProjectionMatrix(), ScreenPosition))
    {
        HidePrompt();
        return;
    }

    // Lay out a newly shown prompt invisibly before using its geometry.
    if (PickupPromptWidget->GetVisibility() == ESlateVisibility::Hidden)
    {
        PickupPromptWidget->SetRenderOpacity(0.0f);
        PickupPromptWidget->SetPositionInViewport(ScreenPosition, true);
        PickupPromptWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
        return;
    }

    const FGeometry& WidgetGeometry = PickupPromptWidget->GetCachedGeometry();
    UWidget* PromptRoot = PickupPromptWidget->GetWidgetFromName(
        ATRWTitlePlayerController::IsGamepadConnected() ? TEXT("GamePadPromptRoot") : TEXT("KeyboardPromptRoot"));
    FGeometry PromptGeometry = WidgetGeometry;
    if (PromptRoot)
    {
        UCanvasPanel* Canvas = Cast<UCanvasPanel>(PromptRoot->GetParent());
        UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(PromptRoot->Slot);
        // Arrange the icon from its current slot instead of using its previous paint position.
        if (!Canvas || !Slot || !Canvas->GetGeometryForSlot(Slot, PromptGeometry))
        {
            PickupPromptWidget->SetRenderOpacity(0.0f);
            return;
        }
    }
    if (WidgetGeometry.GetLocalSize().X <= 0 || WidgetGeometry.GetLocalSize().Y <= 0 ||
        PromptGeometry.GetLocalSize().X <= 0 || PromptGeometry.GetLocalSize().Y <= 0)
    {
        PickupPromptWidget->SetRenderOpacity(0.0f);
        return;
    }

    FVector2D AnchorPixel, MinPixel, MaxPixel, Unused;
    USlateBlueprintLibrary::LocalToViewport(this, WidgetGeometry,
        FVector2D(WidgetGeometry.GetLocalSize()) * PromptAlignment, AnchorPixel, Unused);
    USlateBlueprintLibrary::LocalToViewport(this, PromptGeometry, FVector2D::ZeroVector, MinPixel, Unused);
    USlateBlueprintLibrary::LocalToViewport(this, PromptGeometry,
        PromptGeometry.GetLocalSize(), MaxPixel, Unused);

    const FVector2D MinAnchor = FVector2D(ViewRect.Min) + AnchorPixel - MinPixel;
    const FVector2D MaxAnchor = FVector2D(ViewRect.Max) + AnchorPixel - MaxPixel;
    if (MinAnchor.X > MaxAnchor.X || MinAnchor.Y > MaxAnchor.Y)
    {
        PickupPromptWidget->SetRenderOpacity(0.0f);
        return;
    }

    ScreenPosition.X = FMath::Clamp(ScreenPosition.X, MinAnchor.X, MaxAnchor.X);
    ScreenPosition.Y = FMath::Clamp(ScreenPosition.Y, MinAnchor.Y, MaxAnchor.Y);
    PickupPromptWidget->SetPositionInViewport(ScreenPosition, true);
    PickupPromptWidget->SetRenderOpacity(1.0f);
}

void UTRWPickupComponent::HidePrompt()
{
    if (!PickupPromptWidget)
    {
        return;
    }

    PickupPromptWidget->SetVisibility(
        ESlateVisibility::Hidden
    );
}

void UTRWPickupComponent::EnsureCollectedItemsWidgetCreated()
{
    if (CollectedItemsWidget)
    {
        return;
    }

    if (!PlayerController ||
        CollectedItemsWidgetClass.IsNull())
    {
        return;
    }

    UClass* LoadedWidgetClass =
        CollectedItemsWidgetClass.LoadSynchronous();

    if (!LoadedWidgetClass)
    {
        return;
    }

    CollectedItemsWidget =
        CreateWidget<UTRWCollectedItemsWidget>(
            PlayerController,
            LoadedWidgetClass
        );

    if (!CollectedItemsWidget)
    {
        return;
    }

    CollectedItemsWidget->AddToViewport(
        100
    );
}

void UTRWPickupComponent::AddPickupToCollectedItemsUI(
    AActor* PickupActor
)
{
    if (!IsValid(PickupActor))
    {
        return;
    }

    UTRWPickupDisplayComponent* DisplayComponent =
        PickupActor->FindComponentByClass<
            UTRWPickupDisplayComponent
        >();

    if (!IsValid(DisplayComponent) ||
        !DisplayComponent->ShouldShowInCollectedUI())
    {
        return;
    }

    EnsureCollectedItemsWidgetCreated();

    if (!CollectedItemsWidget)
    {
        return;
    }

    CollectedItemsWidget->AddCollectedItemWithPreview(
        DisplayComponent->GetItemIcon(),
        DisplayComponent->GetDisplayName(),
        DisplayComponent->ResolvePreviewMesh(),
        DisplayComponent->GetPreviewRotation(),
        DisplayComponent->GetPreviewZoom()
    );
}

void UTRWPickupComponent::TryUseCurrentActor()
{
    if (!IsValid(CurrentPickupActor))
    {
        return;
    }

    UTRWInteractableComponent* InteractableComponent =
        CurrentPickupActor->FindComponentByClass<
            UTRWInteractableComponent
        >();

    if (IsValid(InteractableComponent) &&
        InteractableComponent->IsActive())
    {
        InteractableComponent->TryInteract();
        return;
    }

    TryPickup();
}

void UTRWPickupComponent::TryPickup()
{
    if (!IsValid(CurrentPickupActor))
    {
        return;
    }

    AActor* ActorToDestroy =
        CurrentPickupActor;

    UTRWFlowEventComponent* FlowEventComponent =
        ActorToDestroy->FindComponentByClass<
        UTRWFlowEventComponent
        >();

    if (FlowEventComponent)
    {
        const bool bFlowActivated =
            FlowEventComponent->TryActivate();

        if (!bFlowActivated)
        {
            return;
        }
    }

    AddPickupToCollectedItemsUI(
        ActorToDestroy
    );

    SetActorPickupHighlight(
        ActorToDestroy,
        false
    );

    CurrentPickupActor =
        nullptr;

    HidePrompt();

    if (PickupSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            PickupSound,
            PickupSoundVolume,
            PickupSoundPitch
        );
    }

    ActorToDestroy->Destroy();
}
void UTRWPickupComponent::RemoveCollectedItemIcon(UTexture2D* ItemIcon)
{
    if (CollectedItemsWidget)
    {
        CollectedItemsWidget->RemoveCollectedItem(ItemIcon);
    }
}
