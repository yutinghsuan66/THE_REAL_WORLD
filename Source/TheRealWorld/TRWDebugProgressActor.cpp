#include "TRWDebugProgressActor.h"

#include "TRWProgressSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWDebugProgress,
    Log,
    All
);

ATRWDebugProgressActor::ATRWDebugProgressActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ATRWDebugProgressActor::BeginPlay()
{
    Super::BeginPlay();

#if !UE_BUILD_SHIPPING

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    UGameInstance* GameInstance =
        World->GetGameInstance();

    if (!GameInstance)
    {
        return;
    }

    UTRWProgressSubsystem* ProgressSubsystem =
        GameInstance->GetSubsystem<
            UTRWProgressSubsystem
        >();

    if (!ProgressSubsystem)
    {
        UE_LOG(
            LogTRWDebugProgress,
            Error,
            TEXT(
                "Progress subsystem is unavailable."
            )
        );

        return;
    }

    TArray<FGameplayTag> ProgressTagArray;

    InitialProgressTags.GetGameplayTagArray(
        ProgressTagArray
    );

    for (
        const FGameplayTag& ProgressTag :
        ProgressTagArray
    )
    {
        ProgressSubsystem->AddProgressTag(
            ProgressTag
        );

        UE_LOG(
            LogTRWDebugProgress,
            Display,
            TEXT(
                "Debug progress tag applied: %s"
            ),
            *ProgressTag.ToString()
        );
    }

#endif
}
