#include "TheRealWorld.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "TRWCollectedItemsWidget.h"
#include "TRWPickupDisplayComponent.h"
#include "AssetRegistry/AssetData.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "Framework/Docking/TabManager.h"
#include "PreviewScene.h"
#include "PropertyCustomizationHelpers.h"
#include "ToolMenus.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FName PickupPreviewTab(TEXT("TRWPickupPreview"));

class SPickupPreview : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPickupPreview) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&)
    {
        UClass* CardClass = LoadClass<UTRWCollectedItemsWidget>(nullptr,
            TEXT("/Game/UI/WBP_CollectedItems.WBP_CollectedItems_C"));
        if (CardClass)
        {
            Card.Reset(NewObject<UTRWCollectedItemsWidget>(Scene.GetWorld(), CardClass));
        }

        TSharedRef<SWidget> CardContent = Card.IsValid() ? Card->TakeWidget() : SNullWidget::NullWidget;
        ChildSlot
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(8)
            [
                SNew(SObjectPropertyEntryBox)
                .AllowedClass(UBlueprint::StaticClass())
                .ObjectPath_Lambda([this] { return AssetPath; })
                .OnObjectChanged_Lambda([this](const FAssetData& Asset)
                {
                    AssetPath = Asset.GetSoftObjectPath().ToString();
                    Blueprint = Cast<UBlueprint>(Asset.GetAsset());
                    bRefresh = true;
                })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 8, 8)
            [
                SNew(STextBlock).Text(FText::FromString(
                    TEXT("Select a pickup Blueprint, then edit Pickup Display > Pickup Preview in its Details panel.")))
            ]
            + SVerticalBox::Slot().FillHeight(1.0f)
            [
                CardContent
            ]
        ];
    }

    void Tick(const FGeometry& Geometry, double Time, float Delta) override
    {
        SCompoundWidget::Tick(Geometry, Time, Delta);
        if (!Card.IsValid())
        {
            return;
        }

        UBlueprintGeneratedClass* Class = Blueprint.IsValid()
            ? Cast<UBlueprintGeneratedClass>(Blueprint->GeneratedClass) : nullptr;
        const UTRWPickupDisplayComponent* Display = nullptr;
        UStaticMesh* DefaultMesh = nullptr;
        for (UBlueprintGeneratedClass* Parent = Class; Parent; Parent = Cast<UBlueprintGeneratedClass>(Parent->GetSuperClass()))
        {
            if (!Parent->SimpleConstructionScript)
            {
                continue;
            }
            for (USCS_Node* Node : Parent->SimpleConstructionScript->GetAllNodes())
            {
                UActorComponent* Component = Node->GetActualComponentTemplate(Class);
                if (!Display)
                {
                    Display = Cast<UTRWPickupDisplayComponent>(Component);
                }
                if (!DefaultMesh)
                {
                    if (const UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Component))
                    {
                        DefaultMesh = MeshComponent->GetStaticMesh();
                    }
                }
            }
        }

        UStaticMesh* Mesh = Display ? Display->ResolvePreviewMesh() : nullptr;
        Mesh = Mesh ? Mesh : DefaultMesh;
        const FRotator Rotation = Display ? Display->GetPreviewRotation() : FRotator::ZeroRotator;
        const float Zoom = Display ? Display->GetPreviewZoom() : 1.0f;
        const FText Name = Display ? Display->GetDisplayName() : FText::GetEmpty();
        if (bRefresh || LastMesh.Get() != Mesh || LastRotation != Rotation || LastZoom != Zoom || !LastName.EqualTo(Name))
        {
            bRefresh = false;
            LastMesh = Mesh;
            LastRotation = Rotation;
            LastZoom = Zoom;
            LastName = Name;
            Card->ShowEditorPreview(Scene.GetWorld(), Mesh, Rotation, Zoom, Name);
        }
    }

private:
    FPreviewScene Scene{FPreviewScene::ConstructionValues().SetEditor(true).SetCreatePhysicsScene(false)};
    TStrongObjectPtr<UTRWCollectedItemsWidget> Card;
    TWeakObjectPtr<UBlueprint> Blueprint;
    TWeakObjectPtr<UStaticMesh> LastMesh;
    FString AssetPath;
    FRotator LastRotation = FRotator::ZeroRotator;
    FText LastName;
    float LastZoom = 1.0f;
    bool bRefresh = false;
};
}

class FTheRealWorldModule : public FDefaultGameModuleImpl
{
public:
    void StartupModule() override
    {
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(PickupPreviewTab,
            FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
            {
                return SNew(SDockTab).TabRole(ETabRole::NomadTab)
                    [ SNew(SPickupPreview) ];
            }))
            .SetDisplayName(FText::FromString(TEXT("Pickup Card Preview")))
            .SetMenuType(ETabSpawnerMenuType::Hidden);

        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(
            this, &FTheRealWorldModule::RegisterMenus));
    }

    void ShutdownModule() override
    {
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(PickupPreviewTab);
    }

private:
    void RegisterMenus()
    {
        FToolMenuOwnerScoped Owner(this);
        UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Window"))->FindOrAddSection(TEXT("TheRealWorld"))
            .AddMenuEntry(PickupPreviewTab, FText::FromString(TEXT("Pickup Card Preview")),
                FText::FromString(TEXT("Preview a pickup Blueprint using the in-game card.")), FSlateIcon(),
                FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(PickupPreviewTab); })));
    }
};
#else
using FTheRealWorldModule = FDefaultGameModuleImpl;
#endif

IMPLEMENT_PRIMARY_GAME_MODULE(FTheRealWorldModule, TheRealWorld, "TheRealWorld");
