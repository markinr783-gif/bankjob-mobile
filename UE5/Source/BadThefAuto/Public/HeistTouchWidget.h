#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HeistTouchWidget.generated.h"

class UButton;
class UCanvasPanel;
class AHeistCharacter;

UCLASS()
class BADTHEFAUTO_API UHeistTouchWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;

private:
    UButton* AddControlButton(
        FName Name,
        const FText& Label,
        const FVector2D& Position,
        const FLinearColor& Color);

    AHeistCharacter* GetControlledHeistCharacter() const;

    UFUNCTION()
    void OnInteractClicked();

    UFUNCTION()
    void OnFireClicked();

    UFUNCTION()
    void OnReloadClicked();

    UFUNCTION()
    void OnSwitchClicked();

    UFUNCTION()
    void OnSprintClicked();

    UFUNCTION()
    void OnBrakeClicked();
};
