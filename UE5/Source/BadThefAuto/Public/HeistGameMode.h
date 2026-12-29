#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HeistCharacter.h"
#include "HeistGameMode.generated.h"

class ABankPrologueDirector;

UCLASS()
class BADTHEFAUTO_API ABadThefAutoGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ABadThefAutoGameMode();
    virtual void BeginPlay() override;

    void SwitchHero();
    void PossessRole(EHeistRole Role);
    ABankPrologueDirector* GetDirector() const { return Director; }
    FString GetObjective() const;
    FString GetHint() const;
    FString GetActiveHeroLabel() const;

private:
    UPROPERTY()
    TObjectPtr<AHeistCharacter> Michael;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Trevor;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Brad;

    UPROPERTY()
    TObjectPtr<ABankPrologueDirector> Director;

    AHeistCharacter* SpawnCharacter(EHeistRole Role, const FVector& Location);
};
