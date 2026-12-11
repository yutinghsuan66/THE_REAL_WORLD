#include "TRWTitleGameMode.h"

#include "TRWTitlePlayerController.h"

ATRWTitleGameMode::ATRWTitleGameMode()
{
    PlayerControllerClass = ATRWTitlePlayerController::StaticClass();
}