#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "TRWFlickerLight.generated.h"

class USceneComponent;
class UPointLightComponent;
class UTRWProgressSubsystem;

UCLASS()
class THEREALWORLD_API ATRWFlickerLight : public AActor
{
	GENERATED_BODY()

public:
	ATRWFlickerLight();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(
		const EEndPlayReason::Type EndPlayReason
	) override;

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> LightComponent;

	// Event
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker|Event")
	FGameplayTag ActivationTag;

	// Flicker Pattern
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker|Pattern")
	TArray<bool> FlickerPattern;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Flicker|Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01")
	)
	float BeatInterval = 0.25f;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Flicker|Timing",
		meta = (ClampMin = "0.01", UIMin = "0.01")
	)
	float FlashDuration = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker")
	bool bStartActive = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flicker")
	bool bIsFlickering = false;

	// Editor Preview
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editor Preview")
	bool bPreviewLightInEditor = true;

private:
	UPROPERTY()
	TObjectPtr<UTRWProgressSubsystem> ProgressSubsystem;

	int32 CurrentPatternIndex = 0;

	FTimerHandle BeatTimerHandle;
	FTimerHandle FlashTimerHandle;

	void ProcessNextBeat();
	void TurnLightOn();
	void TurnLightOff();

	UFUNCTION()
	void HandleProgressTagAdded(FGameplayTag AddedTag);

public:
	UFUNCTION(BlueprintCallable, Category = "Flicker")
	void StartFlicker();

	UFUNCTION(BlueprintCallable, Category = "Flicker")
	void StopFlicker();
};
