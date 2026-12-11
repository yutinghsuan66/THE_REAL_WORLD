#include "TRWPhysicalUI.h"

#include "TRWLocalizationSubsystem.h"
#include "TRWMessageWidget.h"

#include "Components/SceneComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

ATRWPhysicalUI::ATRWPhysicalUI()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot")
    );

    SetRootComponent(SceneRoot);
}

void ATRWPhysicalUI::BeginPlay()
{
    Super::BeginPlay();

    SetPhysicalUIActive(
        bStartActive
    );
}

void ATRWPhysicalUI::SetPhysicalUIActive(
    bool bActive
)
{
    bPhysicalUIActive = bActive;

    if (bPhysicalUIActive)
    {
        RefreshLocalizedText();
    }

    SetActorHiddenInGame(
        !bPhysicalUIActive
    );

    SetActorEnableCollision(
        bPhysicalUIActive
    );
}

bool ATRWPhysicalUI::IsPhysicalUIActive() const
{
    return bPhysicalUIActive;
}

void ATRWPhysicalUI::RefreshLocalizedText()
{
    if (PhysicalTextName.IsNone())
    {
        return;
    }

    UWorld* World = GetWorld();

    UGameInstance* GameInstance =
        World
        ? World->GetGameInstance()
        : nullptr;

    UTRWLocalizationSubsystem* LocalizationSubsystem =
        GameInstance
        ? GameInstance->GetSubsystem<
            UTRWLocalizationSubsystem
        >()
        : nullptr;

    if (!LocalizationSubsystem)
    {
        return;
    }

    TArray<UWidgetComponent*> WidgetComponents;
    GetComponents<UWidgetComponent>(
        WidgetComponents
    );

    for (
        UWidgetComponent* WidgetComponent :
        WidgetComponents
    )
    {
        if (!WidgetComponent)
        {
            continue;
        }

        WidgetComponent->InitWidget();

        UTRWMessageWidget* MessageWidget =
            Cast<UTRWMessageWidget>(
                WidgetComponent->
                    GetUserWidgetObject()
            );

        if (!MessageWidget)
        {
            continue;
        }

        MessageWidget->SetMessageText(
            LocalizationSubsystem->
                GetLocalizedText(
                    PhysicalTextName
                )
        );
    }
}
