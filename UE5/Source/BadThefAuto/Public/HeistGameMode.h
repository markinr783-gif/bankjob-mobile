#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HeistCharacter.h"
#include "HeistGameMode.generated.h"

class ABankPrologueDirector;
class AHeistVanPawn;

UCLASS()
class BADTHEFAUTO_API ABadThefAutoGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ABadThefAutoGameMode();
    virtual void BeginPlay() override;

    void SwitchHero();
    void PossessRole(EHeistRole Role);
    void UnlockFranklin();
    void EnterVan(AHeistCharacter* Driver);
    void ExitVan();
    AHeistVanPawn* GetVan() const { return Van; }
    AHeistVanPawn* GetRepoCar() const { return RepoCar; }
    void EnterRepoCar(AHeistCharacter* Driver);
    AHeistCharacter* GetFranklin() const { return Franklin; }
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
    TObjectPtr<AHeistCharacter> Franklin;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Brad;

    UPROPERTY()
    TObjectPtr<ABankPrologueDirector> Director;

    UPROPERTY()
    TObjectPtr<AHeistVanPawn> Van;

    UPROPERTY()
    TObjectPtr<AHeistVanPawn> RepoCar;

    UPROPERTY()
    TObjectPtr<AHeistVanPawn> DrivenVehicle;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> VehicleDriver;

    bool bFranklinUnlocked = false;

    void EnterVehicle(AHeistCharacter* Driver, AHeistVanPawn* Vehicle);
    AHeistCharacter* SpawnCharacter(EHeistRole Role, const FVector& Location);
};
