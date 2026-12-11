#include "TRWReactivePhysicalUI.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWReactivePhysicalUI,
    Log,
    All
);

ATRWReactivePhysicalUI::ATRWReactivePhysicalUI()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorTickEnabled(false);

    ReactionTrigger = CreateDefaultSubobject<UBoxComponent>(
        TEXT("ReactionTrigger")
    );

    ReactionTrigger->SetupAttachment(RootComponent);

    ReactionTrigger->SetBoxExtent(
        FVector(
            150.0f,
            150.0f,
            120.0f
        )
    );

    ReactionTrigger->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    ReactionTrigger->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    ReactionTrigger->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap
    );

    ReactionTrigger->SetGenerateOverlapEvents(true);

    ReactionTrigger->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWReactivePhysicalUI::HandleReactionTriggerBeginOverlap
    );

    MoveTarget = CreateDefaultSubobject<USceneComponent>(
        TEXT("MoveTarget")
    );

    MoveTarget->SetupAttachment(RootComponent);
}

void ATRWReactivePhysicalUI::BeginPlay()
{
    Super::BeginPlay();

    TargetWorldLocation = MoveTarget->GetComponentLocation();

    UE_LOG(
        LogTRWReactivePhysicalUI,
        Display,
        TEXT(
            "Ready. Actor=%s Start=%s Target=%s Trigger=%s"
        ),
        *GetName(),
        *GetActorLocation().ToCompactString(),
        *TargetWorldLocation.ToCompactString(),
        *ReactionTrigger->GetComponentLocation().ToCompactString()
    );
}

void ATRWReactivePhysicalUI::SetPhysicalUIActive(
    bool bActive
)
{
    Super::SetPhysicalUIActive(
        bActive
    );

    if (!bActive)
    {
        SetActorTickEnabled(
            false
        );

        return;
    }

    if (!bHasReacted)
    {
        SetActorHiddenInGame(
            true
        );

        SetActorTickEnabled(
            true
        );
    }

    UE_LOG(
        LogTRWReactivePhysicalUI,
        Display,
        TEXT(
            "Armed. Actor=%s"
        ),
        *GetName()
    );
}

void ATRWReactivePhysicalUI::Tick(
    float DeltaTime
)
{
    Super::Tick(
        DeltaTime
    );

    if (
        IsPhysicalUIActive() &&
        !bHasReacted &&
        !bIsMoving
        )
    {
        APawn* PlayerPawn =
            UGameplayStatics::GetPlayerPawn(
                this,
                0
            );

        if (PlayerPawn)
        {
            const FVector LocalPlayerLocation =
                ReactionTrigger->
                GetComponentTransform().
                InverseTransformPosition(
                    PlayerPawn->GetActorLocation()
                );

            const FVector BoxExtent =
                ReactionTrigger->
                GetUnscaledBoxExtent();

            const bool bPlayerInsideBox =
                FMath::Abs(
                    LocalPlayerLocation.X
                ) <= BoxExtent.X &&
                FMath::Abs(
                    LocalPlayerLocation.Y
                ) <= BoxExtent.Y &&
                FMath::Abs(
                    LocalPlayerLocation.Z
                ) <= BoxExtent.Z;

            if (bPlayerInsideBox)
            {
                UE_LOG(
                    LogTRWReactivePhysicalUI,
                    Display,
                    TEXT(
                        "Player entered ReactionTrigger. "
                        "Starting move."
                    )
                );

                StartReactionMove();
            }
        }
    }

    if (!bIsMoving)
    {
        return;
    }

    MoveElapsedTime += DeltaTime;

    const float Alpha =
        FMath::Clamp(
            MoveElapsedTime /
            FMath::Max(
                MoveDuration,
                KINDA_SMALL_NUMBER
            ),
            0.0f,
            1.0f
        );

    const float MoveAlpha =
        FMath::InterpEaseOut(
            0.0f,
            1.0f,
            Alpha,
            4.0f
        );

    SetActorLocation(
        FMath::Lerp(
            StartLocation,
            TargetWorldLocation,
            MoveAlpha
        )
    );

    if (Alpha >= 1.0f)
    {
        SetActorLocation(
            TargetWorldLocation
        );

        bIsMoving = false;

        SetActorTickEnabled(
            false
        );

        UE_LOG(
            LogTRWReactivePhysicalUI,
            Display,
            TEXT(
                "Move finished. Actor=%s Location=%s"
            ),
            *GetName(),
            *GetActorLocation().ToCompactString()
        );
    }
}

void ATRWReactivePhysicalUI::HandleReactionTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    UE_LOG(
        LogTRWReactivePhysicalUI,
        Display,
        TEXT(
            "ReactionTrigger overlap. Actor=%s OtherActor=%s Active=%s Reacted=%s Moving=%s"
        ),
        *GetName(),
        *GetNameSafe(OtherActor),
        IsPhysicalUIActive()
        ? TEXT("true")
        : TEXT("false"),
        bHasReacted
        ? TEXT("true")
        : TEXT("false"),
        bIsMoving
        ? TEXT("true")
        : TEXT("false")
    );

    if (
        bHasReacted ||
        bIsMoving ||
        !IsPhysicalUIActive()
        )
    {
        return;
    }

    APawn* PlayerPawn =
        Cast<APawn>(
            OtherActor
        );

    if (!PlayerPawn)
    {
        return;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            PlayerPawn->GetController()
        );

    if (
        !PlayerController ||
        !PlayerController->IsLocalController()
        )
    {
        return;
    }

    StartReactionMove();
}

void ATRWReactivePhysicalUI::StartReactionMove()
{
    bHasReacted = true;
    bIsMoving = true;

    StartLocation =
        GetActorLocation();

    MoveElapsedTime = 0.0f;

    SetActorHiddenInGame(
        false
    );

    if (MoveSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            MoveSound,
            StartLocation,
            MoveSoundVolume,
            MoveSoundPitch,
            0.0f,
            nullptr,
            nullptr,
            nullptr
        );
    }

    SetActorTickEnabled(
        true
    );

    UE_LOG(
        LogTRWReactivePhysicalUI,
        Display,
        TEXT(
            "Move started. Actor=%s Start=%s Target=%s Duration=%.3f"
        ),
        *GetName(),
        *StartLocation.ToCompactString(),
        *TargetWorldLocation.ToCompactString(),
        MoveDuration
    );
}