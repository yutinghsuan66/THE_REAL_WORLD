#include "TRWInspectionSequenceComponent.h"

#include "TRWEndingSequenceComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWInspectionSequence,
    Log,
    All
);

UTRWInspectionSequenceComponent::
UTRWInspectionSequenceComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UTRWInspectionSequenceComponent::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT("Inspection component ready on actor: %s"),
        *GetNameSafe(GetOwner())
    );
}

void UTRWInspectionSequenceComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    if (!bEndingHandedOff)
    {
        if (ActiveCameraManager)
        {
            ActiveCameraManager->StopCameraFade();
        }

        RestorePlayerInput();
    }

    Super::EndPlay(EndPlayReason);
}

void UTRWInspectionSequenceComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction
)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    switch (State)
    {
    case ETRWInspectionState::Entering:
        UpdateEntering(DeltaTime);
        break;

    case ETRWInspectionState::Inspecting:
        UpdateInspecting(DeltaTime);
        break;

    case ETRWInspectionState::EventPlaying:
        UpdateInspectionEvent(DeltaTime);
        break;

    case ETRWInspectionState::Flickering:
        UpdateScreenFlicker(DeltaTime);
        break;

    case ETRWInspectionState::FadingToBlack:
        UpdateFinalBlackFade(DeltaTime);
        break;

    case ETRWInspectionState::BlackHold:
        UpdateBlackHold(DeltaTime);
        break;

    default:
        break;
    }
}

void UTRWInspectionSequenceComponent::StartInspection()
{
    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT("StartInspection called on actor: %s"),
        *GetNameSafe(GetOwner())
    );

    if (State != ETRWInspectionState::Idle)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Warning,
            TEXT(
                "Inspection start ignored because state is not Idle."
            )
        );
        return;
    }

    ActiveInspectionPoint = FindInspectionPoint();

    if (!ActiveInspectionPoint)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "Scene component '%s' was not found on actor: %s"
            ),
            *InspectionPointName.ToString(),
            *GetNameSafe(GetOwner())
        );
        return;
    }

    ActivePlayerController =
        UGameplayStatics::GetPlayerController(this, 0);

    if (
        !ActivePlayerController ||
        !ActivePlayerController->IsLocalController()
    )
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT("Local player controller was not found.")
        );

        ActivePlayerController = nullptr;
        return;
    }

    ActiveCameraManager =
        UGameplayStatics::GetPlayerCameraManager(this, 0);

    if (!ActiveCameraManager)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Warning,
            TEXT(
                "Player camera manager was not found. "
                "Screen flicker and fade will be skipped."
            )
        );
    }

    ActivePlayerPawn =
        ActivePlayerController->GetPawn();

    if (!ActivePlayerPawn)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT("Player pawn was not found.")
        );

        ActivePlayerController = nullptr;
        ActiveCameraManager = nullptr;
        return;
    }

    EntryStartLocation =
        ActivePlayerPawn->GetActorLocation();

    EntryStartControlRotation =
        ActivePlayerController->GetControlRotation();

    EntryElapsedTime = 0.0f;
    AccumulatedLookTime = 0.0f;
    EventElapsedTime = 0.0f;
    FlickerElapsedTime = 0.0f;
    BlackFadeElapsedTime = 0.0f;
    BlackHoldElapsedTime = 0.0f;
    CurrentScreenFadeAlpha = 0.0f;
    FlickerStepIndex = 0;

    bLookRequirementMet = false;
    bFinalLookTargetErrorLogged = false;
    bModelMoveComplete = false;
    bLightOffHandled = false;
    bEndingHandedOff = false;
    RuntimeModelMoves.Reset();

    ActivePlayerController->SetIgnoreMoveInput(true);
    bMoveInputLocked = true;

    if (
        ACharacter* Character =
            Cast<ACharacter>(ActivePlayerPawn)
    )
    {
        if (
            UCharacterMovementComponent*
                MovementComponent =
                    Character->GetCharacterMovement()
        )
        {
            MovementComponent->StopMovementImmediately();
        }
    }

    State = ETRWInspectionState::Entering;
    SetComponentTickEnabled(true);

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT("Inspection entry started. Target: %s"),
        *ActiveInspectionPoint->GetName()
    );
}

void UTRWInspectionSequenceComponent::UpdateEntering(
    float DeltaTime
)
{
    if (
        !ActivePlayerPawn ||
        !ActivePlayerController ||
        !ActiveInspectionPoint
    )
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "Inspection entry aborted because a required object became invalid."
            )
        );

        State = ETRWInspectionState::Idle;
        SetComponentTickEnabled(false);
        RestorePlayerInput();
        return;
    }

    EntryElapsedTime +=
        FMath::Max(DeltaTime, 0.0f);

    const float SafeDuration =
        FMath::Max(
            EnterDuration,
            KINDA_SMALL_NUMBER
        );

    const float LinearAlpha =
        FMath::Clamp(
            EntryElapsedTime / SafeDuration,
            0.0f,
            1.0f
        );

    const float SmoothAlpha =
        FMath::InterpEaseInOut(
            0.0f,
            1.0f,
            LinearAlpha,
            2.0f
        );

    const FVector TargetLocation =
        ActiveInspectionPoint->GetComponentLocation();

    const FRotator TargetRotation =
        ActiveInspectionPoint->GetComponentRotation();

    const FVector NewLocation =
        FMath::Lerp(
            EntryStartLocation,
            TargetLocation,
            SmoothAlpha
        );

    const FQuat NewRotationQuat =
        FQuat::Slerp(
            EntryStartControlRotation.Quaternion(),
            TargetRotation.Quaternion(),
            SmoothAlpha
        );

    ActivePlayerPawn->SetActorLocation(
        NewLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    ActivePlayerController->SetControlRotation(
        NewRotationQuat.Rotator()
    );

    if (LinearAlpha < 1.0f)
    {
        return;
    }

    ActivePlayerPawn->SetActorLocation(
        TargetLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    ActivePlayerController->SetControlRotation(
        TargetRotation
    );

    State = ETRWInspectionState::Inspecting;

    LastControlRotation =
        ActivePlayerController->GetControlRotation();

    AccumulatedLookTime = 0.0f;
    bLookRequirementMet = false;

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection mode entered. "
            "Movement is locked and look input remains available. "
            "Required active look time: %.2f seconds."
        ),
        RequiredLookTime
    );
}

void UTRWInspectionSequenceComponent::UpdateInspecting(
    float DeltaTime
)
{
    if (!ActivePlayerController)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "Inspection look tracking stopped because the player controller is invalid."
            )
        );

        SetComponentTickEnabled(false);
        return;
    }

    const FRotator CurrentControlRotation =
        ActivePlayerController->GetControlRotation();

    if (!bLookRequirementMet)
    {
        const float SafeDeltaTime =
            FMath::Max(
                DeltaTime,
                KINDA_SMALL_NUMBER
            );

        const float YawDelta =
            FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    LastControlRotation.Yaw,
                    CurrentControlRotation.Yaw
                )
            );

        const float PitchDelta =
            FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    LastControlRotation.Pitch,
                    CurrentControlRotation.Pitch
                )
            );

        const float AngularSpeedDegreesPerSecond =
            (YawDelta + PitchDelta) /
            SafeDeltaTime;

        if (
            AngularSpeedDegreesPerSecond >=
            MinLookSpeedDegreesPerSecond
        )
        {
            AccumulatedLookTime += DeltaTime;
        }

        if (
            AccumulatedLookTime >=
            RequiredLookTime
        )
        {
            AccumulatedLookTime =
                RequiredLookTime;

            bLookRequirementMet = true;

            UE_LOG(
                LogTRWInspectionSequence,
                Display,
                TEXT(
                    "Inspection active look time completed. "
                    "Waiting for the final look target."
                )
            );
        }
    }

    LastControlRotation =
        CurrentControlRotation;

    if (!bLookRequirementMet)
    {
        return;
    }

    if (!IsValid(FinalLookTarget))
    {
        if (!bFinalLookTargetErrorLogged)
        {
            bFinalLookTargetErrorLogged = true;

            UE_LOG(
                LogTRWInspectionSequence,
                Error,
                TEXT(
                    "FinalLookTarget is not assigned on actor: %s"
                ),
                *GetNameSafe(GetOwner())
            );
        }

        return;
    }

    float FinalLookAngle = 180.0f;

    if (!IsLookingAtFinalTarget(FinalLookAngle))
    {
        return;
    }

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Final look target acquired. "
            "Target: %s, Angle: %.2f degrees."
        ),
        *FinalLookTarget->GetName(),
        FinalLookAngle
    );

    BeginInspectionEvent();
}

bool UTRWInspectionSequenceComponent::
IsLookingAtFinalTarget(
    float& OutAngleDegrees
) const
{
    OutAngleDegrees = 180.0f;

    if (
        !IsValid(FinalLookTarget) ||
        !ActivePlayerController ||
        !ActivePlayerPawn
    )
    {
        return false;
    }

    FVector ViewLocation =
        ActivePlayerPawn->GetPawnViewLocation();

    FRotator ViewRotation =
        ActivePlayerController->GetControlRotation();

    if (ActiveCameraManager)
    {
        ViewLocation =
            ActiveCameraManager->GetCameraLocation();

        ViewRotation =
            ActiveCameraManager->GetCameraRotation();
    }

    const FVector ToTarget =
        FinalLookTarget->GetActorLocation() -
        ViewLocation;

    if (ToTarget.IsNearlyZero())
    {
        OutAngleDegrees = 0.0f;
        return true;
    }

    const FVector ViewDirection =
        ViewRotation.Vector().GetSafeNormal();

    const FVector TargetDirection =
        ToTarget.GetSafeNormal();

    const float DotProduct =
        FMath::Clamp(
            FVector::DotProduct(
                ViewDirection,
                TargetDirection
            ),
            -1.0f,
            1.0f
        );

    OutAngleDegrees =
        FMath::RadiansToDegrees(
            FMath::Acos(DotProduct)
        );

    return
        OutAngleDegrees <=
        FinalLookAngleDegrees;
}

void UTRWInspectionSequenceComponent::
BeginInspectionEvent()
{
    RuntimeModelMoves.Reset();

    for (
        int32 Index = 0;
        Index < ModelMoves.Num();
        ++Index
    )
    {
        const FTRWInspectionModelMove& Move =
            ModelMoves[Index];

        if (!IsValid(Move.Model))
        {
            UE_LOG(
                LogTRWInspectionSequence,
                Error,
                TEXT(
                    "ModelMoves[%d].Model is not assigned on actor: %s"
                ),
                Index,
                *GetNameSafe(GetOwner())
            );
            continue;
        }

        if (!IsValid(Move.Destination))
        {
            UE_LOG(
                LogTRWInspectionSequence,
                Error,
                TEXT(
                    "ModelMoves[%d].Destination is not assigned on actor: %s"
                ),
                Index,
                *GetNameSafe(GetOwner())
            );
            continue;
        }

        FRuntimeModelMove RuntimeMove;
        RuntimeMove.Model = Move.Model;
        RuntimeMove.Destination = Move.Destination;
        RuntimeMove.StartLocation =
            Move.Model->GetActorLocation();
        RuntimeMove.StartRotation =
            Move.Model->GetActorQuat();

        RuntimeModelMoves.Add(RuntimeMove);
    }

    if (ModelMoveSound)
    {
        UGameplayStatics::PlaySound2D(
            this,
            ModelMoveSound,
            ModelMoveSoundVolume,
            ModelMoveSoundPitch
        );

        UE_LOG(
            LogTRWInspectionSequence,
            Display,
            TEXT(
                "Inspection model move sound started: %s"
            ),
            *ModelMoveSound->GetName()
        );
    }

    if (RuntimeModelMoves.IsEmpty())
    {
        bModelMoveComplete = true;

        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "Inspection event has no valid model moves."
            )
        );
    }
    else
    {
        bModelMoveComplete = false;

        UE_LOG(
            LogTRWInspectionSequence,
            Display,
            TEXT(
                "Inspection model move started. Count: %d, Duration: %.2f"
            ),
            RuntimeModelMoves.Num(),
            ModelMoveDuration
        );
    }

    EventElapsedTime = 0.0f;
    bLightOffHandled = false;
    State = ETRWInspectionState::EventPlaying;
}

void UTRWInspectionSequenceComponent::
UpdateInspectionEvent(
    float DeltaTime
)
{
    EventElapsedTime +=
        FMath::Max(DeltaTime, 0.0f);

    if (!bModelMoveComplete)
    {
        const float SafeDuration =
            FMath::Max(
                ModelMoveDuration,
                KINDA_SMALL_NUMBER
            );

        const float LinearAlpha =
            FMath::Clamp(
                EventElapsedTime / SafeDuration,
                0.0f,
                1.0f
            );

        const float SmoothAlpha =
            FMath::InterpEaseInOut(
                0.0f,
                1.0f,
                LinearAlpha,
                2.0f
            );

        for (
            FRuntimeModelMove& RuntimeMove :
            RuntimeModelMoves
        )
        {
            AActor* Model =
                RuntimeMove.Model.Get();

            AActor* Destination =
                RuntimeMove.Destination.Get();

            if (
                !IsValid(Model) ||
                !IsValid(Destination)
            )
            {
                continue;
            }

            const FVector DestinationLocation =
                Destination->GetActorLocation();

            const FQuat DestinationRotation =
                Destination->GetActorQuat();

            const FVector NewLocation =
                FMath::Lerp(
                    RuntimeMove.StartLocation,
                    DestinationLocation,
                    SmoothAlpha
                );

            const FQuat NewRotation =
                FQuat::Slerp(
                    RuntimeMove.StartRotation,
                    DestinationRotation,
                    SmoothAlpha
                );

            Model->SetActorLocationAndRotation(
                NewLocation,
                NewRotation,
                false,
                nullptr,
                ETeleportType::TeleportPhysics
            );
        }

        if (LinearAlpha >= 1.0f)
        {
            for (
                FRuntimeModelMove& RuntimeMove :
                RuntimeModelMoves
            )
            {
                AActor* Model =
                    RuntimeMove.Model.Get();

                AActor* Destination =
                    RuntimeMove.Destination.Get();

                if (
                    !IsValid(Model) ||
                    !IsValid(Destination)
                )
                {
                    continue;
                }

                Model->SetActorLocationAndRotation(
                    Destination->GetActorLocation(),
                    Destination->GetActorQuat(),
                    false,
                    nullptr,
                    ETeleportType::TeleportPhysics
                );
            }

            bModelMoveComplete = true;

            UE_LOG(
                LogTRWInspectionSequence,
                Display,
                TEXT(
                    "Inspection model move completed. Count: %d"
                ),
                RuntimeModelMoves.Num()
            );
        }
    }

    if (
        !bLightOffHandled &&
        EventElapsedTime >= LightOffDelay
    )
    {
        TurnOffTargetLight();
    }

    if (
        bModelMoveComplete &&
        bLightOffHandled
    )
    {
        BeginScreenFlicker();
    }
}

void UTRWInspectionSequenceComponent::
TurnOffTargetLight()
{
    bLightOffHandled = true;

    if (!IsValid(TargetLightActor))
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "TargetLightActor is not assigned on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );
        return;
    }

    ULightComponent* LightComponent =
        TargetLightActor->
            FindComponentByClass<ULightComponent>();

    if (!LightComponent)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "TargetLightActor has no ULightComponent: %s"
            ),
            *TargetLightActor->GetName()
        );
        return;
    }

    LightComponent->SetVisibility(
        false,
        true
    );

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection target light turned off after %.2f seconds: %s"
        ),
        EventElapsedTime,
        *TargetLightActor->GetName()
    );
}

void UTRWInspectionSequenceComponent::
BeginScreenFlicker()
{
    if (
        ActivePlayerController &&
        !bLookInputLocked
    )
    {
        ActivePlayerController->
            SetIgnoreLookInput(true);

        bLookInputLocked = true;
    }

    if (
        !ActiveCameraManager ||
        FlickerCount <= 0
    )
    {
        CurrentScreenFadeAlpha = 0.0f;
        BeginFinalBlackFade();
        return;
    }

    FlickerStepIndex = 0;
    FlickerElapsedTime = 0.0f;
    CurrentScreenFadeAlpha =
        FMath::Clamp(
            FlickerDarkAlpha,
            0.0f,
            1.0f
        );

    SetScreenFade(CurrentScreenFadeAlpha);

    State = ETRWInspectionState::Flickering;

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection screen flicker started. Count: %d, Interval: %.2f"
        ),
        FlickerCount,
        FlickerInterval
    );
}

void UTRWInspectionSequenceComponent::
UpdateScreenFlicker(
    float DeltaTime
)
{
    FlickerElapsedTime +=
        FMath::Max(DeltaTime, 0.0f);

    const float SafeInterval =
        FMath::Max(
            FlickerInterval,
            KINDA_SMALL_NUMBER
        );

    while (FlickerElapsedTime >= SafeInterval)
    {
        FlickerElapsedTime -= SafeInterval;
        ++FlickerStepIndex;

        const int32 TotalSteps =
            FMath::Max(
                FlickerCount * 2,
                0
            );

        if (FlickerStepIndex >= TotalSteps)
        {
            BeginFinalBlackFade();
            return;
        }

        const bool bDarkStep =
            FlickerStepIndex % 2 == 0;

        CurrentScreenFadeAlpha =
            bDarkStep
                ? FMath::Clamp(
                    FlickerDarkAlpha,
                    0.0f,
                    1.0f
                )
                : 0.0f;

        SetScreenFade(
            CurrentScreenFadeAlpha
        );
    }
}

void UTRWInspectionSequenceComponent::
BeginFinalBlackFade()
{
    BlackFadeElapsedTime = 0.0f;
    BlackFadeStartAlpha =
        CurrentScreenFadeAlpha;

    State =
        ETRWInspectionState::FadingToBlack;

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection final fade to black started. Duration: %.2f"
        ),
        FinalBlackFadeDuration
    );
}

void UTRWInspectionSequenceComponent::
UpdateFinalBlackFade(
    float DeltaTime
)
{
    BlackFadeElapsedTime +=
        FMath::Max(DeltaTime, 0.0f);

    const float SafeDuration =
        FMath::Max(
            FinalBlackFadeDuration,
            KINDA_SMALL_NUMBER
        );

    const float Alpha =
        FMath::Clamp(
            BlackFadeElapsedTime /
                SafeDuration,
            0.0f,
            1.0f
        );

    CurrentScreenFadeAlpha =
        FMath::Lerp(
            BlackFadeStartAlpha,
            1.0f,
            Alpha
        );

    SetScreenFade(
        CurrentScreenFadeAlpha
    );

    if (Alpha >= 1.0f)
    {
        CurrentScreenFadeAlpha = 1.0f;
        SetScreenFade(1.0f);
        BeginBlackHold();
    }
}

void UTRWInspectionSequenceComponent::
BeginBlackHold()
{
    BlackHoldElapsedTime = 0.0f;
    State = ETRWInspectionState::BlackHold;

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection screen is fully black. Hold duration: %.2f"
        ),
        BlackHoldDuration
    );
}

void UTRWInspectionSequenceComponent::
UpdateBlackHold(
    float DeltaTime
)
{
    BlackHoldElapsedTime +=
        FMath::Max(DeltaTime, 0.0f);

    if (
        BlackHoldElapsedTime <
        BlackHoldDuration
    )
    {
        return;
    }

    BeginEndingHandoff();
}

void UTRWInspectionSequenceComponent::
BeginEndingHandoff()
{
    if (bEndingHandedOff)
    {
        return;
    }

    if (!IsValid(EndingSequenceActor))
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "EndingSequenceActor is not assigned on actor: %s"
            ),
            *GetNameSafe(GetOwner())
        );

        State = ETRWInspectionState::Complete;
        SetComponentTickEnabled(false);
        return;
    }

    UTRWEndingSequenceComponent* EndingSequenceComponent =
        EndingSequenceActor->
            FindComponentByClass<UTRWEndingSequenceComponent>();

    if (!EndingSequenceComponent)
    {
        UE_LOG(
            LogTRWInspectionSequence,
            Error,
            TEXT(
                "EndingSequenceActor has no TRWEndingSequenceComponent: %s"
            ),
            *EndingSequenceActor->GetName()
        );

        State = ETRWInspectionState::Complete;
        SetComponentTickEnabled(false);
        return;
    }

    bEndingHandedOff = true;
    State = ETRWInspectionState::Complete;
    SetComponentTickEnabled(false);

    UE_LOG(
        LogTRWInspectionSequence,
        Display,
        TEXT(
            "Inspection handed off to ending sequence actor: %s"
        ),
        *EndingSequenceActor->GetName()
    );

    EndingSequenceComponent->StartEndingSequenceFromBlack();
}

void UTRWInspectionSequenceComponent::
SetScreenFade(
    float Alpha
)
{
    if (!ActiveCameraManager)
    {
        return;
    }

    ActiveCameraManager->
        SetManualCameraFade(
            FMath::Clamp(
                Alpha,
                0.0f,
                1.0f
            ),
            FLinearColor::Black,
            false
        );
}

USceneComponent*
UTRWInspectionSequenceComponent::
FindInspectionPoint() const
{
    AActor* OwnerActor = GetOwner();

    if (!OwnerActor)
    {
        return nullptr;
    }

    TArray<USceneComponent*> SceneComponents;

    OwnerActor->GetComponents<
        USceneComponent
    >(SceneComponents);

    for (
        USceneComponent* SceneComponent :
        SceneComponents
    )
    {
        if (
            IsValid(SceneComponent) &&
            SceneComponent->GetFName() ==
                InspectionPointName
        )
        {
            return SceneComponent;
        }
    }

    return nullptr;
}

void UTRWInspectionSequenceComponent::
RestorePlayerInput()
{
    if (
        bMoveInputLocked &&
        ActivePlayerController
    )
    {
        ActivePlayerController->
            SetIgnoreMoveInput(false);
    }

    if (
        bLookInputLocked &&
        ActivePlayerController
    )
    {
        ActivePlayerController->
            SetIgnoreLookInput(false);
    }

    bMoveInputLocked = false;
    bLookInputLocked = false;
}
