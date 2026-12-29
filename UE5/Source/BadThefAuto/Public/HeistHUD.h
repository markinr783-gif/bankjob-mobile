#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HeistHUD.generated.h"

UCLASS()
class BADTHEFAUTO_API AHeistHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
