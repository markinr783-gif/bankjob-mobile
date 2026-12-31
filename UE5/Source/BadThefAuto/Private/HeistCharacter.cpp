#include "HeistCharacter.h"

#include "BankPrologueDirector.h"
#include "HeistGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AHeistCharacter::AHeistCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    GetCapsuleComponent()->InitCapsuleSize(42.0f, 92.0f);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 620.0f, 0.0f);
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;
    GetCharacterMovement()->MaxWalkSpeedCrouched = 170.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1800.0f;
    GetCharacterMovement()->GroundFriction = 8.0f;
    GetCharacterMovement()->AirControl = 0.15f;

    GetMesh()->SetVisibility(false);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 390.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 52.0f, 68.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (CubeAsset.Succeeded()) CubeMesh = CubeAsset.Object;
    if (SphereAsset.Succeeded()) SphereMesh = SphereAsset.Object;
    if (CylinderAsset.Succeeded()) CylinderMesh = CylinderAsset.Object;
    if (ShapeMaterial.Succeeded()) BaseShapeMaterial = ShapeMaterial.Object;

    RebuildVisuals();
}

void AHeistCharacter::BeginPlay()
{
    Super::BeginPlay();
    MaxHealth = FMath::Max(1.0f, MaxHealth);
    Health = MaxHealth;
    MagazineCapacity = FMath::Max(1, MagazineCapacity);
    AmmoInMagazine = MagazineCapacity;
    ReserveAmmo = FMath::Max(0, StartingReserveAmmo);
}

float AHeistCharacter::TakeDamage(
    float DamageAmount,
    FDamageEvent const& DamageEvent,
    AController* EventInstigator,
    AActor* DamageCauser)
{
    if (DamageAmount <= 0.0f || Health <= 0.0f ||
        Pose == EHeistPose::Down || Pose == EHeistPose::Bound || Pose == EHeistPose::Grappled)
    {
        return 0.0f;
    }

    const float AcceptedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    const float AppliedDamage = FMath::Clamp(AcceptedDamage, 0.0f, Health);
    if (AppliedDamage <= 0.0f)
    {
        return 0.0f;
    }

    Health = FMath::Max(0.0f, Health - AppliedDamage);
    if (Health <= 0.0f)
    {
        HitReactRemaining = 0.0f;
        SetDowned(true);
    }
    else
    {
        HitReactRemaining = 0.28f;
        SetPose(EHeistPose::HitReact);
    }
    return AppliedDamage;
}

void AHeistCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (HitReactRemaining > 0.0f)
    {
        HitReactRemaining = FMath::Max(0.0f, HitReactRemaining - DeltaSeconds);
        if (HitReactRemaining <= 0.0f && Pose == EHeistPose::HitReact)
        {
            SetPose(EHeistPose::Neutral);
        }
    }

    if (IsPlayerControlled() || !FollowTarget)
    {
        return;
    }

    // Incapacitated crew members must not keep trying to follow their partner.
    if (Pose == EHeistPose::Down || Pose == EHeistPose::Bound || Pose == EHeistPose::Grappled)
    {
        GetCharacterMovement()->StopMovementImmediately();
        return;
    }

    // Do not chase a hidden, destroyed, or incapacitated follow target.
    const EHeistPose TargetPose = FollowTarget->GetPose();
    const bool bTargetUnavailable = FollowTarget->IsActorBeingDestroyed() ||
        FollowTarget->IsActorHiddenInGame() ||
        TargetPose == EHeistPose::Down ||
        TargetPose == EHeistPose::Bound ||
        TargetPose == EHeistPose::Grappled;
    if (bTargetUnavailable)
    {
        GetCharacterMovement()->StopMovementImmediately();
        return;
    }

    FVector ToTarget = FollowTarget->GetActorLocation() - GetActorLocation();
    ToTarget.Z = 0.0f;
    const float Distance = ToTarget.Size();

    if (Distance <= 260.0f)
    {
        GetCharacterMovement()->StopMovementImmediately();
        return;
    }

    ToTarget /= Distance;
    AddMovementInput(ToTarget, Distance > 850.0f ? 1.0f : 0.72f, true);
}

void AHeistCharacter::SetRole(EHeistRole NewRole)
{
    Role = NewRole;
    RebuildVisuals();
}

void AHeistCharacter::SetFollowTarget(AHeistCharacter* NewTarget)
{
    FollowTarget = NewTarget;
}

void AHeistCharacter::SetDowned(bool bIsDown)
{
    bSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;
    SetPose(bIsDown ? EHeistPose::Down : EHeistPose::Neutral);
    if (bIsDown)
    {
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    else
    {
        // Explicit revival restores health; ordinary unbinding preserves remaining health.
        if (Health <= 0.0f)
        {
            Health = MaxHealth;
        }
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
}

void AHeistCharacter::SetBound(bool bIsBound)
{
    if (bIsBound)
    {
        SetPose(EHeistPose::Bound);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }

    // Releasing restraints must restore collision and walking, not leave the NPC
    // permanently in the Down pose with movement disabled.
    SetDowned(false);
}

void AHeistCharacter::SetGrappled(bool bIsGrappled)
{
    SetPose(bIsGrappled ? EHeistPose::Grappled : EHeistPose::Neutral);
    if (bIsGrappled)
    {
        bSprinting = false;
        GetCharacterMovement()->MaxWalkSpeed = 360.0f;
        SetFollowTarget(nullptr);
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
    }
    else
    {
        GetCharacterMovement()->MaxWalkSpeed = 360.0f;
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
}

UStaticMeshComponent* AHeistCharacter::AddVisualPart(
    const TCHAR* PartName,
    const FVector& RelativeLocation,
    const FVector& DimensionsCm,
    const FLinearColor& Color,
    bool bUseSphere,
    bool bUseCylinder)
{
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, FName(PartName));
    Part->SetupAttachment(GetCapsuleComponent());
    Part->SetStaticMesh(bUseSphere ? SphereMesh : (bUseCylinder ? CylinderMesh : CubeMesh));
    // ACharacter's capsule origin is at mid-height; visual asset coordinates use feet as origin.
    Part->SetRelativeLocation(RelativeLocation + FVector(0.0f, 0.0f, -92.0f));
    Part->SetRelativeScale3D(DimensionsCm / 100.0f);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    if (BaseShapeMaterial)
    {
        UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        if (DynamicMaterial)
        {
            DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
            Part->SetMaterial(0, DynamicMaterial);
        }
    }
    Part->RegisterComponent();
    VisualParts.Add(Part);
    const FString PartLabel(PartName);
    if (PartLabel.Contains(TEXT("Head")) || PartLabel.Contains(TEXT("Hair")) ||
        PartLabel.Contains(TEXT("Eye")) || PartLabel.Contains(TEXT("Brow")) ||
        PartLabel.Contains(TEXT("Nose")) || PartLabel.Contains(TEXT("Mouth")) ||
        PartLabel.Contains(TEXT("Ear")) || PartLabel.Contains(TEXT("Beard")) ||
        PartLabel.Contains(TEXT("Temple")) || PartLabel.Contains(TEXT("Mask")) ||
        PartLabel.Contains(TEXT("Neck")))
    {
        HeadParts.Add(Part);
        HeadPartBaseTransforms.Add(Part->GetRelativeTransform());
    }
    if (PartLabel.Contains(TEXT("Thigh")) || PartLabel.Contains(TEXT("Shin")) || PartLabel.Contains(TEXT("Boot")))
    {
        LegParts.Add(Part);
        LegPartBaseTransforms.Add(Part->GetRelativeTransform());
    }
    return Part;
}

void AHeistCharacter::RebuildVisuals()
{
    for (UStaticMeshComponent* Part : VisualParts)
    {
        if (Part) Part->DestroyComponent();
    }
    VisualParts.Reset();
    ArmParts.Reset();
    LegParts.Reset();
    LegPartBaseTransforms.Reset();
    HeadParts.Reset();
    HeadPartBaseTransforms.Reset();
    TorsoPart = nullptr;
    HeadPart = nullptr;
    PelvisPart = nullptr;
    MaskPart = nullptr;

    FLinearColor Shirt(0.055f, 0.075f, 0.12f);
    FLinearColor Pants(0.035f, 0.045f, 0.065f);
    FLinearColor Skin(0.62f, 0.39f, 0.26f);
    FLinearColor Hair(0.075f, 0.055f, 0.045f);

    if (Role == EHeistRole::Trevor)
    {
        Shirt = FLinearColor(0.82f, 0.79f, 0.68f);
        Pants = FLinearColor(0.12f, 0.13f, 0.14f);
        Skin = FLinearColor(0.72f, 0.48f, 0.34f);
        Hair = FLinearColor(0.26f, 0.20f, 0.14f);
    }
    else if (Role == EHeistRole::Franklin)
    {
        Shirt = FLinearColor(0.08f, 0.29f, 0.15f);
        Pants = FLinearColor(0.075f, 0.09f, 0.11f);
        Skin = FLinearColor(0.39f, 0.25f, 0.18f);
        Hair = FLinearColor(0.018f, 0.018f, 0.02f);
    }
    else if (Role == EHeistRole::Brad)
    {
        Shirt = FLinearColor(0.32f, 0.12f, 0.12f);
        Pants = FLinearColor(0.08f, 0.09f, 0.11f);
        Hair = FLinearColor(0.12f, 0.08f, 0.06f);
    }
    else if (Role == EHeistRole::SecurityGuard)
    {
        Shirt = FLinearColor(0.055f, 0.10f, 0.17f);
        Pants = FLinearColor(0.045f, 0.055f, 0.08f);
    }
    else if (Role == EHeistRole::Hostage || Role == EHeistRole::BankEmployee)
    {
        Shirt = Role == EHeistRole::Hostage
            ? FLinearColor(0.46f, 0.19f, 0.16f)
            : FLinearColor(0.70f, 0.72f, 0.74f);
        Pants = FLinearColor(0.12f, 0.14f, 0.17f);
    }

    // Unreal forward is +X. Facial features and clothing fronts are placed on +X.
    TorsoPart = AddVisualPart(TEXT("Torso"), FVector(0, 0, 112), FVector(34, 56, 72), Shirt);
    PelvisPart = AddVisualPart(TEXT("Pelvis"), FVector(0, 0, 72), FVector(34, 48, 24), Pants);
    AddVisualPart(TEXT("Neck"), FVector(0, 0, 154), FVector(17, 17, 17), Skin, true);
    HeadPart = AddVisualPart(TEXT("Head"), FVector(0, 0, 177), FVector(34, 32, 39), Skin, true);
    AddVisualPart(TEXT("EarL"), FVector(0, -18, 178), FVector(8, 8, 13), Skin, true);
    AddVisualPart(TEXT("EarR"), FVector(0, 18, 178), FVector(8, 8, 13), Skin, true);

    // Eyes, brows and nose face forward, not sideways.
    AddVisualPart(TEXT("EyeL"), FVector(18, -7, 181), FVector(4, 5, 5), FLinearColor(0.035f, 0.025f, 0.02f), true);
    AddVisualPart(TEXT("EyeR"), FVector(18, 7, 181), FVector(4, 5, 5), FLinearColor(0.035f, 0.025f, 0.02f), true);
    AddVisualPart(TEXT("BrowL"), FVector(18, -7, 187), FVector(5, 9, 3), Hair);
    AddVisualPart(TEXT("BrowR"), FVector(18, 7, 187), FVector(5, 9, 3), Hair);
    AddVisualPart(TEXT("Nose"), FVector(22, 0, 174), FVector(8, 8, 10), Skin, true);
    AddVisualPart(TEXT("Mouth"), FVector(18, 0, 163), FVector(4, 10, 3), FLinearColor(0.25f, 0.08f, 0.07f));

    if (Role == EHeistRole::Michael)
    {
        AddVisualPart(TEXT("MichaelHairTop"), FVector(-2, 0, 198), FVector(27, 35, 11), Hair, true);
        AddVisualPart(TEXT("MichaelSidePart"), FVector(0, -14, 190), FVector(22, 7, 16), Hair);
        AddVisualPart(TEXT("SuitLapelL"), FVector(19, -13, 137), FVector(7, 17, 37), FLinearColor(0.12f, 0.17f, 0.25f));
        AddVisualPart(TEXT("SuitLapelR"), FVector(19, 13, 137), FVector(7, 17, 37), FLinearColor(0.12f, 0.17f, 0.25f));
        AddVisualPart(TEXT("ShirtFront"), FVector(19, 0, 127), FVector(6, 22, 47), FLinearColor(0.82f, 0.82f, 0.77f));
        AddVisualPart(TEXT("Tie"), FVector(23, 0, 125), FVector(5, 6, 36), FLinearColor(0.11f, 0.12f, 0.15f));
    }
    else if (Role == EHeistRole::Trevor)
    {
        // Receding hairline, rough beard and tattoo marks.
        AddVisualPart(TEXT("TrevorTempleL"), FVector(-1, -15, 190), FVector(14, 8, 16), Hair);
        AddVisualPart(TEXT("TrevorTempleR"), FVector(-1, 15, 190), FVector(14, 8, 16), Hair);
        AddVisualPart(TEXT("TrevorBackHair"), FVector(-12, 0, 190), FVector(15, 28, 12), Hair);
        AddVisualPart(TEXT("TrevorBeard"), FVector(17, 0, 159), FVector(13, 22, 13), FLinearColor(0.23f, 0.16f, 0.12f));
        AddVisualPart(TEXT("TrevorTattooL"), FVector(3, -23, 110), FVector(15, 4, 29), FLinearColor(0.25f, 0.20f, 0.17f));
        AddVisualPart(TEXT("TrevorTattooR"), FVector(3, 23, 110), FVector(15, 4, 29), FLinearColor(0.25f, 0.20f, 0.17f));
    }
    else if (Role == EHeistRole::Franklin)
    {
        AddVisualPart(TEXT("FranklinCloseCut"), FVector(-3, 0, 198), FVector(27, 34, 9), Hair);
        AddVisualPart(TEXT("FranklinJacketFront"), FVector(20, 0, 126), FVector(7, 42, 48), FLinearColor(0.045f, 0.17f, 0.09f));
        AddVisualPart(TEXT("FranklinChain"), FVector(23, 0, 151), FVector(4, 20, 4), FLinearColor(0.78f, 0.58f, 0.18f));
    }
    else if (Role == EHeistRole::Brad)
    {
        AddVisualPart(TEXT("BradCrewCut"), FVector(-3, 0, 199), FVector(24, 31, 8), Hair);
        AddVisualPart(TEXT("BradVest"), FVector(19, 0, 113), FVector(7, 42, 52), FLinearColor(0.12f, 0.13f, 0.15f));
        AddVisualPart(TEXT("BradShoulderL"), FVector(0, -30, 143), FVector(26, 17, 18), FLinearColor(0.20f, 0.12f, 0.13f));
        AddVisualPart(TEXT("BradShoulderR"), FVector(0, 30, 143), FVector(26, 17, 18), FLinearColor(0.20f, 0.12f, 0.13f));
    }
    else if (Role == EHeistRole::SecurityGuard)
    {
        AddVisualPart(TEXT("GuardCap"), FVector(-2, 0, 204), FVector(27, 35, 9), FLinearColor(0.04f, 0.07f, 0.12f));
        AddVisualPart(TEXT("Badge"), FVector(19, -10, 136), FVector(4, 9, 12), FLinearColor(0.78f, 0.66f, 0.30f));
    }

    for (int32 Side : {-1, 1})
    {
        UStaticMeshComponent* UpperArm = AddVisualPart(
            Side < 0 ? TEXT("UpperArmL") : TEXT("UpperArmR"),
            FVector(0, Side * 39, 132), FVector(21, 21, 42), Shirt, false, true);
        UStaticMeshComponent* Forearm = AddVisualPart(
            Side < 0 ? TEXT("ForearmL") : TEXT("ForearmR"),
            FVector(7, Side * 43, 99), FVector(18, 18, 34), Shirt, false, true);
        ArmParts.Add(UpperArm);
        ArmParts.Add(Forearm);

        AddVisualPart(Side < 0 ? TEXT("HandL") : TEXT("HandR"),
            FVector(16, Side * 43, 80), FVector(14, 14, 15), Skin, true);
        AddVisualPart(Side < 0 ? TEXT("ThighL") : TEXT("ThighR"),
            FVector(0, Side * 15, 52), FVector(24, 24, 44), Pants, false, true);
        AddVisualPart(Side < 0 ? TEXT("ShinL") : TEXT("ShinR"),
            FVector(2, Side * 15, 20), FVector(20, 20, 31), Pants, false, true);
        AddVisualPart(Side < 0 ? TEXT("BootL") : TEXT("BootR"),
            FVector(13, Side * 15, 7), FVector(38, 22, 13), FLinearColor(0.025f, 0.025f, 0.03f));
    }

    if (Role == EHeistRole::Michael || Role == EHeistRole::Trevor || Role == EHeistRole::Franklin || Role == EHeistRole::Brad)
    {
        MaskPart = AddVisualPart(TEXT("RobberyMask"), FVector(22, 0, 181),
            FVector(5, 28, 14), FLinearColor(0.015f, 0.018f, 0.022f));
        MaskPart->SetVisibility(bMaskVisible, true);

        const bool bLongGun = Role == EHeistRole::Trevor || Role == EHeistRole::Brad;
        if (bLongGun)
        {
            AddVisualPart(TEXT("WeaponStock"), FVector(0, 0, 120),
                FVector(34, 12, 17), FLinearColor(0.12f, 0.085f, 0.055f));
            AddVisualPart(TEXT("WeaponReceiver"), FVector(39, 0, 120),
                FVector(68, 9, 12), FLinearColor(0.045f, 0.05f, 0.055f));
            AddVisualPart(TEXT("WeaponBarrel"), FVector(91, 0, 122),
                FVector(44, 4, 5), FLinearColor(0.025f, 0.03f, 0.035f));
            AddVisualPart(TEXT("WeaponMagazine"), FVector(40, 0, 103),
                FVector(17, 8, 27), FLinearColor(0.07f, 0.075f, 0.08f));
            AddVisualPart(TEXT("WeaponFrontGrip"), FVector(62, 0, 108),
                FVector(9, 10, 22), FLinearColor(0.10f, 0.075f, 0.055f));
            AddVisualPart(TEXT("WeaponSight"), FVector(40, 0, 132),
                FVector(18, 8, 7), FLinearColor(0.13f, 0.14f, 0.15f));
        }
        else
        {
            AddVisualPart(TEXT("PistolSlide"), FVector(37, 0, 121),
                FVector(39, 8, 9), FLinearColor(0.055f, 0.06f, 0.065f));
            AddVisualPart(TEXT("PistolBarrel"), FVector(62, 0, 122),
                FVector(17, 4, 5), FLinearColor(0.025f, 0.03f, 0.035f));
            AddVisualPart(TEXT("PistolGrip"), FVector(30, 0, 106),
                FVector(12, 8, 20), FLinearColor(0.10f, 0.075f, 0.055f));
        }
    }
    else if (Role == EHeistRole::SecurityGuard)
    {
        AddVisualPart(TEXT("GuardPistolSlide"), FVector(36, 0, 120),
            FVector(34, 7, 8), FLinearColor(0.045f, 0.05f, 0.055f));
        AddVisualPart(TEXT("GuardPistolGrip"), FVector(29, 0, 105),
            FVector(10, 7, 17), FLinearColor(0.09f, 0.065f, 0.045f));
    }
    ApplyPose();
}

void AHeistCharacter::SetPose(EHeistPose NewPose)
{
    Pose = NewPose;
    ApplyPose();
}

void AHeistCharacter::SetMaskVisible(bool bVisible)
{
    bMaskVisible = bVisible;
    if (MaskPart) MaskPart->SetVisibility(bVisible, true);
}

void AHeistCharacter::ApplyPose()
{
    for (UStaticMeshComponent* Arm : ArmParts)
    {
        if (Arm) Arm->SetRelativeRotation(FRotator::ZeroRotator);
    }

    if (TorsoPart)
    {
        TorsoPart->SetRelativeLocation(FVector(0, 0, 20));
        TorsoPart->SetRelativeRotation(FRotator::ZeroRotator);
    }
    if (PelvisPart)
    {
        PelvisPart->SetRelativeLocation(FVector(0, 0, -20));
        PelvisPart->SetRelativeRotation(FRotator::ZeroRotator);
    }
    if (HeadPart)
    {
        HeadPart->SetRelativeLocation(FVector(0, 0, 85));
        HeadPart->SetRelativeRotation(FRotator::ZeroRotator);
    }

    for (int32 Index = 0; Index < LegParts.Num() && Index < LegPartBaseTransforms.Num(); ++Index)
    {
        if (LegParts[Index]) LegParts[Index]->SetRelativeTransform(LegPartBaseTransforms[Index]);
    }
    if (ArmParts.Num() < 4) return;

    switch (Pose)
    {
        case EHeistPose::Threatening:
        case EHeistPose::Aiming:
            ArmParts[0]->SetRelativeRotation(FRotator(-45.0f, 0.0f, -22.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(-35.0f, 0.0f, -10.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(-45.0f, 0.0f, 22.0f));
            ArmParts[3]->SetRelativeRotation(FRotator(-35.0f, 0.0f, 10.0f));
            break;
        case EHeistPose::HitReact:
            ArmParts[0]->SetRelativeRotation(FRotator(-18.0f, 0.0f, -48.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(-12.0f, 0.0f, 38.0f));
            if (TorsoPart) TorsoPart->SetRelativeRotation(FRotator(0.0f, 0.0f, -7.0f));
            break;
        case EHeistPose::HandsUp:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, -135.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(0.0f, 0.0f, -125.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, 135.0f));
            ArmParts[3]->SetRelativeRotation(FRotator(0.0f, 0.0f, 125.0f));
            break;
        case EHeistPose::Knocking:
        case EHeistPose::Striking:
            ArmParts[0]->SetRelativeRotation(FRotator(-55.0f, 0.0f, -25.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(-25.0f, 0.0f, -10.0f));
            break;
        case EHeistPose::Calming:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, -95.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, 95.0f));
            break;
        case EHeistPose::Binding:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, 135.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, -135.0f));
            break;
        case EHeistPose::Planting:
            ArmParts[0]->SetRelativeRotation(FRotator(35.0f, 0.0f, -55.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(20.0f, 0.0f, -30.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(35.0f, 0.0f, 55.0f));
            ArmParts[3]->SetRelativeRotation(FRotator(20.0f, 0.0f, 30.0f));
            break;
        case EHeistPose::Grappled:
            ArmParts[0]->SetRelativeRotation(FRotator(-30.0f, 0.0f, -55.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(-30.0f, 0.0f, 55.0f));
            break;
        case EHeistPose::Down:
        case EHeistPose::Bound:
            if (TorsoPart)
            {
                TorsoPart->SetRelativeLocation(FVector(0, 0, -44));
                TorsoPart->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
            }
            if (PelvisPart)
            {
                PelvisPart->SetRelativeLocation(FVector(-8, 0, -63));
                PelvisPart->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
            }
            for (int32 Index = 0; Index < HeadParts.Num() && Index < HeadPartBaseTransforms.Num(); ++Index)
            {
                if (HeadParts[Index])
                {
                    FTransform LyingTransform = HeadPartBaseTransforms[Index];
                    FVector LyingLocation = LyingTransform.GetLocation();
                    LyingLocation += FVector(35.0f, 0.0f, -120.0f);
                    LyingTransform.SetLocation(LyingLocation);
                    HeadParts[Index]->SetRelativeTransform(LyingTransform);
                }
            }
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, -72.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, 72.0f));
            if (LegParts.Num() >= 6)
            {
                for (int32 Index = 0; Index < LegParts.Num(); ++Index)
                {
                    if (LegParts[Index])
                    {
                        LegParts[Index]->SetRelativeLocation(FVector(-12.0f, Index % 2 == 0 ? -15.0f : 15.0f, -62.0f - Index * 2.0f));
                        LegParts[Index]->SetRelativeRotation(FRotator(-80.0f, 0.0f, 0.0f));
                    }
                }
            }
            if (Pose == EHeistPose::Bound)
            {
                ArmParts[1]->SetRelativeRotation(FRotator(0.0f, 0.0f, 85.0f));
                ArmParts[3]->SetRelativeRotation(FRotator(0.0f, 0.0f, -85.0f));
            }
            break;
        default:
            break;
    }
}

void AHeistCharacter::MoveForward(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
}

void AHeistCharacter::MoveRight(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
}

void AHeistCharacter::TurnCamera(float Value) { AddControllerYawInput(Value); }
void AHeistCharacter::LookCamera(float Value) { AddControllerPitchInput(Value); }

void AHeistCharacter::StartSprint()
{
    if (Health <= 0.0f || Pose == EHeistPose::Down ||
        Pose == EHeistPose::Bound || Pose == EHeistPose::Grappled)
    {
        return;
    }

    bSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = 610.0f;
}
void AHeistCharacter::StopSprint()
{
    bSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;
}

void AHeistCharacter::Interact()
{
    if (ABadThefAutoGameMode* GM = GetWorld() ? Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        if (ABankPrologueDirector* Director = GM->GetDirector()) Director->HandleInteract(this);
}
void AHeistCharacter::FireAction()
{
    if (!GetWorld() || !FollowCamera || Health <= 0.0f || AmmoInMagazine <= 0 ||
        Pose == EHeistPose::Down || Pose == EHeistPose::Bound || Pose == EHeistPose::Grappled)
    {
        return;
    }

    // Do not consume a round unless the camera is ready to perform the weapon trace.
    --AmmoInMagazine;

    // Preserve the scripted prologue beat, then resolve a real hitscan impact.
    if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
    {
        if (ABankPrologueDirector* Director = GM->GetDirector())
        {
            Director->HandleFire(this);
        }
    }

    const FVector TraceStart = FollowCamera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + FollowCamera->GetForwardVector() * 4500.0f;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HeistWeaponTrace), true, this);
    QueryParams.AddIgnoredActor(this);

    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
    {
        AHeistCharacter* HitCharacter = Cast<AHeistCharacter>(Hit.GetActor());
        if (HitCharacter && HitCharacter != this && HitCharacter->GetRole() == EHeistRole::SecurityGuard)
        {
            FPointDamageEvent DamageEvent(34.0f, Hit, FollowCamera->GetForwardVector(), nullptr);
            HitCharacter->TakeDamage(34.0f, DamageEvent, GetController(), this);
        }
    }
}
void AHeistCharacter::ReloadAction()
{
    if (Health <= 0.0f || AmmoInMagazine >= MagazineCapacity || ReserveAmmo <= 0 ||
        Pose == EHeistPose::Down || Pose == EHeistPose::Bound || Pose == EHeistPose::Grappled)
    {
        return;
    }

    const int32 NeededAmmo = MagazineCapacity - AmmoInMagazine;
    const int32 ReloadedAmmo = FMath::Min(NeededAmmo, ReserveAmmo);
    AmmoInMagazine += ReloadedAmmo;
    ReserveAmmo -= ReloadedAmmo;
}

void AHeistCharacter::SwitchHero()
{
    if (ABadThefAutoGameMode* GM = GetWorld() ? Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        GM->SwitchHero();
}

void AHeistCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AHeistCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AHeistCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AHeistCharacter::TurnCamera);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AHeistCharacter::LookCamera);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AHeistCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AHeistCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AHeistCharacter::Interact);
    PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AHeistCharacter::FireAction);
    PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AHeistCharacter::ReloadAction);
    PlayerInputComponent->BindAction(TEXT("SwitchHero"), IE_Pressed, this, &AHeistCharacter::SwitchHero);
}
