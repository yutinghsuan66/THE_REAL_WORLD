#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "TRWLocalizationTypes.generated.h"

USTRUCT(BlueprintType)
struct THEREALWORLD_API FTRWLocalizationRow
    : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString EG;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString JP;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString ZH;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString Usage;
};
