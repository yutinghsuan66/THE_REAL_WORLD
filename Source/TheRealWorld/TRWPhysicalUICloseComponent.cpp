#include "TRWPhysicalUICloseComponent.h"

#include "TRWPhysicalUI.h"

#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWPhysicalUIClose,
    Log,
    All
);

UTRWPhysicalUICloseComponent::
UTRWPhysicalUICloseComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UTRWPhysicalUICloseComponent::
ClosePhysicalUI()
{
    AActor* OwnerActor = GetOwner();

    if (CloseSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            CloseSound,
            OwnerActor
                ? OwnerActor->GetActorLocation()
                : FVector::ZeroVector,
            CloseSoundVolume,
            CloseSoundPitch,
            0.0f,
            nullptr,
            nullptr,
            nullptr
        );
    }

    if (IsValid(TargetPhysicalUI))
    {
        TargetPhysicalUI->SetPhysicalUIActive(
            false
        );
    }
    else
    {
        UE_LOG(
            LogTRWPhysicalUIClose,
            Warning,
            TEXT("TargetPhysicalUI is not assigned.")
        );
    }

    ATRWPhysicalUI* OwnerPhysicalUI =
        Cast<ATRWPhysicalUI>(
            OwnerActor
        );

    if (IsValid(OwnerPhysicalUI))
    {
        OwnerPhysicalUI->SetPhysicalUIActive(
            false
        );
    }
    else
    {
        UE_LOG(
            LogTRWPhysicalUIClose,
            Warning,
            TEXT(
                "Owner actor is not an ATRWPhysicalUI: %s"
            ),
            *GetNameSafe(OwnerActor)
        );
    }

    UE_LOG(
        LogTRWPhysicalUIClose,
        Display,
        TEXT(
            "Physical UI close completed on actor: %s"
        ),
        *GetNameSafe(OwnerActor)
    );
}
