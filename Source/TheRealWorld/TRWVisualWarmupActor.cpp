#include "TRWVisualWarmupActor.h"

#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"

DEFINE_LOG_CATEGORY_STATIC(
    LogTRWVisualWarmup,
    Log,
    All
);

ATRWVisualWarmupActor::ATRWVisualWarmupActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot =
        CreateDefaultSubobject<USceneComponent>(
            TEXT("SceneRoot")
        );

    SetRootComponent(SceneRoot);

    WarmupPostProcess =
        CreateDefaultSubobject<
            UPostProcessComponent
        >(
            TEXT("WarmupPostProcess")
        );

    WarmupPostProcess->SetupAttachment(
        SceneRoot
    );

    WarmupPostProcess->bUnbound = true;

    WarmupPostProcess->BlendWeight = 0.0f;

    WarmupPostProcess->Priority = 100000.0f;

    static ConstructorHelpers::FObjectFinder<
        UStaticMesh
    > WarmupMeshFinder(
        TEXT("/Engine/BasicShapes/Cube.Cube")
    );

    if (WarmupMeshFinder.Succeeded())
    {
        WarmupStaticMesh =
            WarmupMeshFinder.Object;
    }
}

void ATRWVisualWarmupActor::BeginPlay()
{
    Super::BeginPlay();

    GetWorldTimerManager().SetTimerForNextTick(
        this,
        &ATRWVisualWarmupActor::StartWarmup
    );
}

void ATRWVisualWarmupActor::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    GetWorldTimerManager().ClearTimer(
        WarmupTimerHandle
    );

    RemoveBlackOverlay();

    DestroyMeshWarmupComponents();

    if (WarmupPostProcess)
    {
        WarmupPostProcess->BlendWeight = 0.0f;

        WarmupPostProcess->
            Settings.
            WeightedBlendables.
            Array.
            Reset();
    }

    Super::EndPlay(EndPlayReason);
}

void ATRWVisualWarmupActor::StartWarmup()
{
    if (bWarmupStarted)
    {
        return;
    }

    bWarmupStarted = true;

    if (bUseBlackOverlay)
    {
        AddBlackOverlay();
    }

    CreateMeshWarmupComponents();

    ActivatePostProcessWarmup();

    GetWorldTimerManager().SetTimer(
        WarmupTimerHandle,
        this,
        &ATRWVisualWarmupActor::FinishWarmup,
        FMath::Max(
            0.05f,
            WarmupDuration
        ),
        false
    );

    UE_LOG(
        LogTRWVisualWarmup,
        Display,
        TEXT(
            "Visual warmup started. "
            "Mesh materials: %d, "
            "Post-process materials: %d"
        ),
        MeshMaterials.Num(),
        PostProcessMaterials.Num()
    );
}

void ATRWVisualWarmupActor::
CreateMeshWarmupComponents()
{
    if (!WarmupStaticMesh)
    {
        UE_LOG(
            LogTRWVisualWarmup,
            Warning,
            TEXT(
                "Warmup mesh could not be loaded."
            )
        );

        return;
    }

    APlayerController* PlayerController =
        UGameplayStatics::GetPlayerController(
            this,
            0
        );

    APlayerCameraManager* CameraManager =
        PlayerController
        ? PlayerController->PlayerCameraManager
        : nullptr;

    const FVector CameraLocation =
        CameraManager
        ? CameraManager->GetCameraLocation()
        : GetActorLocation();

    const FRotator CameraRotation =
        CameraManager
        ? CameraManager->GetCameraRotation()
        : GetActorRotation();

    const FVector Forward =
        CameraRotation.Vector();

    const FVector Right =
        FRotationMatrix(
            CameraRotation
        ).GetUnitAxis(EAxis::Y);

    const FVector Up =
        FRotationMatrix(
            CameraRotation
        ).GetUnitAxis(EAxis::Z);

    int32 ValidMaterialIndex = 0;

    for (UMaterialInterface* Material :
        MeshMaterials)
    {
        if (!Material)
        {
            continue;
        }

        UStaticMeshComponent* MeshComponent =
            NewObject<UStaticMeshComponent>(
                this
            );

        if (!MeshComponent)
        {
            continue;
        }

        AddInstanceComponent(MeshComponent);

        MeshComponent->SetMobility(
            EComponentMobility::Movable
        );

        MeshComponent->SetCollisionEnabled(
            ECollisionEnabled::NoCollision
        );

        MeshComponent->SetGenerateOverlapEvents(
            false
        );

        MeshComponent->SetCastShadow(false);

        MeshComponent->SetStaticMesh(
            WarmupStaticMesh
        );

        MeshComponent->SetMaterial(
            0,
            Material
        );

        MeshComponent->SetRelativeScale3D(
            FVector(0.05f)
        );

        MeshComponent->RegisterComponent();

        MeshComponent->AttachToComponent(
            SceneRoot,
            FAttachmentTransformRules::
                KeepWorldTransform
        );

        const int32 Column =
            ValidMaterialIndex % 5;

        const int32 Row =
            ValidMaterialIndex / 5;

        const float HorizontalOffset =
            (
                static_cast<float>(Column) -
                2.0f
            ) * 14.0f;

        const float VerticalOffset =
            (
                static_cast<float>(Row) -
                1.0f
            ) * 14.0f;

        const FVector WarmupLocation =
            CameraLocation +
            Forward * 100.0f +
            Right * HorizontalOffset +
            Up * VerticalOffset;

        MeshComponent->SetWorldLocation(
            WarmupLocation
        );

        MeshComponent->PrecachePSOs();

        if (TexturePrestreamDuration > 0.0f)
        {
            MeshComponent->PrestreamTextures(
                TexturePrestreamDuration,
                false,
                0
            );
        }

        WarmupMeshComponents.Add(
            MeshComponent
        );

        ++ValidMaterialIndex;
    }
}

void ATRWVisualWarmupActor::
ActivatePostProcessWarmup()
{
    if (!WarmupPostProcess)
    {
        return;
    }

    WarmupPostProcess->
        Settings.
        WeightedBlendables.
        Array.
        Reset();

    int32 ValidMaterialCount = 0;

    for (UMaterialInterface* Material :
        PostProcessMaterials)
    {
        if (!Material)
        {
            continue;
        }

        WarmupPostProcess->
            Settings.
            WeightedBlendables.
            Array.
            Add(
                FWeightedBlendable(
                    1.0f,
                    Material
                )
            );

        ++ValidMaterialCount;
    }

    WarmupPostProcess->BlendWeight =
        ValidMaterialCount > 0
        ? 1.0f
        : 0.0f;
}

void ATRWVisualWarmupActor::AddBlackOverlay()
{
    if (!GEngine ||
        !GEngine->GameViewport ||
        WarmupOverlayWidget.IsValid())
    {
        return;
    }

    WarmupOverlayWidget =
        SNew(SImage)
        .Image(
            FCoreStyle::Get().
            GetBrush(
                TEXT("WhiteBrush")
            )
        )
        .ColorAndOpacity(
            FLinearColor::Black
        );

    GEngine->GameViewport->
        AddViewportWidgetContent(
            WarmupOverlayWidget.ToSharedRef(),
            100000
        );
}

void ATRWVisualWarmupActor::FinishWarmup()
{
    if (bWarmupFinished)
    {
        return;
    }

    bWarmupFinished = true;

    if (WarmupPostProcess)
    {
        WarmupPostProcess->BlendWeight = 0.0f;

        WarmupPostProcess->
            Settings.
            WeightedBlendables.
            Array.
            Reset();
    }

    DestroyMeshWarmupComponents();

    RemoveBlackOverlay();

    UE_LOG(
        LogTRWVisualWarmup,
        Display,
        TEXT(
            "Visual warmup finished."
        )
    );
}

void ATRWVisualWarmupActor::
RemoveBlackOverlay()
{
    if (!WarmupOverlayWidget.IsValid())
    {
        return;
    }

    if (GEngine &&
        GEngine->GameViewport)
    {
        GEngine->GameViewport->
            RemoveViewportWidgetContent(
                WarmupOverlayWidget.ToSharedRef()
            );
    }

    WarmupOverlayWidget.Reset();
}

void ATRWVisualWarmupActor::
DestroyMeshWarmupComponents()
{
    for (UStaticMeshComponent* MeshComponent :
        WarmupMeshComponents)
    {
        if (IsValid(MeshComponent))
        {
            MeshComponent->DestroyComponent();
        }
    }

    WarmupMeshComponents.Reset();
}
