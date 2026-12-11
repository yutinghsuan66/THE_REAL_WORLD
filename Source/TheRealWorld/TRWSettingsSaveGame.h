#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TRWSettingsSaveGame.generated.h"

UCLASS()
class THEREALWORLD_API UTRWSettingsSaveGame
    : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    bool bInvertXAxis = false;

    UPROPERTY(SaveGame)
    bool bInvertYAxis = false;

    UPROPERTY(SaveGame)
    float MouseSensitivity = 1.0f;

    UPROPERTY(SaveGame)
    float GamepadSensitivity = 1.0f;

    UPROPERTY(SaveGame)
    bool bMotionBlurEnabled = false;
};
