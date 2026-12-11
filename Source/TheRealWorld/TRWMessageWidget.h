#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TRWMessageWidget.generated.h"

class UButton;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FTRWMessageClosed
);

UCLASS()
class THEREALWORLD_API UTRWMessageWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetMessageText(
        const FText& NewMessageText
    );

    void SetMessageScale(
        float NewScale
    );

    void SetMessageOffset(
        const FVector2D& NewOffset
    );

    void SetMessageOpacity(
        float NewOpacity
    );

    void SetCloseButtonVisible(
        bool bVisible
    );

    void SetCloseInteractionEnabled(
        bool bEnabled
    );

    UWidget* GetPreferredFocusWidget();

    void FocusCloseButton();

    void SetNativeCloseCallback(
        const FSimpleDelegate& NewCallback
    );

    void ClearNativeCloseCallback();

    UPROPERTY(
        BlueprintAssignable,
        Category = "Message"
    )
    FTRWMessageClosed OnMessageClosed;

protected:
    virtual void NativeConstruct() override;

    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    virtual FReply NativeOnMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    UPROPERTY(
        meta = (BindWidget)
    )
    TObjectPtr<UTextBlock> MissionText;

    UPROPERTY(
        meta = (BindWidget)
    )
    TObjectPtr<UTextBlock> MessageText;

    UPROPERTY(
        meta = (BindWidget)
    )
    TObjectPtr<UButton> CloseButton;

    UPROPERTY(
        meta = (BindWidget)
    )
    TObjectPtr<UWidget> MessagePanel;

private:
    UFUNCTION()
    void HandleCloseClicked();

    void RefreshLocalizedText();

    bool HasConnectedGamepad() const;

    void ApplyInputDeviceCursorState();

    FSimpleDelegate NativeCloseCallback;

    bool bCloseInteractionEnabled = true;

    bool bCursorStateInitialized = false;

    bool bLastGamepadState = false;
};
