#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/Layout/Anchors.h"
#include "TRWCollectedItemsWidget.generated.h"

class UTexture2D;
class UStaticMesh;
class USoundBase;
class UTextureRenderTarget2D;
class UMaterialInterface;
class UButton;
class UImage;
class UTextBlock;
class UWidget;
class UVerticalBox;

UCLASS()
class THEREALWORLD_API UTRWCollectedItemsWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:
    UTRWCollectedItemsWidget(const FObjectInitializer& ObjectInitializer);

    UFUNCTION(
        BlueprintCallable,
        Category = "Collected Items"
    )
    void AddCollectedItem(
        UTexture2D* ItemIcon,
        const FText& DisplayName
    );

    UFUNCTION(
        BlueprintCallable,
        Category = "Collected Items"
    )
    void ClearCollectedItems();

    void RemoveCollectedItem(UTexture2D* ItemIcon);
    void SetComputerTransitionActive(bool bActive);

    void AddCollectedItemWithPreview(UTexture2D* ItemIcon, const FText& DisplayName,
        UStaticMesh* Mesh, FRotator Rotation, float Zoom);

#if WITH_EDITOR
    void ShowEditorPreview(UWorld* PreviewWorld, UStaticMesh* Mesh, FRotator Rotation, float Zoom, const FText& Name);
#endif

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup Preview")
    TObjectPtr<USoundBase> ClosePickupSound;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup Preview")
    TObjectPtr<UMaterialInterface> PickupPreviewMaterial;

    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> PickupOverlay;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> PickupImage;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> PickupName;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> ClosePickupButton;

    UPROPERTY(
        meta = (BindWidget)
    )
    TObjectPtr<UVerticalBox> ItemsBox;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Collected Items"
    )
    FVector2D IconSize = FVector2D(64.0f, 64.0f);

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Collected Items"
    )
    float ItemSpacing = 8.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadWrite,
        Category = "Collected Items"
    )
    bool bShowItemName = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collected Items")
    bool bUseModelThumbnails = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collected Items", meta = (ClampMin = "0.0"))
    float IconBorderThickness = 2.0f;

private:
    void UpdateItemsViewportAnchors();
    void RefreshItemsVisibility();
    bool bComputerTransitionActive = false;
    void StorePendingPickup();
    void AddItemToList(UTexture2D* ItemIcon, const FText& DisplayName,
        UTextureRenderTarget2D* ModelThumbnail = nullptr);
    void TryOpenPickup();
    bool CapturePickupModel(UWorld* World);
    void ReleasePickupInput();

    UFUNCTION()
    void ClosePickup();

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> PendingIcon;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> PendingMesh;

    UPROPERTY(Transient)
    TObjectPtr<UTextureRenderTarget2D> PreviewTarget;

    UPROPERTY(Transient)
    TMap<TObjectPtr<UWidget>, TObjectPtr<UTexture2D>> EntryIcons;

    FAnchors DesignerItemsAnchors;
    bool bItemsAnchorsInitialized = false;

    FRotator PendingRotation = FRotator::ZeroRotator;
    float PendingZoom = 1.0f;
    FText PendingName;
    bool bHasCapturedPreview = false;
    bool bPickupPending = false;
    bool bPickupOpen = false;
    bool bPreviousMouseCursor = false;
    EMouseCursor::Type PreviousDefaultCursor = EMouseCursor::Default;
    EMouseCursor::Type PreviousCurrentCursor = EMouseCursor::Default;
};
