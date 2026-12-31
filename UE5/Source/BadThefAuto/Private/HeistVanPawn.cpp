#include "HeistVanPawn.h"

#include "HeistGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AHeistVanPawn::AHeistVanPawn()
{
    PrimaryActorTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    if (CubeAsset.Succeeded()) CubeMesh = CubeAsset.Object;
    if (CylinderAsset.Succeeded()) CylinderMesh = CylinderAsset.Object;
    if (ShapeMaterial.Succeeded()) BaseShapeMaterial = ShapeMaterial.Object;

    CollisionBody = CreateDefaultSubobject<UBoxComponent>(TEXT("VehicleCollisionBody"));
    SetRootComponent(CollisionBody);
    CollisionBody->SetBoxExtent(FVector(240.0f, 110.0f, 62.5f));
    CollisionBody->SetCollisionProfileName(TEXT("BlockAll"));
    CollisionBody->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CollisionBody->SetSimulatePhysics(false);
    CollisionBody->SetEnableGravity(false);

    VehicleBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VehicleBodyMesh"));
    VehicleBody->SetupAttachment(RootComponent);
    VehicleBody->SetStaticMesh(CubeMesh);
    VehicleBody->SetRelativeScale3D(FVector(4.8f, 2.2f, 1.25f));
    VehicleBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (BaseShapeMaterial)
    {
        UMaterialInstanceDynamic* BodyMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        if (BodyMaterial)
        {
            BodyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.78f, 0.80f, 0.78f));
            VehicleBody->SetMaterial(0, BodyMaterial);
        }
    }

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("VehicleCameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
    CameraBoom->TargetArmLength = 760.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 90.0f, 115.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 5.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("VehicleFollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    // Vehicle is deliberately arcade-style and swept against collision geometry.
    AddVehiclePart(TEXT("VanCabin"), FVector(100.0f, 0.0f, 76.0f),
        FVector(225.0f, 205.0f, 88.0f), FLinearColor(0.18f, 0.26f, 0.29f));
    AddVehiclePart(TEXT("Windshield"), FVector(212.0f, 0.0f, 108.0f),
        FVector(8.0f, 180.0f, 55.0f), FLinearColor(0.12f, 0.25f, 0.29f));
    AddVehiclePart(TEXT("RearWindow"), FVector(-180.0f, 0.0f, 112.0f),
        FVector(6.0f, 165.0f, 48.0f), FLinearColor(0.12f, 0.25f, 0.29f));

    for (int32 Side : {-1, 1})
    {
        AddVehiclePart(Side < 0 ? TEXT("FrontWheelL") : TEXT("FrontWheelR"),
            FVector(150.0f, Side * 112.0f, -55.0f), FVector(72.0f, 38.0f, 72.0f),
            FLinearColor(0.025f, 0.027f, 0.03f), true, FRotator(90.0f, 0.0f, 0.0f));
        AddVehiclePart(Side < 0 ? TEXT("RearWheelL") : TEXT("RearWheelR"),
            FVector(-150.0f, Side * 112.0f, -55.0f), FVector(72.0f, 38.0f, 72.0f),
            FLinearColor(0.025f, 0.027f, 0.03f), true, FRotator(90.0f, 0.0f, 0.0f));
        AddVehiclePart(Side < 0 ? TEXT("HeadlightL") : TEXT("HeadlightR"),
            FVector(238.0f, Side * 72.0f, 4.0f), FVector(12.0f, 42.0f, 22.0f),
            FLinearColor(0.92f, 0.82f, 0.58f));
        AddVehiclePart(Side < 0 ? TEXT("TailLightL") : TEXT("TailLightR"),
            FVector(-238.0f, Side * 72.0f, 8.0f), FVector(10.0f, 36.0f, 24.0f),
            FLinearColor(0.55f, 0.055f, 0.035f));
    }

    AddVehiclePart(TEXT("FrontBumper"), FVector(246.0f, 0.0f, -20.0f),
        FVector(18.0f, 225.0f, 22.0f), FLinearColor(0.15f, 0.17f, 0.18f));
    AddVehiclePart(TEXT("RearBumper"), FVector(-246.0f, 0.0f, -20.0f),
        FVector(18.0f, 225.0f, 22.0f), FLinearColor(0.15f, 0.17f, 0.18f));
}

void AHeistVanPawn::BeginPlay()
{
    Super::BeginPlay();
}

UStaticMeshComponent* AHeistVanPawn::AddVehiclePart(
    const TCHAR* Name,
    const FVector& Location,
    const FVector& Dimensions,
    const FLinearColor& Color,
    bool bCylinder,
    const FRotator& Rotation)
{
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, FName(Name));
    Part->SetupAttachment(RootComponent);
    Part->SetStaticMesh(bCylinder ? CylinderMesh : CubeMesh);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeRotation(Rotation);
    Part->SetRelativeScale3D(Dimensions / 100.0f);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);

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
    VehicleParts.Add(Part);
    return Part;
}

void AHeistVanPawn::SetCompactCarStyle()
{
    if (bCompactCarStyle) return;
    bCompactCarStyle = true;
    if (CollisionBody) CollisionBody->SetBoxExtent(FVector(195.0f, 96.0f, 52.0f));

    for (UStaticMeshComponent* Part : VehicleParts)
    {
        if (Part) Part->SetVisibility(false, true);
    }

    if (VehicleBody)
    {
        VehicleBody->SetRelativeLocation(FVector(0.0f, 0.0f, 34.0f));
        VehicleBody->SetRelativeScale3D(FVector(3.8f, 1.86f, 0.68f));
        UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        if (Paint)
        {
            Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.055f, 0.16f, 0.31f));
            VehicleBody->SetMaterial(0, Paint);
        }
    }

    AddVehiclePart(TEXT("CoupeHood"), FVector(125.0f, 0.0f, 56.0f), FVector(125.0f, 176.0f, 22.0f), FLinearColor(0.055f, 0.16f, 0.31f));
    AddVehiclePart(TEXT("CoupeCabin"), FVector(-12.0f, 0.0f, 92.0f), FVector(190.0f, 150.0f, 70.0f), FLinearColor(0.075f, 0.19f, 0.34f));
    AddVehiclePart(TEXT("CoupeWindshield"), FVector(62.0f, 0.0f, 112.0f), FVector(8.0f, 138.0f, 48.0f), FLinearColor(0.12f, 0.27f, 0.34f));
    AddVehiclePart(TEXT("CoupeRearGlass"), FVector(-102.0f, 0.0f, 112.0f), FVector(8.0f, 132.0f, 43.0f), FLinearColor(0.12f, 0.27f, 0.34f));
    AddVehiclePart(TEXT("CoupeRoof"), FVector(-12.0f, 0.0f, 131.0f), FVector(118.0f, 128.0f, 12.0f), FLinearColor(0.045f, 0.13f, 0.25f));

    for (int32 Side : {-1, 1})
    {
        for (int32 Axle : {-1, 1})
        {
            AddVehiclePart(Axle > 0
                    ? (Side < 0 ? TEXT("CoupeFrontWheelL") : TEXT("CoupeFrontWheelR"))
                    : (Side < 0 ? TEXT("CoupeRearWheelL") : TEXT("CoupeRearWheelR")),
                FVector(Axle * 125.0f, Side * 96.0f, -12.0f), FVector(66.0f, 34.0f, 66.0f),
                FLinearColor(0.018f, 0.02f, 0.025f), true, FRotator(90.0f, 0.0f, 0.0f));
        }
        AddVehiclePart(Side < 0 ? TEXT("CoupeHeadlampL") : TEXT("CoupeHeadlampR"),
            FVector(188.0f, Side * 57.0f, 46.0f), FVector(9.0f, 42.0f, 18.0f), FLinearColor(0.92f, 0.84f, 0.62f));
        AddVehiclePart(Side < 0 ? TEXT("CoupeTailLampL") : TEXT("CoupeTailLampR"),
            FVector(-188.0f, Side * 57.0f, 46.0f), FVector(9.0f, 42.0f, 18.0f), FLinearColor(0.62f, 0.045f, 0.035f));
    }
    AddVehiclePart(TEXT("CoupeFrontBumper"), FVector(198.0f, 0.0f, 20.0f), FVector(14.0f, 190.0f, 20.0f), FLinearColor(0.12f, 0.13f, 0.15f));
    AddVehiclePart(TEXT("CoupeRearBumper"), FVector(-198.0f, 0.0f, 20.0f), FVector(14.0f, 190.0f, 20.0f), FLinearColor(0.12f, 0.13f, 0.15f));
}

void AHeistVanPawn::Tick(float DeltaSeconds)
{
    // Clamp frame spikes so touch input cannot move the van through collision geometry.
    const float SafeDelta = FMath::Clamp(DeltaSeconds, 0.0f, 0.05f);
    Super::Tick(SafeDelta);

    // Keep reverse controllable on touch screens; boost only affects forward travel.
    const float ForwardMaxSpeed = bBoost ? 2450.0f : 1760.0f;
    const float ReverseMaxSpeed = 820.0f;
    const float DesiredSpeed = bBrake
        ? 0.0f
        : (ThrottleInput >= 0.0f
            ? ThrottleInput * ForwardMaxSpeed
            : ThrottleInput * ReverseMaxSpeed);
    const bool bChangingDirection = !FMath::IsNearlyZero(SpeedCmPerSecond) &&
        !FMath::IsNearlyZero(DesiredSpeed) &&
        FMath::Sign(SpeedCmPerSecond) != FMath::Sign(DesiredSpeed);
    const float InterpSpeed = bBrake ? 6.5f
        : (bChangingDirection ? 4.5f
            : (FMath::IsNearlyZero(ThrottleInput) ? 1.45f : 2.6f));

    SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, DesiredSpeed, SafeDelta, InterpSpeed);

    const float SpeedLimit = SpeedCmPerSecond < 0.0f ? ReverseMaxSpeed : ForwardMaxSpeed;
    const float SpeedRatio = FMath::Clamp(FMath::Abs(SpeedCmPerSecond) / SpeedLimit, 0.16f, 1.0f);
    if (!FMath::IsNearlyZero(SteeringInput) && !FMath::IsNearlyZero(SpeedCmPerSecond))
    {
        const float Direction = FMath::Sign(SpeedCmPerSecond);
        const float SteeringRate = FMath::Lerp(28.0f, 92.0f, SpeedRatio);
        AddActorLocalRotation(FRotator(0.0f, SteeringInput * SteeringRate * Direction * SafeDelta, 0.0f));
    }

    if (!FMath::IsNearlyZero(SpeedCmPerSecond))
    {
        FHitResult Hit;
        AddActorWorldOffset(GetActorForwardVector() * SpeedCmPerSecond * SafeDelta, true, &Hit);
        if (Hit.IsValidBlockingHit())
        {
            SpeedCmPerSecond = 0.0f;
        }
    }
}
void AHeistVanPawn::MoveThrottle(float Value)
{
    ThrottleInput = FMath::Clamp(Value, -1.0f, 1.0f);
}

void AHeistVanPawn::Steer(float Value)
{
    SteeringInput = FMath::Clamp(Value, -1.0f, 1.0f);
}

void AHeistVanPawn::TurnCamera(float Value)
{
    AddControllerYawInput(Value);
}

void AHeistVanPawn::LookCamera(float Value)
{
    AddControllerPitchInput(Value);
}

void AHeistVanPawn::StartBrake() { bBrake = true; }
void AHeistVanPawn::StopBrake() { bBrake = false; }
void AHeistVanPawn::StartBoost() { bBoost = true; }
void AHeistVanPawn::StopBoost() { bBoost = false; }

void AHeistVanPawn::Interact()
{
    if (ABadThefAutoGameMode* GM = GetWorld() ? Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
    {
        GM->ExitVan();
    }
}

void AHeistVanPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AHeistVanPawn::MoveThrottle);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AHeistVanPawn::Steer);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AHeistVanPawn::TurnCamera);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AHeistVanPawn::LookCamera);

    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AHeistVanPawn::Interact);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AHeistVanPawn::StartBoost);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AHeistVanPawn::StopBoost);
    PlayerInputComponent->BindAction(TEXT("Brake"), IE_Pressed, this, &AHeistVanPawn::StartBrake);
    PlayerInputComponent->BindAction(TEXT("Brake"), IE_Released, this, &AHeistVanPawn::StopBrake);
}
