#include "TRWCollectedItemsWidget.h"
#include "TRWProgressSubsystem.h"
#include "Engine/GameInstance.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "SceneView.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    TAutoConsoleVariable<bool> CVarHideCollectedItems(
        TEXT("trw.HideCollectedItems"),
        false,
        TEXT("Hide the collected item icons for screenshots. 0: show, 1: hide."));
}

UTRWCollectedItemsWidget::UTRWCollectedItemsWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    static ConstructorHelpers::FObjectFinder<USoundBase> ClickSound(TEXT("/Game/Audio/S_Click.S_Click"));
    ClosePickupSound = ClickSound.Object;
}

void UTRWCollectedItemsWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetIsFocusable(true);
    UpdateItemsViewportAnchors();
    if (PickupOverlay)
    {
        PickupOverlay->SetVisibility(ESlateVisibility::Collapsed);
    }
    if (ClosePickupButton)
    {
        ClosePickupButton->OnClicked.AddUniqueDynamic(this, &UTRWCollectedItemsWidget::ClosePickup);
    }
}

void UTRWCollectedItemsWidget::NativeDestruct()
{
    ReleasePickupInput();
    Super::NativeDestruct();
}

void UTRWCollectedItemsWidget::AddCollectedItem(UTexture2D* ItemIcon, const FText& DisplayName)
{
    AddCollectedItemWithPreview(ItemIcon, DisplayName, nullptr, FRotator::ZeroRotator, 1.0f);
}

void UTRWCollectedItemsWidget::AddCollectedItemWithPreview(UTexture2D* ItemIcon, const FText& DisplayName,
    UStaticMesh* Mesh, FRotator Rotation, float Zoom)
{
    if (!ItemIcon && !Mesh && DisplayName.IsEmpty())
    {
        return;
    }

    APlayerController* Controller = GetOwningPlayer();
    if (!PickupOverlay || !PickupImage || !PickupName || !ClosePickupButton || !Controller)
    {
        AddItemToList(ItemIcon, DisplayName);
        return;
    }

    if (bPickupOpen || bPickupPending)
    {
        StorePendingPickup();
    }

    PendingIcon = ItemIcon;
    PendingMesh = Mesh;
    PendingRotation = Rotation;
    PendingZoom = Zoom;
    PendingName = DisplayName;
    bPickupPending = true;
    TryOpenPickup();
}

void UTRWCollectedItemsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    UpdateItemsViewportAnchors();
    RefreshItemsVisibility();
    if (bPickupPending)
    {
        TryOpenPickup();
    }
}

void UTRWCollectedItemsWidget::SetComputerTransitionActive(bool bActive)
{
    bComputerTransitionActive = bActive;
    RefreshItemsVisibility();
}

void UTRWCollectedItemsWidget::RefreshItemsVisibility()
{
    if (ItemsBox)
    {
        const UTRWProgressSubsystem* Progress = UGameInstance::GetSubsystem<UTRWProgressSubsystem>(GetGameInstance());
        const bool bHideForDayTransition = Progress && Progress->IsDayTransitionActive();
        const ESlateVisibility ItemsVisibility = (bHideForDayTransition || bComputerTransitionActive || CVarHideCollectedItems.GetValueOnGameThread())
            ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
        if (ItemsBox->GetVisibility() != ItemsVisibility)
        {
            ItemsBox->SetVisibility(ItemsVisibility);
        }
    }
}

void UTRWCollectedItemsWidget::UpdateItemsViewportAnchors()
{
    UCanvasPanelSlot* ItemsSlot = ItemsBox ? Cast<UCanvasPanelSlot>(ItemsBox->Slot) : nullptr;
    const ULocalPlayer* Player = GetOwningLocalPlayer();
    FViewport* Viewport = Player && Player->ViewportClient ? Player->ViewportClient->Viewport : nullptr;
    if (!ItemsSlot || !Viewport)
    {
        return;
    }

    FSceneViewProjectionData Projection;
    if (!Player->GetProjectionData(Viewport, Projection))
    {
        return;
    }

    if (!bItemsAnchorsInitialized)
    {
        DesignerItemsAnchors = ItemsSlot->GetAnchors();
        bItemsAnchorsInitialized = true;
    }

    const FIntRect& ViewRect = Projection.GetConstrainedViewRect();
    const FVector2D ViewportSize(Viewport->GetSizeXY());
    const FVector2D ViewMin = FVector2D(ViewRect.Min) / ViewportSize;
    const FVector2D ViewSize = FVector2D(ViewRect.Size()) / ViewportSize;
    FAnchors VisibleAnchors = DesignerItemsAnchors;
    VisibleAnchors.Minimum = ViewMin + DesignerItemsAnchors.Minimum * ViewSize;
    VisibleAnchors.Maximum = ViewMin + DesignerItemsAnchors.Maximum * ViewSize;

    if (ItemsSlot->GetAnchors() != VisibleAnchors)
    {
        ItemsSlot->SetAnchors(VisibleAnchors);
    }
}

void UTRWCollectedItemsWidget::TryOpenPickup()
{
    APlayerController* Controller = GetOwningPlayer();
    if (!Controller || (!bPickupOpen && (Controller->IsMoveInputIgnored() ||
        Controller->IsLookInputIgnored() || Controller->bShowMouseCursor)))
    {
        return;
    }

    if (!bPickupOpen)
    {
        bPreviousMouseCursor = Controller->bShowMouseCursor;
        PreviousDefaultCursor = Controller->DefaultMouseCursor;
        PreviousCurrentCursor = Controller->CurrentMouseCursor;
        bPickupOpen = true;
        Controller->SetIgnoreMoveInput(true);
        Controller->SetIgnoreLookInput(true);
    }

    bPickupPending = false;
    bHasCapturedPreview = CapturePickupModel(GetWorld());
    if (!bHasCapturedPreview)
    {
        PickupImage->SetBrushFromTexture(PendingIcon, false);
    }
    PickupImage->SetVisibility(bHasCapturedPreview || PendingIcon
        ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    PickupName->SetText(PendingName);
    PickupOverlay->SetCursor(EMouseCursor::Default);
    PickupOverlay->SetVisibility(ESlateVisibility::Visible);

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(ClosePickupButton->GetIsFocusable() ? ClosePickupButton->TakeWidget() : TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Controller->FlushPressedKeys();
    Controller->SetInputMode(InputMode);
    Controller->DefaultMouseCursor = EMouseCursor::Default;
    Controller->CurrentMouseCursor = EMouseCursor::Default;
    Controller->bShowMouseCursor = true;
}

#if WITH_EDITOR
void UTRWCollectedItemsWidget::ShowEditorPreview(UWorld* PreviewWorld, UStaticMesh* Mesh,
    FRotator Rotation, float Zoom, const FText& Name)
{
    if (!PickupOverlay || !PickupImage || !PickupName)
    {
        return;
    }

    PendingMesh = Mesh;
    PendingRotation = Rotation;
    PendingZoom = Zoom;
    PickupImage->SetVisibility(CapturePickupModel(PreviewWorld)
        ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    PickupName->SetText(Name);
    PickupOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);
}
#endif

bool UTRWCollectedItemsWidget::CapturePickupModel(UWorld* World)
{
    if (!World || !PendingMesh || !PickupPreviewMaterial)
    {
        return false;
    }

    if (!PreviewTarget)
    {
        PreviewTarget = NewObject<UTextureRenderTarget2D>(this);
        PreviewTarget->InitCustomFormat(512, 512, PF_FloatRGBA, true);
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.ObjectFlags = RF_Transient;
    AActor* Stage = World->SpawnActor<AActor>(SpawnParameters);
    if (!Stage)
    {
        return false;
    }

    UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(Stage);
    Stage->SetRootComponent(Model);
    Model->SetStaticMesh(PendingMesh);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCastShadow(false);
    Model->SetLightingChannels(false, false, true);
    Model->bVisibleInSceneCaptureOnly = true;
    Model->RegisterComponent();
    Model->SetWorldRotation(PendingRotation);
    Model->SetWorldLocation(FVector(0, 0, 100000) -
        PendingRotation.RotateVector(PendingMesh->GetBounds().Origin));

    // Isolate the preview lights from the level and give the model a readable lit side.
    const auto AddPreviewLight = [Stage](const FVector& Direction, float Intensity)
    {
        UDirectionalLightComponent* Light = NewObject<UDirectionalLightComponent>(Stage);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetLightingChannels(false, false, true);
        Light->SetCastShadows(false);
        Light->SetIntensity(Intensity);
        Light->SetWorldRotation(Direction.Rotation());
        Light->RegisterComponent();
    };
    AddPreviewLight(FVector(1.0, 0.65, -0.8), 3.0f);
    AddPreviewLight(FVector(1.0, -0.75, 0.15), 0.9f);

    USceneCaptureComponent2D* Camera = NewObject<USceneCaptureComponent2D>(Stage);
    Camera->bCaptureEveryFrame = false;
    Camera->bCaptureOnMovement = false;
    Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Camera->ShowOnlyComponent(Model);
    Camera->TextureTarget = PreviewTarget;
    Camera->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
    Camera->ProjectionType = ECameraProjectionMode::Orthographic;
    const float Radius = FMath::Max(PendingMesh->GetBounds().SphereRadius, 1.0f);
    Camera->OrthoWidth = 2.5f * Radius / FMath::Clamp(PendingZoom, 0.25f, 2.0f);
    Camera->ShowFlags.SetLighting(true);
    Camera->ShowFlags.SetFog(false);
    Camera->ShowFlags.SetAtmosphere(false);
    Camera->ShowFlags.SetPostProcessing(false);
    Camera->RegisterComponent();
    Camera->SetWorldLocationAndRotation(
        FVector(-Radius * 4.0f, 0, 100000), FRotator::ZeroRotator);
    Camera->CaptureScene();
    Stage->Destroy();

    PickupImage->SetBrushFromMaterial(PickupPreviewMaterial);
    PickupImage->GetDynamicMaterial()->SetTextureParameterValue(TEXT("PreviewTexture"), PreviewTarget);
    return true;
}

FReply UTRWCollectedItemsWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
    if (bPickupOpen && (KeyEvent.GetKey() == EKeys::Enter || KeyEvent.GetKey() == EKeys::SpaceBar))
    {
        ClosePickup();
        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}

FReply UTRWCollectedItemsWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
    if (bPickupOpen)
    {
        // Consume clicks on the backdrop and keep keyboard focus inside the preview.
        return FReply::Handled().SetUserFocus(TakeWidget());
    }

    return Super::NativeOnMouseButtonDown(Geometry, MouseEvent);
}

void UTRWCollectedItemsWidget::ClosePickup()
{
    if (!bPickupOpen)
    {
        return;
    }

    if (ClosePickupSound)
    {
        UGameplayStatics::PlaySound2D(this, ClosePickupSound);
    }

    PickupOverlay->SetVisibility(ESlateVisibility::Collapsed);
    StorePendingPickup();
    PendingIcon = nullptr;
    PendingMesh = nullptr;
    PendingName = FText::GetEmpty();
    ReleasePickupInput();
}

void UTRWCollectedItemsWidget::ReleasePickupInput()
{
    if (!bPickupOpen)
    {
        return;
    }

    bPickupOpen = false;
    if (APlayerController* Controller = GetOwningPlayer())
    {
        Controller->FlushPressedKeys();
        Controller->SetInputMode(FInputModeGameOnly());
        Controller->DefaultMouseCursor = PreviousDefaultCursor;
        Controller->CurrentMouseCursor = PreviousCurrentCursor;
        Controller->bShowMouseCursor = bPreviousMouseCursor;
        Controller->SetIgnoreMoveInput(false);
        Controller->SetIgnoreLookInput(false);
    }
}

void UTRWCollectedItemsWidget::StorePendingPickup()
{
    UTextureRenderTarget2D* Thumbnail = bUseModelThumbnails && bHasCapturedPreview
        ? PreviewTarget.Get() : nullptr;
    AddItemToList(PendingIcon, PendingName, Thumbnail);
    if (Thumbnail)
    {
        // Each HUD entry owns its capture through its material instance.
        PreviewTarget = nullptr;
    }
    bHasCapturedPreview = false;
}

void UTRWCollectedItemsWidget::AddItemToList(UTexture2D* ItemIcon, const FText& DisplayName,
    UTextureRenderTarget2D* ModelThumbnail)
{
    const bool bHasImage = ItemIcon || ModelThumbnail;
    if (!ItemsBox || !WidgetTree || (!bHasImage && DisplayName.IsEmpty()))
    {
        return;
    }

    UHorizontalBox* EntryBox = WidgetTree->ConstructWidget<UHorizontalBox>();
    if (bHasImage)
    {
        USizeBox* IconSizeBox = WidgetTree->ConstructWidget<USizeBox>();
        UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
        UImage* IconImage = WidgetTree->ConstructWidget<UImage>();

        const float Side = FMath::Max(FMath::Min(IconSize.X, IconSize.Y), 1.0f);
        const float Border = FMath::Clamp(IconBorderThickness, 0.0f, (Side - 1.0f) * 0.5f);
        IconSizeBox->SetWidthOverride(Side);
        IconSizeBox->SetHeightOverride(Side);
        Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.0f, FLinearColor::Black, Border));
        Frame->SetPadding(FMargin(Border));

        if (ModelThumbnail)
        {
            IconImage->SetBrushFromMaterial(PickupPreviewMaterial);
            IconImage->GetDynamicMaterial()->SetTextureParameterValue(TEXT("PreviewTexture"), ModelThumbnail);
        }
        else
        {
            IconImage->SetBrushFromTexture(ItemIcon);
        }

        Frame->SetContent(IconImage);
        IconSizeBox->SetContent(Frame);
        EntryBox->AddChildToHorizontalBox(IconSizeBox);
    }

    const bool bShouldShowName = bShowItemName || !bHasImage;
    if (bShouldShowName && !DisplayName.IsEmpty())
    {
        UTextBlock* NameText =
            WidgetTree->ConstructWidget<UTextBlock>(
                UTextBlock::StaticClass()
            );

        if (NameText)
        {
            NameText->SetText(
                DisplayName
            );

            UHorizontalBoxSlot* NameSlot =
                EntryBox->AddChildToHorizontalBox(
                    NameText
                );

            if (NameSlot)
            {
                NameSlot->SetPadding(
                    FMargin(
                        bHasImage ? 10.0f : 0.0f,
                        0.0f,
                        0.0f,
                        0.0f
                    )
                );

                NameSlot->SetVerticalAlignment(
                    VAlign_Center
                );
            }
        }
    }

    UVerticalBoxSlot* EntrySlot =
        ItemsBox->AddChildToVerticalBox(
            EntryBox
        );

    if (EntrySlot && ItemIcon)
    {
        EntryIcons.Add(EntryBox, ItemIcon);
    }

    if (EntrySlot)
    {
        const float SafeSpacing =
            FMath::Max(ItemSpacing, 0.0f);

        EntrySlot->SetPadding(
            FMargin(
                0.0f,
                0.0f,
                0.0f,
                SafeSpacing
            )
        );

        EntrySlot->SetHorizontalAlignment(
            HAlign_Right
        );
    }
}

void UTRWCollectedItemsWidget::ClearCollectedItems()
{
    if (!ItemsBox)
    {
        return;
    }

    bPickupPending = false;
    bHasCapturedPreview = false;
    PendingIcon = nullptr;
    PendingMesh = nullptr;
    PendingName = FText::GetEmpty();
    if (bPickupOpen)
    {
        PickupOverlay->SetVisibility(ESlateVisibility::Collapsed);
        ReleasePickupInput();
    }
    EntryIcons.Reset();
    ItemsBox->ClearChildren();
}

void UTRWCollectedItemsWidget::RemoveCollectedItem(UTexture2D* ItemIcon)
{
    if (!ItemIcon || !ItemsBox) return;

    for (auto Entry = EntryIcons.CreateIterator(); Entry; ++Entry)
    {
        if (Entry.Value() == ItemIcon)
        {
            ItemsBox->RemoveChild(Entry.Key());
            Entry.RemoveCurrent();
        }
    }
}
