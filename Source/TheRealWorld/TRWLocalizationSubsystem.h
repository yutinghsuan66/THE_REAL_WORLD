#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TRWLocalizationSubsystem.generated.h"

class UDataTable;

UCLASS()
class THEREALWORLD_API UTRWLocalizationSubsystem
    : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    virtual void Deinitialize() override;

    UFUNCTION(BlueprintPure, Category = "TRW|Localization")
    FText GetLocalizedText(
        FName TextName
    ) const;

    UFUNCTION(BlueprintPure, Category = "TRW|Localization")
    FString GetCurrentLanguageColumn() const;

private:
    FString GetLocalizedString(
        FName TextName
    ) const;

    UPROPERTY()
    TObjectPtr<UDataTable> LocalizationTable = nullptr;
};
