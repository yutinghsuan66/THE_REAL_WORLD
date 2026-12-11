#include "TRWLevelFadeInActor.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWLevelFadeIn,
    Log,
    All
);

ATRWLevelFadeInActor::ATRWLevelFadeInActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ATRWLevelFadeInActor::BeginPlay()
{
    Super::BeginPlay();

    PlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    if (!PlayerController)
    {
        UE_LOG(
            LogTRWLevelFadeIn,
            Error,
            TEXT(
                "Player controller is unavailable."
            )
        );

        return;
    }

    PlayerController->
        FlushPressedKeys();

    PlayerController->
        SetIgnoreMoveInput(
            true
        );

    PlayerController->
        SetIgnoreLookInput(
            true
        );

    PlayerController->
        bShowMouseCursor = false;

    PlayerController->
        bEnableClickEvents = false;

    PlayerController->
        bEnableMouseOverEvents = false;

    FInputModeGameOnly InputMode;

    PlayerController->
        SetInputMode(
            InputMode
        );

    if (PlayerController->
        PlayerCameraManager)
    {
        PlayerController->
            PlayerCameraManager->
            StartCameraFade(
                1.0f,
                1.0f,
                0.0f,
                FLinearColor::Black,
                false,
                true
            );
    }

    const float SafeFadeDelay =
        FMath::Max(
            0.0f,
            FadeDelay
        );

    if (SafeFadeDelay <= 0.0f)
    {
        StartFadeIn();
        return;
    }

    GetWorldTimerManager().SetTimer(
        FadeDelayTimerHandle,
        this,
        &ATRWLevelFadeInActor::
        StartFadeIn,
        SafeFadeDelay,
        false
    );
}

void ATRWLevelFadeInActor::StartFadeIn()
{
    if (!PlayerController)
    {
        return;
    }

    const float SafeFadeDuration =
        FMath::Max(
            0.0f,
            FadeDuration
        );

    if (PlayerController->
        PlayerCameraManager)
    {
        PlayerController->
            PlayerCameraManager->
            StartCameraFade(
                1.0f,
                0.0f,
                SafeFadeDuration,
                FLinearColor::Black,
                false,
                false
            );
    }

    UE_LOG(
        LogTRWLevelFadeIn,
        Display,
        TEXT(
            "Starting destination level fade in."
        )
    );

    if (SafeFadeDuration <= 0.0f)
    {
        FinishFadeIn();
        return;
    }

    GetWorldTimerManager().SetTimer(
        FadeCompleteTimerHandle,
        this,
        &ATRWLevelFadeInActor::
        FinishFadeIn,
        SafeFadeDuration,
        false
    );
}

void ATRWLevelFadeInActor::FinishFadeIn()
{
    if (!PlayerController)
    {
        return;
    }

    PlayerController->
        FlushPressedKeys();

    PlayerController->
        SetIgnoreMoveInput(
            false
        );

    PlayerController->
        SetIgnoreLookInput(
            false
        );

    UE_LOG(
        LogTRWLevelFadeIn,
        Display,
        TEXT(
            "Destination level fade in completed."
        )
    );
}