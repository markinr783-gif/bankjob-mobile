#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HeistCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EHeistRole : uint8
{
    Michael,
    Trevor,
    Franklin,
    Brad,
    SecurityGuard,
    Hostage,
    BankEmployee
};

UENUM(BlueprintType)
enum class EHeistPose : uint8
{
    Neutral,
    Threatening,
    HandsUp,
    Knocking,
    Calming,
    Striking,
    Binding,
    Planting,
    Aiming,
    HitReact,
    Grappled,
    Down,
    Bound
};

UCLASS()
class BADTHEFAUTO_API AHeistCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHeistCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void SetRole(EHeistRole NewRole);
    EHeistRole GetRole() const { return Role; }
    void SetPose(EHeistPose NewPose);
    EHeistPose GetPose() const { return Pose; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    int32 GetAmmoInMagazine() const { return AmmoInMagazine; }
    int32 GetReserveAmmo() const { return ReserveAmmo; }
    void SetFollowTarget(AHeistCharacter* NewTarget);
    void SetDowned(bool bIsDown);
    void SetBound(bool bIsBound);
    void SetGrappled(bool bIsGrappled);
    void SetMaskVisible(bool bVisible);
    void TouchInteract() { Interact(); }
    void TouchFire() { FireAction(); }
    void TouchReload() { ReloadAction(); }
    void TouchSwitchHero() { SwitchHero(); }
    void TouchSprint() { bSprinting ? StopSprint() : StartSprint(); }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(EditAnywhere, Category="Character")
    EHeistRole Role = EHeistRole::Michael;

    UPROPERTY(VisibleAnywhere, Category="Character")
    EHeistPose Pose = EHeistPose::Neutral;

    UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(VisibleInstanceOnly, Category="Combat")
    float Health = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="1"))
    int32 MagazineCapacity = 12;

    UPROPERTY(VisibleInstanceOnly, Category="Combat")
    int32 AmmoInMagazine = 12;

    UPROPERTY(EditDefaultsOnly, Category="Combat", meta=(ClampMin="0"))
    int32 StartingReserveAmmo = 60;

    UPROPERTY(VisibleInstanceOnly, Category="Combat")
    int32 ReserveAmmo = 60;

    float HitReactRemaining = 0.0f;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> FollowTarget;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> VisualParts;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ArmParts;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> LegParts;

    UPROPERTY()
    TArray<FTransform> LegPartBaseTransforms;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> HeadParts;

    UPROPERTY()
    TArray<FTransform> HeadPartBaseTransforms;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> SphereMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CylinderMesh;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseShapeMaterial;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> TorsoPart;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> HeadPart;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> PelvisPart;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> MaskPart;

    bool bMaskVisible = true;

    bool bSprinting = false;

    UStaticMeshComponent* AddVisualPart(
        const TCHAR* PartName,
        const FVector& RelativeLocation,
        const FVector& DimensionsCm,
        const FLinearColor& Color,
        bool bUseSphere = false,
        bool bUseCylinder = false);

    void RebuildVisuals();
    void ApplyPose();

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnCamera(float Value);
    void LookCamera(float Value);
    void StartSprint();
    void StopSprint();
    void Interact();
    void FireAction();
    void ReloadAction();
    void SwitchHero();
};
