#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "HeistVanPawn.generated.h"

class UCameraComponent;
class UBoxComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class BADTHEFAUTO_API AHeistVanPawn : public APawn
{
    GENERATED_BODY()

public:
    AHeistVanPawn();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    float GetSpeedKmh() const { return SpeedCmPerSecond * 0.036f; }
    void TouchInteract() { Interact(); }
    void TouchBoost() { bBoost = !bBoost; }
    void TouchBrake() { bBrake = !bBrake; }
    void StopVehicle() { ThrottleInput = 0.0f; SteeringInput = 0.0f; SpeedCmPerSecond = 0.0f; bBrake = true; bBoost = false; }
    void PrepareForDrive() { ThrottleInput = 0.0f; SteeringInput = 0.0f; SpeedCmPerSecond = 0.0f; bBrake = false; bBoost = false; }
    void SetCompactCarStyle();
    bool IsCompactCarStyle() const { return bCompactCarStyle; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Vehicle")
    TObjectPtr<UBoxComponent> CollisionBody;

    UPROPERTY(VisibleAnywhere, Category="Vehicle")
    TObjectPtr<UStaticMeshComponent> VehicleBody;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CylinderMesh;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseShapeMaterial;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> VehicleParts;

    float ThrottleInput = 0.0f;
    float SteeringInput = 0.0f;
    float SpeedCmPerSecond = 0.0f;
    bool bBrake = false;
    bool bBoost = false;
    bool bCompactCarStyle = false;

    UStaticMeshComponent* AddVehiclePart(
        const TCHAR* Name,
        const FVector& Location,
        const FVector& Dimensions,
        const FLinearColor& Color,
        bool bCylinder = false,
        const FRotator& Rotation = FRotator::ZeroRotator);

    void MoveThrottle(float Value);
    void Steer(float Value);
    void TurnCamera(float Value);
    void LookCamera(float Value);
    void StartBrake();
    void StopBrake();
    void StartBoost();
    void StopBoost();
    void Interact();
};
