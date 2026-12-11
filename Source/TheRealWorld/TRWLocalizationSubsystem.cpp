#include "TRWLocalizationSubsystem.h"

#include "TRWLocalizationTypes.h"

#include "Engine/DataTable.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWLocalization,
    Log,
    All
);

namespace
{
    const TCHAR* LocalizationTablePath =
        TEXT(
            "/Game/Data/DT_Localization."
            "DT_Localization"
        );
}

void UTRWLocalizationSubsystem::Initialize(
    FSubsystemCollectionBase& Collection
)
{
    Super::Initialize(
        Collection
    );

    LocalizationTable =
        LoadObject<UDataTable>(
            nullptr,
            LocalizationTablePath
        );

    if (!LocalizationTable)
    {
        UE_LOG(
            LogTRWLocalization,
            Error,
            TEXT(
                "Failed to load localization table: %s"
            ),
            LocalizationTablePath
        );

        return;
    }

    UE_LOG(
        LogTRWLocalization,
        Display,
        TEXT(
            "Localization table loaded. Rows: %d"
        ),
        LocalizationTable->GetRowMap().Num()
    );
}

void UTRWLocalizationSubsystem::Deinitialize()
{
    LocalizationTable = nullptr;

    Super::Deinitialize();
}

FText UTRWLocalizationSubsystem::GetLocalizedText(
    FName TextName
) const
{
    return FText::FromString(
        GetLocalizedString(
            TextName
        )
    );
}

FString UTRWLocalizationSubsystem::
GetCurrentLanguageColumn() const
{
    const FString CultureName =
        UKismetInternationalizationLibrary::
            GetCurrentCulture();

    if (
        CultureName.StartsWith(
            TEXT("ja"),
            ESearchCase::IgnoreCase
        )
    )
    {
        return TEXT("JP");
    }

    if (
        CultureName.StartsWith(
            TEXT("zh-Hant"),
            ESearchCase::IgnoreCase
        ) ||
        CultureName.StartsWith(
            TEXT("zh-TW"),
            ESearchCase::IgnoreCase
        )
    )
    {
        return TEXT("ZH");
    }

    return TEXT("EG");
}

FString UTRWLocalizationSubsystem::GetLocalizedString(
    FName TextName
) const
{
    if (!LocalizationTable)
    {
        UE_LOG(
            LogTRWLocalization,
            Warning,
            TEXT(
                "Localization table is not loaded. "
                "Requested row: %s"
            ),
            *TextName.ToString()
        );

        return FString::Printf(
            TEXT("[Missing: %s]"),
            *TextName.ToString()
        );
    }

    const FTRWLocalizationRow* Row =
        LocalizationTable->
            FindRow<FTRWLocalizationRow>(
                TextName,
                TEXT("TRWLocalization"),
                false
            );

    if (!Row)
    {
        UE_LOG(
            LogTRWLocalization,
            Warning,
            TEXT(
                "Localization row was not found: %s"
            ),
            *TextName.ToString()
        );

        return FString::Printf(
            TEXT("[Missing: %s]"),
            *TextName.ToString()
        );
    }

    const FString LanguageColumn =
        GetCurrentLanguageColumn();

    FString Result;

    if (LanguageColumn == TEXT("JP"))
    {
        Result = Row->JP;
    }
    else if (LanguageColumn == TEXT("ZH"))
    {
        Result = Row->ZH;
    }
    else
    {
        Result = Row->EG;
    }

    if (Result.IsEmpty())
    {
        Result = Row->EG;
    }

    if (Result.IsEmpty())
    {
        UE_LOG(
            LogTRWLocalization,
            Warning,
            TEXT(
                "Localization text is empty. "
                "Row: %s, Column: %s"
            ),
            *TextName.ToString(),
            *LanguageColumn
        );

        return FString::Printf(
            TEXT("[Missing: %s]"),
            *TextName.ToString()
        );
    }

    Result.ReplaceInline(
        TEXT("\\r\\n"),
        TEXT("\n")
    );

    Result.ReplaceInline(
        TEXT("\\n"),
        TEXT("\n")
    );

    return Result;
}
