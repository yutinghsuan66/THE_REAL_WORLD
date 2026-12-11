#include "TRWDatePaper.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "TRWProgressSubsystem.h"

ATRWDatePaper::ATRWDatePaper()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot")
    );

    SetRootComponent(SceneRoot);

    PaperMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("PaperMesh")
    );

    PaperMesh->SetupAttachment(SceneRoot);

    PaperMesh->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    DateText = CreateDefaultSubobject<UTextRenderComponent>(
        TEXT("DateText")
    );

    DateText->SetupAttachment(SceneRoot);

    DateText->SetHorizontalAlignment(
        EHTA_Center
    );

    DateText->SetVerticalAlignment(
        EVRTA_TextCenter
    );

    DateText->SetWorldSize(24.0f);

    DateText->SetTextRenderColor(
        FColor::Black
    );

    LastDayText = CreateDefaultSubobject<UTextRenderComponent>(
        TEXT("LastDayText")
    );

    LastDayText->SetupAttachment(DateText);

    LastDayText->SetHorizontalAlignment(
        EHTA_Center
    );

    LastDayText->SetVerticalAlignment(
        EVRTA_TextCenter
    );

    LastDayText->SetWorldSize(14.0f);

    LastDayText->SetTextRenderColor(
        FColor::Black
    );

    LastDayText->SetRelativeLocation(
        FVector(
            0.0f,
            0.0f,
            -28.0f
        )
    );

    LastDayText->SetHiddenInGame(true);

    DayOneText = FText::FromString(
        TEXT("6/4")
    );

    DayTwoText = FText::FromString(
        TEXT("6/5")
    );

    DayThreeText = FText::FromString(
        TEXT("6/6")
    );

    LastDayLabelText = FText::FromString(
        TEXT("LAST DAY")
    );

    DateText->SetText(DayOneText);
    LastDayText->SetText(LastDayLabelText);
}

void ATRWDatePaper::BeginPlay()
{
    Super::BeginPlay();

    UGameInstance* GameInstance =
        GetGameInstance();

    if (!GameInstance)
    {
        return;
    }

    ProgressSubsystem =
        GameInstance->GetSubsystem<UTRWProgressSubsystem>();

    if (!ProgressSubsystem)
    {
        return;
    }

    ProgressSubsystem->OnDayChanged.AddDynamic(
        this,
        &ATRWDatePaper::HandleDayChanged
    );

    UpdateDateText(
        ProgressSubsystem->GetCurrentDay()
    );
}

void ATRWDatePaper::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    if (IsValid(ProgressSubsystem))
    {
        ProgressSubsystem->OnDayChanged.RemoveDynamic(
            this,
            &ATRWDatePaper::HandleDayChanged
        );
    }

    Super::EndPlay(EndPlayReason);
}

void ATRWDatePaper::HandleDayChanged(
    int32 CurrentDay
)
{
    UpdateDateText(CurrentDay);
}

void ATRWDatePaper::UpdateDateText(
    int32 CurrentDay
)
{
    if (!DateText)
    {
        return;
    }

    if (LastDayText)
    {
        LastDayText->SetText(LastDayLabelText);
        LastDayText->SetHiddenInGame(true);
    }

    switch (CurrentDay)
    {
    case 1:
        DateText->SetText(DayOneText);
        break;

    case 2:
        DateText->SetText(DayTwoText);
        break;

    case 3:
        DateText->SetText(DayThreeText);

        if (LastDayText)
        {
            LastDayText->SetHiddenInGame(false);
        }

        break;

    default:
        DateText->SetText(FText::GetEmpty());
        break;
    }
}
