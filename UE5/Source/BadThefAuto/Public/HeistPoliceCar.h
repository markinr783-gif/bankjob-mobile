#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeistPoliceCar.generated.h"

class AHeistVanPawn;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class BADTHEFAUTO_API AHeistPoliceCar : public AActor
{
    GENERATED_BODY()

public:
    AHeistPoliceCar();
    virtual void Tick(float DeltaSeconds) override;

    void Activate(AHeistVanPawn* Target);
    void Deactivate();
    void SetPursuitOffset(float BackDistanceCm, float SideOffsetCm);

private:
    UPROPERTY(VisibleAnywhere, Category="Police")
    TObjectPtr<UBoxComponent> CollisionBody;

    UPROPERTY(VisibleAnywhere, Category="Police")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> RedBeacon;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> BlueBeacon;

    UPROPERTY()
    TObjectPtr<AHeistVanPawn> TargetVan;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseShapeMaterial;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> RedBeaconMaterial;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> BlueBeaconMaterial;

    bool bActive = false;
    float SirenPhase = 0.0f;
    float PursuitBackDistanceCm = 660.0f;
    float PursuitSideOffsetCm = 100.0f;

    UStaticMeshComponent* AddPart(
        const TCHAR* Name,
        const FVector& Location,
        const FVector& Dimensions,
        const FLinearColor& Color);

    void SetPartColor(UStaticMeshComponent* Part, const FLinearColor& Color);
};
