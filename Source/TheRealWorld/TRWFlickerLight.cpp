#include "TRWFlickerLight.h"

#include "TRWProgressSubsystem.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

ATRWFlickerLight::ATRWFlickerLight()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	LightComponent =
		CreateDefaultSubobject<UPointLightComponent>(TEXT("LightComponent"));

	LightComponent->SetupAttachment(SceneRoot);

	FlickerPattern =
	{
		true,
		false,
		true,
		false,
		true,
		true,
		false,
		false,
		false,
		false,
		false
	};
}

void ATRWFlickerLight::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UWorld* World = GetWorld();

	if (World && !World->IsGameWorld())
	{
		LightComponent->SetVisibility(bPreviewLightInEditor);
	}
}

void ATRWFlickerLight::BeginPlay()
{
	Super::BeginPlay();

	TurnLightOff();

	UGameInstance* GameInstance = GetGameInstance();

	if (GameInstance)
	{
		ProgressSubsystem =
			GameInstance->GetSubsystem<UTRWProgressSubsystem>();
	}

	if (ProgressSubsystem)
	{
		ProgressSubsystem->OnProgressTagAdded.AddDynamic(
			this,
			&ATRWFlickerLight::HandleProgressTagAdded
		);
	}

	const bool bActivationTagAlreadyActive =
		ProgressSubsystem &&
		ActivationTag.IsValid() &&
		ProgressSubsystem->HasProgressTag(ActivationTag);

	if (bStartActive || bActivationTagAlreadyActive)
	{
		StartFlicker();
	}
}

void ATRWFlickerLight::EndPlay(
	const EEndPlayReason::Type EndPlayReason
)
{
	if (IsValid(ProgressSubsystem))
	{
		ProgressSubsystem->OnProgressTagAdded.RemoveDynamic(
			this,
			&ATRWFlickerLight::HandleProgressTagAdded
		);
	}

	GetWorldTimerManager().ClearTimer(BeatTimerHandle);
	GetWorldTimerManager().ClearTimer(FlashTimerHandle);

	Super::EndPlay(EndPlayReason);
}

void ATRWFlickerLight::StartFlicker()
{
	if (bIsFlickering || FlickerPattern.IsEmpty())
	{
		return;
	}

	bIsFlickering = true;
	CurrentPatternIndex = 0;

	GetWorldTimerManager().ClearTimer(BeatTimerHandle);
	GetWorldTimerManager().ClearTimer(FlashTimerHandle);

	ProcessNextBeat();

	const float SafeBeatInterval =
		FMath::Max(BeatInterval, 0.01f);

	GetWorldTimerManager().SetTimer(
		BeatTimerHandle,
		this,
		&ATRWFlickerLight::ProcessNextBeat,
		SafeBeatInterval,
		true
	);
}

void ATRWFlickerLight::StopFlicker()
{
	bIsFlickering = false;

	GetWorldTimerManager().ClearTimer(BeatTimerHandle);
	GetWorldTimerManager().ClearTimer(FlashTimerHandle);

	CurrentPatternIndex = 0;

	TurnLightOff();
}

void ATRWFlickerLight::ProcessNextBeat()
{
	if (!bIsFlickering || FlickerPattern.IsEmpty())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(FlashTimerHandle);

	const bool bShouldFlash =
		FlickerPattern[CurrentPatternIndex];

	if (bShouldFlash)
	{
		TurnLightOn();

		const float SafeBeatInterval =
			FMath::Max(BeatInterval, 0.01f);

		const float SafeFlashDuration =
			FMath::Clamp(
				FlashDuration,
				0.01f,
				SafeBeatInterval
			);

		GetWorldTimerManager().SetTimer(
			FlashTimerHandle,
			this,
			&ATRWFlickerLight::TurnLightOff,
			SafeFlashDuration,
			false
		);
	}
	else
	{
		TurnLightOff();
	}

	++CurrentPatternIndex;

	if (CurrentPatternIndex >= FlickerPattern.Num())
	{
		CurrentPatternIndex = 0;
	}
}

void ATRWFlickerLight::TurnLightOn()
{
	if (!LightComponent)
	{
		return;
	}

	LightComponent->SetVisibility(true);
}

void ATRWFlickerLight::TurnLightOff()
{
	if (!LightComponent)
	{
		return;
	}

	LightComponent->SetVisibility(false);
}

void ATRWFlickerLight::HandleProgressTagAdded(
	FGameplayTag AddedTag
)
{
	if (!ActivationTag.IsValid())
	{
		return;
	}

	if (AddedTag.MatchesTag(ActivationTag))
	{
		StartFlicker();
	}
}
