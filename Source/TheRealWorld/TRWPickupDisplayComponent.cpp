#include "TRWPickupDisplayComponent.h"
#include "TRWLocalizationSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UTRWPickupDisplayComponent::UTRWPickupDisplayComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UTRWPickupDisplayComponent::ShouldShowInCollectedUI() const
{
    return bShowInCollectedUI;
}

UTexture2D* UTRWPickupDisplayComponent::GetItemIcon() const
{
    return ItemIcon;
}

FText UTRWPickupDisplayComponent::GetDisplayName() const
{
    const UWorld* World = GetWorld();
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    if (!DisplayNameTextName.IsNone() && GameInstance)
    {
        if (const UTRWLocalizationSubsystem* Localization =
            GameInstance->GetSubsystem<UTRWLocalizationSubsystem>())
        {
            return Localization->GetLocalizedText(DisplayNameTextName);
        }
    }

    return DisplayName;
}

UStaticMesh* UTRWPickupDisplayComponent::ResolvePreviewMesh() const
{
    if (PreviewMesh)
    {
        return PreviewMesh;
    }
    if (const AActor* Owner = GetOwner())
    {
        if (const UStaticMeshComponent* Mesh = Owner->FindComponentByClass<UStaticMeshComponent>())
        {
            return Mesh->GetStaticMesh();
        }
    }
    return nullptr;
}

void UTRWPickupDisplayComponent::PostLoad()
{
    Super::PostLoad();

    if (OutlineWidth > 0.0f || HighlightThickness != ETRWHighlightThickness::Normal)
    {
        NumericOutlineWidth = OutlineWidth > 0.0f
            ? OutlineWidth
            : TRWLegacyOutlineWidth(HighlightThickness);
        OutlineWidth = 0.0f;
        HighlightThickness = ETRWHighlightThickness::Normal;
    }
}
