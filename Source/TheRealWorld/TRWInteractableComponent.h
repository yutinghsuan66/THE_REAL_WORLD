#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TRWInteractableComponent.generated.h"

class APlayerController;
class USoundBase;
class UTRWMessageWidget;


UENUM(BlueprintType)
enum class ETRWHighlightThickness : uint8
{
    Thin,
    Normal,
    Thick
};

inline int32 TRWHighlightStencilValue(ETRWHighlightThickness Thickness)
{
    switch (Thickness)
    {
    case ETRWHighlightThickness::Thin:
        return 2;
    case ETRWHighlightThickness::Thick:
        return 3;
    default:
        return 1;
    }
}

inline float TRWLegacyOutlineWidth(ETRWHighlightThickness Thickness)
{
    switch (Thickness)
    {
    case ETRWHighlightThickness::Thin:
        return 2.0f;
    case ETRWHighlightThickness::Thick:
        return 8.0f;
    default:
        return 6.0f;
    }
}

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FTRWInteractionSucceededSignature
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FTRWInteractionFailedSignature
);

UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class THEREALWORLD_API UTRWInteractableComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UTRWInteractableComponent();

    UFUNCTION(
        BlueprintCallable,
        Category = "TRW|Interaction"
    )
    bool TryInteract();

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Interaction Range"
    )
    float GetInteractionDistance() const
    {
        return InteractionDistance;
    }

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Interaction Range"
    )
    float GetInteractionAngleDegrees() const
    {
        return InteractionAngleDegrees;
    }

    float GetOutlineWidth() const { return NumericOutlineWidth; }
    virtual void PostLoad() override;

    UFUNCTION(
        BlueprintPure,
        Category = "TRW|Highlight"
    )
    int32 GetHighlightStencilValue() const
    {
        return TRWHighlightStencilValue(HighlightThickness);
    }

    UPROPERTY(
        BlueprintAssignable,
        Category = "TRW|Interaction"
    )
    FTRWInteractionSucceededSignature OnInteractionSucceeded;

    UPROPERTY(
        BlueprintAssignable,
        Category = "TRW|Interaction"
    )
    FTRWInteractionFailedSignature OnInteractionFailed;

protected:
    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Interaction Range",
        meta = (
            ClampMin = "0.0",
            UIMin = "0.0"
        )
    )
    float InteractionDistance = 200.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Interaction Range",
        meta = (
            ClampMin = "0.1",
            ClampMax = "89.0",
            UIMin = "0.1",
            UIMax = "45.0"
        )
    )
    float InteractionAngleDegrees = 8.0f;

    UPROPERTY()
    ETRWHighlightThickness HighlightThickness =
        ETRWHighlightThickness::Normal;

    UPROPERTY()
    float OutlineWidth = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TRW|Highlight",
        meta = (DisplayName = "Outline Width", ClampMin = "0.0", ClampMax = "12.0",
            ToolTip = "Width of this actor's focus outline. Zero hides the outline."))
    float NumericOutlineWidth = 6.0f;


    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Interaction"
    )
    bool bDisableAfterSuccess = true;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages"
    )
    TArray<FName> SuccessTextNames;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages",
        meta = (MultiLine = "true")
    )
    TArray<FText> SuccessMessages;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
            )
    )
    float SuccessMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages"
    )
    TObjectPtr<USoundBase> SuccessMessageSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages",
        meta = (ClampMin = "0.0")
    )
    float SuccessMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Success Messages",
        meta = (ClampMin = "0.01")
    )
    float SuccessMessageSoundPitch = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Failure Message"
    )
    FName FailureTextName;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Failure Message",
        meta = (
            ClampMin = "0.1",
            ClampMax = "3.0",
            UIMin = "0.5",
            UIMax = "2.0"
            )
    )
    float FailureMessageScale = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Failure Message"
    )
    TObjectPtr<USoundBase> FailureMessageSound;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Failure Message",
        meta = (ClampMin = "0.0")
    )
    float FailureMessageSoundVolume = 1.0f;

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "TRW|Failure Message",
        meta = (ClampMin = "0.01")
    )
    float FailureMessageSoundPitch = 1.0f;

private:
    UPROPERTY()
    TSubclassOf<UTRWMessageWidget> MessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UTRWMessageWidget> ActiveMessageWidget;

    UPROPERTY()
    TObjectPtr<APlayerController> ActivePlayerController;

    int32 CurrentSuccessMessageIndex = INDEX_NONE;

    bool bShowingSuccessMessages = false;

    void BeginSuccessMessageSequence();

    bool ShowCurrentSuccessMessage();

    int32 GetSuccessMessageCount() const;

    void ShowFailureMessage();

    bool ShowMessage(
        const FText& Message,
        float MessageScale,
        USoundBase* MessageSound,
        float MessageSoundVolume,
        float MessageSoundPitch
    );

    void RestorePlayerInput();

    UFUNCTION()
    void HandleMessageClosed();
};