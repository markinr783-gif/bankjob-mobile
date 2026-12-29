#include "HeistCharacter.h"

#include "BankPrologueDirector.h"
#include "HeistGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

AHeistCharacter::AHeistCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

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
    if (CubeAsset.Succeeded()) CubeMesh = CubeAsset.Object;
    if (SphereAsset.Succeeded()) SphereMesh = SphereAsset.Object;

    RebuildVisuals();
}

void AHeistCharacter::BeginPlay()
{
    Super::BeginPlay();
}

void AHeistCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!IsPlayerControlled() && FollowTarget && !FollowTarget->IsActorBeingDestroyed())
    {
        FVector ToTarget = FollowTarget->GetActorLocation() - GetActorLocation();
        ToTarget.Z = 0.0f;
        const float Distance = ToTarget.Size();

        if (Distance > 260.0f)
        {
            ToTarget.Normalize();
            AddMovementInput(ToTarget, Distance > 850.0f ? 1.0f : 0.72f, true);
        }
    }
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
    SetPose(bIsDown ? EHeistPose::Down : EHeistPose::Neutral);
    if (bIsDown) GetCharacterMovement()->DisableMovement();
    else GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void AHeistCharacter::SetBound(bool bIsBound)
{
    SetPose(bIsBound ? EHeistPose::Bound : EHeistPose::Down);
    GetCharacterMovement()->DisableMovement();
}

UStaticMeshComponent* AHeistCharacter::AddVisualPart(
    const TCHAR* PartName,
    const FVector& RelativeLocation,
    const FVector& DimensionsCm,
    const FLinearColor& Color,
    bool bUseSphere)
{
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, FName(PartName));
    Part->SetupAttachment(GetCapsuleComponent());
    Part->SetStaticMesh(bUseSphere ? SphereMesh : CubeMesh);
    Part->SetRelativeLocation(RelativeLocation);
    Part->SetRelativeScale3D(DimensionsCm / 100.0f);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetVectorParameterValueOnMaterials(TEXT("Color"), Color);
    Part->RegisterComponent();
    VisualParts.Add(Part);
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
    TorsoPart = nullptr;

    FLinearColor Shirt(0.08f, 0.12f, 0.19f);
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

    TorsoPart = AddVisualPart(TEXT("Torso"), FVector(0, 0, 112), FVector(56, 34, 72), Shirt);
    AddVisualPart(TEXT("Pelvis"), FVector(0, 0, 72), FVector(48, 32, 24), Pants);
    AddVisualPart(TEXT("Neck"), FVector(0, 0, 154), FVector(17, 17, 17), Skin, true);
    AddVisualPart(TEXT("Head"), FVector(0, 0, 177), FVector(34, 32, 39), Skin, true);
    AddVisualPart(TEXT("Hair"), FVector(0, 0, 195), FVector(35, 33, 15), Hair, true);

    if (Role == EHeistRole::Michael)
    {
        AddVisualPart(TEXT("SuitLapelL"), FVector(-13, 18, 137), FVector(18, 5, 37), FLinearColor(0.12f, 0.17f, 0.25f));
        AddVisualPart(TEXT("SuitLapelR"), FVector(13, 18, 137), FVector(18, 5, 37), FLinearColor(0.12f, 0.17f, 0.25f));
        AddVisualPart(TEXT("ShirtFront"), FVector(0, 18, 127), FVector(22, 5, 47), FLinearColor(0.82f, 0.82f, 0.77f));
        AddVisualPart(TEXT("Tie"), FVector(0, 21, 125), FVector(6, 4, 36), FLinearColor(0.11f, 0.12f, 0.15f));
    }
    else if (Role == EHeistRole::Trevor)
    {
        AddVisualPart(TEXT("TempleHairL"), FVector(-15, 0, 190), FVector(9, 28, 17), Hair);
        AddVisualPart(TEXT("TempleHairR"), FVector(15, 0, 190), FVector(9, 28, 17), Hair);
        AddVisualPart(TEXT("Beard"), FVector(0, 16, 158), FVector(24, 11, 12), FLinearColor(0.23f, 0.16f, 0.12f));
        AddVisualPart(TEXT("TattooL"), FVector(-28, 17, 105), FVector(5, 4, 30), FLinearColor(0.25f, 0.20f, 0.17f));
        AddVisualPart(TEXT("TattooR"), FVector(28, 17, 105), FVector(5, 4, 30), FLinearColor(0.25f, 0.20f, 0.17f));
    }
    else if (Role == EHeistRole::Brad)
    {
        AddVisualPart(TEXT("Vest"), FVector(0, 19, 113), FVector(42, 7, 52), FLinearColor(0.12f, 0.13f, 0.15f));
        AddVisualPart(TEXT("ShoulderPadL"), FVector(-29, 0, 143), FVector(18, 37, 17), FLinearColor(0.20f, 0.12f, 0.13f));
        AddVisualPart(TEXT("ShoulderPadR"), FVector(29, 0, 143), FVector(18, 37, 17), FLinearColor(0.20f, 0.12f, 0.13f));
    }

    for (int32 Side : {-1, 1})
    {
        UStaticMeshComponent* UpperArm = AddVisualPart(
            Side < 0 ? TEXT("UpperArmL") : TEXT("UpperArmR"),
            FVector(Side * 39, 0, 132), FVector(19, 22, 42), Shirt);
        UStaticMeshComponent* Forearm = AddVisualPart(
            Side < 0 ? TEXT("ForearmL") : TEXT("ForearmR"),
            FVector(Side * 43, 3, 99), FVector(16, 18, 34), Shirt);
        ArmParts.Add(UpperArm);
        ArmParts.Add(Forearm);

        AddVisualPart(Side < 0 ? TEXT("HandL") : TEXT("HandR"),
            FVector(Side * 43, 7, 80), FVector(15, 15, 15), Skin, true);
        AddVisualPart(Side < 0 ? TEXT("ThighL") : TEXT("ThighR"),
            FVector(Side * 15, 0, 52), FVector(23, 27, 44), Pants);
        AddVisualPart(Side < 0 ? TEXT("ShinL") : TEXT("ShinR"),
            FVector(Side * 15, 2, 20), FVector(19, 23, 31), Pants);
        AddVisualPart(Side < 0 ? TEXT("BootL") : TEXT("BootR"),
            FVector(Side * 15, 13, 7), FVector(24, 39, 13), FLinearColor(0.025f, 0.025f, 0.03f));
    }

    if (Role == EHeistRole::SecurityGuard)
    {
        AddVisualPart(TEXT("GuardCap"), FVector(0, 0, 205), FVector(39, 34, 9), FLinearColor(0.04f, 0.07f, 0.12f));
        AddVisualPart(TEXT("Badge"), FVector(12, 19, 136), FVector(9, 4, 12), FLinearColor(0.78f, 0.66f, 0.30f));
    }
}

void AHeistCharacter::SetPose(EHeistPose NewPose)
{
    Pose = NewPose;
    ApplyPose();
}

void AHeistCharacter::ApplyPose()
{
    for (UStaticMeshComponent* Arm : ArmParts)
    {
        if (Arm) Arm->SetRelativeRotation(FRotator::ZeroRotator);
    }
    if (ArmParts.Num() < 4) return;

    switch (Pose)
    {
        case EHeistPose::Threatening:
        case EHeistPose::Aiming:
            ArmParts[0]->SetRelativeRotation(FRotator(-48.0f, 0.0f, -24.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(-38.0f, 0.0f, -12.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(-48.0f, 0.0f, 24.0f));
            ArmParts[3]->SetRelativeRotation(FRotator(-38.0f, 0.0f, 12.0f));
            break;
        case EHeistPose::HandsUp:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, -145.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(0.0f, 0.0f, -145.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, 145.0f));
            ArmParts[3]->SetRelativeRotation(FRotator(0.0f, 0.0f, 145.0f));
            break;
        case EHeistPose::Knocking:
        case EHeistPose::Striking:
            ArmParts[0]->SetRelativeRotation(FRotator(-55.0f, 0.0f, -25.0f));
            ArmParts[1]->SetRelativeRotation(FRotator(-25.0f, 0.0f, -10.0f));
            break;
        case EHeistPose::Calming:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, -100.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, 100.0f));
            break;
        case EHeistPose::Binding:
            ArmParts[0]->SetRelativeRotation(FRotator(0.0f, 0.0f, 135.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(0.0f, 0.0f, -135.0f));
            break;
        case EHeistPose::Grappled:
            ArmParts[0]->SetRelativeRotation(FRotator(-30.0f, 0.0f, -55.0f));
            ArmParts[2]->SetRelativeRotation(FRotator(-30.0f, 0.0f, 55.0f));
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
    if (ABadThefAutoGameMode* GM = GetWorld() ? Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
        if (ABankPrologueDirector* Director = GM->GetDirector()) Director->HandleFire(this);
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
    PlayerInputComponent->BindAction(TEXT("SwitchHero"), IE_Pressed, this, &AHeistCharacter::SwitchHero);
}
