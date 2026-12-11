#include "TRWBGMZone.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWBGMZone,
    Log,
    All
);

ATRWBGMZone::ATRWBGMZone()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerBox =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("TriggerBox")
        );

    SetRootComponent(TriggerBox);

    TriggerBox->SetBoxExtent(
        FVector(
            300.0f,
            300.0f,
            150.0f
        )
    );

    TriggerBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    TriggerBox->SetCollisionObjectType(
        ECC_WorldDynamic
    );

    TriggerBox->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    TriggerBox->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap
    );

    TriggerBox->SetGenerateOverlapEvents(true);
    TriggerBox->SetCanEverAffectNavigation(false);
}

void ATRWBGMZone::BeginPlay()
{
    Super::BeginPlay();

    TriggerBox->OnComponentBeginOverlap.RemoveDynamic(
        this,
        &ATRWBGMZone::HandleBeginOverlap
    );

    TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(
        this,
        &ATRWBGMZone::HandleBeginOverlap
    );

    TriggerBox->OnComponentEndOverlap.RemoveDynamic(
        this,
        &ATRWBGMZone::HandleEndOverlap
    );

    TriggerBox->OnComponentEndOverlap.AddUniqueDynamic(
        this,
        &ATRWBGMZone::HandleEndOverlap
    );

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "BGM zone ready. Actor: %s, Location: %s, Extent: %s, BGM: %s"
        ),
        *GetNameSafe(this),
        *GetActorLocation().ToCompactString(),
        *TriggerBox->GetScaledBoxExtent().ToCompactString(),
        *GetNameSafe(BGM)
    );

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    World->GetTimerManager().SetTimerForNextTick(
        FTimerDelegate::CreateWeakLambda(
            this,
            [this]()
            {
                APawn* PlayerPawn =
                    UGameplayStatics::GetPlayerPawn(
                        this,
                        0
                    );

                if (!PlayerPawn)
                {
                    UE_LOG(
                        LogTRWBGMZone,
                        Warning,
                        TEXT(
                            "Startup overlap check could not find the player pawn. Actor: %s"
                        ),
                        *GetNameSafe(this)
                    );

                    return;
                }

                if (!TriggerBox->IsOverlappingActor(
                    PlayerPawn
                ))
                {
                    UE_LOG(
                        LogTRWBGMZone,
                        Display,
                        TEXT(
                            "Player starts outside BGM zone. Actor: %s"
                        ),
                        *GetNameSafe(this)
                    );

                    return;
                }

                UE_LOG(
                    LogTRWBGMZone,
                    Display,
                    TEXT(
                        "Player starts inside BGM zone. Starting BGM. Actor: %s"
                    ),
                    *GetNameSafe(this)
                );

                ActivePlayerPawn = PlayerPawn;
                StartBGM();
            }
        )
    );
}

void ATRWBGMZone::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    ActivePlayerPawn.Reset();
    StopBGM();

    Super::EndPlay(EndPlayReason);
}

void ATRWBGMZone::HandleBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    APawn* PlayerPawn = nullptr;

    if (!IsLocalPlayerPawn(
        OtherActor,
        PlayerPawn
    ))
    {
        return;
    }

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "Player entered BGM zone. Actor: %s, Component: %s"
        ),
        *GetNameSafe(this),
        *GetNameSafe(OtherComponent)
    );

    if (ActivePlayerPawn.Get() == PlayerPawn &&
        ActiveBGMComponent &&
        ActiveBGMComponent->IsPlaying())
    {
        return;
    }

    ActivePlayerPawn = PlayerPawn;
    StartBGM();
}

void ATRWBGMZone::HandleEndOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex
)
{
    APawn* PlayerPawn = nullptr;

    if (!IsLocalPlayerPawn(
        OtherActor,
        PlayerPawn
    ))
    {
        return;
    }

    if (ActivePlayerPawn.Get() != PlayerPawn)
    {
        return;
    }

    if (TriggerBox->IsOverlappingActor(
        PlayerPawn
    ))
    {
        UE_LOG(
            LogTRWBGMZone,
            Display,
            TEXT(
                "A player component left the BGM zone, but the pawn is still inside. Actor: %s, Component: %s"
            ),
            *GetNameSafe(this),
            *GetNameSafe(OtherComponent)
        );

        return;
    }

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "Player left BGM zone. Stopping BGM. Actor: %s"
        ),
        *GetNameSafe(this)
    );

    ActivePlayerPawn.Reset();
    StopBGM();
}

void ATRWBGMZone::HandleBGMFinished()
{
    if (ActiveBGMComponent)
    {
        ActiveBGMComponent->OnAudioFinished.RemoveDynamic(
            this,
            &ATRWBGMZone::HandleBGMFinished
        );

        ActiveBGMComponent->DestroyComponent();
        ActiveBGMComponent = nullptr;
    }

    if (!bLoopWhileInside ||
        !ActivePlayerPawn.IsValid() ||
        !TriggerBox->IsOverlappingActor(
            ActivePlayerPawn.Get()
        ))
    {
        return;
    }

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "BGM finished while player is still inside. Restarting. Actor: %s"
        ),
        *GetNameSafe(this)
    );

    StartBGM();
}

bool ATRWBGMZone::IsLocalPlayerPawn(
    AActor* Actor,
    APawn*& OutPawn
) const
{
    OutPawn = Cast<APawn>(Actor);

    if (!OutPawn)
    {
        return false;
    }

    APlayerController* PlayerController =
        Cast<APlayerController>(
            OutPawn->GetController()
        );

    return
        PlayerController &&
        PlayerController->IsLocalController();
}

void ATRWBGMZone::StartBGM()
{
    StopBGM();

    if (!BGM)
    {
        UE_LOG(
            LogTRWBGMZone,
            Warning,
            TEXT(
                "BGM is not assigned. Actor: %s"
            ),
            *GetNameSafe(this)
        );

        return;
    }

    ActiveBGMComponent =
        UGameplayStatics::SpawnSound2D(
            this,
            BGM,
            BGMVolume,
            BGMPitch,
            0.0f,
            nullptr,
            false,
            false
        );

    if (!ActiveBGMComponent)
    {
        UE_LOG(
            LogTRWBGMZone,
            Error,
            TEXT(
                "Failed to create BGM audio component. Actor: %s, BGM: %s"
            ),
            *GetNameSafe(this),
            *GetNameSafe(BGM)
        );

        return;
    }

    ActiveBGMComponent->OnAudioFinished.AddUniqueDynamic(
        this,
        &ATRWBGMZone::HandleBGMFinished
    );

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "BGM started. Actor: %s, BGM: %s, Volume: %.2f, Pitch: %.2f"
        ),
        *GetNameSafe(this),
        *GetNameSafe(BGM),
        BGMVolume,
        BGMPitch
    );
}

void ATRWBGMZone::StopBGM()
{
    if (!ActiveBGMComponent)
    {
        return;
    }

    ActiveBGMComponent->OnAudioFinished.RemoveDynamic(
        this,
        &ATRWBGMZone::HandleBGMFinished
    );

    ActiveBGMComponent->Stop();
    ActiveBGMComponent->DestroyComponent();
    ActiveBGMComponent = nullptr;

    UE_LOG(
        LogTRWBGMZone,
        Display,
        TEXT(
            "BGM stopped. Actor: %s"
        ),
        *GetNameSafe(this)
    );
}
