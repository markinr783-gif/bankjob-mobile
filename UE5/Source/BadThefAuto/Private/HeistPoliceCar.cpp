#include "HeistPoliceCar.h"

#include "HeistVanPawn.h"

#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AHeistPoliceCar::AHeistPoliceCar()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorTickEnabled(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (CubeAsset.Succeeded()) CubeMesh = CubeAsset.Object;
    if (ShapeMaterial.Succeeded()) BaseShapeMaterial = ShapeMaterial.Object;

    CollisionBody = CreateDefaultSubobject<UBoxComponent>(TEXT("PoliceCollisionBody"));
    SetRootComponent(CollisionBody);
    CollisionBody->SetBoxExtent(FVector(230.0f, 110.0f, 57.5f));
    CollisionBody->SetCollisionProfileName(TEXT("BlockAll"));
    CollisionBody->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CollisionBody->SetSimulatePhysics(false);
    CollisionBody->SetEnableGravity(false);

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PoliceVisualBody"));
    Body->SetupAttachment(RootComponent);
    Body->SetStaticMesh(CubeMesh);
    Body->SetRelativeScale3D(FVector(4.6f, 2.2f, 1.15f));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetPartColor(Body, FLinearColor(0.055f, 0.075f, 0.11f));

    AddPart(TEXT("PoliceHood"), FVector(160.0f, 0.0f, 16.0f),
        FVector(130.0f, 210.0f, 22.0f), FLinearColor(0.82f, 0.84f, 0.85f));
    AddPart(TEXT("PoliceRoof"), FVector(-12.0f, 0.0f, 77.0f),
        FVector(165.0f, 188.0f, 25.0f), FLinearColor(0.82f, 0.84f, 0.85f));
    AddPart(TEXT("PoliceWindshield"), FVector(115.0f, 0.0f, 90.0f),
        FVector(8.0f, 175.0f, 53.0f), FLinearColor(0.12f, 0.25f, 0.30f));
    AddPart(TEXT("PoliceTrunk"), FVector(-178.0f, 0.0f, 18.0f),
        FVector(100.0f, 205.0f, 24.0f), FLinearColor(0.83f, 0.85f, 0.86f));

    RedBeacon = AddPart(TEXT("RedSirenBeacon"), FVector(-12.0f, -44.0f, 98.0f),
        FVector(42.0f, 48.0f, 17.0f), FLinearColor(0.75f, 0.035f, 0.025f));
    BlueBeacon = AddPart(TEXT("BlueSirenBeacon"), FVector(-12.0f, 44.0f, 98.0f),
        FVector(42.0f, 48.0f, 17.0f), FLinearColor(0.025f, 0.13f, 0.78f));
    if (BaseShapeMaterial && RedBeacon && BlueBeacon)
    {
        RedBeaconMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        BlueBeaconMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        if (RedBeaconMaterial) RedBeacon->SetMaterial(0, RedBeaconMaterial);
        if (BlueBeaconMaterial) BlueBeacon->SetMaterial(0, BlueBeaconMaterial);
    }

    for (int32 Side : {-1, 1})
    {
        AddPart(Side < 0 ? TEXT("PoliceDoorL") : TEXT("PoliceDoorR"),
            FVector(-8.0f, Side * 107.0f, 22.0f),
            FVector(195.0f, 7.0f, 78.0f), FLinearColor(0.065f, 0.085f, 0.12f));
        AddPart(Side < 0 ? TEXT("PoliceFrontWheelL") : TEXT("PoliceFrontWheelR"),
            FVector(145.0f, Side * 112.0f, -55.0f), FVector(70.0f, 38.0f, 70.0f),
            FLinearColor(0.02f, 0.025f, 0.03f));
        AddPart(Side < 0 ? TEXT("PoliceRearWheelL") : TEXT("PoliceRearWheelR"),
            FVector(-145.0f, Side * 112.0f, -55.0f), FVector(70.0f, 38.0f, 70.0f),
            FLinearColor(0.02f, 0.025f, 0.03f));
    }
}

UStaticMeshComponent* AHeistPoliceCar::AddPart(
    const TCHAR* Name,
    const FVector& Location,
    const FVector& Dimensions,
    const FLinearColor& Color)
{
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, FName(Name));
    Part->SetupAttachment(RootComponent);
    Part->SetStaticMesh(CubeMesh);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Dimensions / 100.0f);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetPartColor(Part, Color);
    Part->RegisterComponent();
    return Part;
}

void AHeistPoliceCar::SetPartColor(UStaticMeshComponent* Part, const FLinearColor& Color)
{
    if (!Part || !BaseShapeMaterial) return;
    UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
    if (!DynamicMaterial) return;
    DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
    Part->SetMaterial(0, DynamicMaterial);
}

void AHeistPoliceCar::Activate(AHeistVanPawn* Target)
{
    TargetVan = Target;
    bActive = TargetVan != nullptr;
    SetActorTickEnabled(bActive);
    SetActorHiddenInGame(!bActive);
    SetActorEnableCollision(bActive);
    if (CollisionBody)
    {
        CollisionBody->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    }
    if (RedBeacon) RedBeacon->SetVisibility(bActive, true);
    if (BlueBeacon) BlueBeacon->SetVisibility(bActive, true);
}

void AHeistPoliceCar::SetPursuitOffset(float BackDistanceCm, float SideOffsetCm)
{
    PursuitBackDistanceCm = FMath::Clamp(BackDistanceCm, 350.0f, 2400.0f);
    PursuitSideOffsetCm = FMath::Clamp(SideOffsetCm, -700.0f, 700.0f);
}

void AHeistPoliceCar::Deactivate()
{
    bActive = false;
    TargetVan = nullptr;
    SetActorTickEnabled(false);
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    if (CollisionBody) CollisionBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHeistPoliceCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bActive || !TargetVan) return;

    const float SafeDelta = FMath::Clamp(DeltaSeconds, 0.0f, 0.05f);
    SirenPhase += SafeDelta * 11.0f;
    const bool bRed = FMath::Sin(SirenPhase) > 0.0f;
    if (RedBeaconMaterial)
    {
        RedBeaconMaterial->SetVectorParameterValue(TEXT("Color"),
            bRed ? FLinearColor(1.0f, 0.025f, 0.015f) : FLinearColor(0.12f, 0.015f, 0.015f));
    }
    if (BlueBeaconMaterial)
    {
        BlueBeaconMaterial->SetVectorParameterValue(TEXT("Color"),
            bRed ? FLinearColor(0.015f, 0.05f, 0.18f) : FLinearColor(0.025f, 0.22f, 1.0f));
    }

    // Predict the van's near-future position so the patrol car cuts off turns
    // instead of endlessly chasing the point where the van used to be.
    const FVector VanLocation = TargetVan->GetActorLocation();
    const float VanSpeedCmPerSecond = TargetVan->GetSpeedKmh() / 0.036f;
    const FVector VanVelocity = TargetVan->GetActorForwardVector() * VanSpeedCmPerSecond;
    const float RangeToVan = FVector::Dist2D(GetActorLocation(), VanLocation);
    const float LeadTime = FMath::Clamp(RangeToVan / 2600.0f, 0.10f, 0.42f);
    const FVector PredictedVanLocation = VanLocation + VanVelocity * LeadTime;

    const FVector DesiredLocation = PredictedVanLocation
        - TargetVan->GetActorForwardVector() * PursuitBackDistanceCm
        + TargetVan->GetActorRightVector() * PursuitSideOffsetCm;
    FVector ToTarget = DesiredLocation - GetActorLocation();
    ToTarget.Z = 0.0f;
    const float Distance = ToTarget.Size();
    if (Distance < 8.0f) return;

    const FVector Direction = ToTarget / Distance;
    const FRotator DesiredRotation = Direction.Rotation();
    const float DistanceFactor = FMath::Clamp(Distance / 3000.0f, 0.0f, 1.0f);
    const float TurnResponsiveness = FMath::Lerp(5.5f, 2.8f, DistanceFactor);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, SafeDelta, TurnResponsiveness));

    // Close the gap faster at long range, but avoid ramming the getaway van.
    const float PursuitSpeed = FMath::Lerp(980.0f, 2050.0f, DistanceFactor);
    const float Step = FMath::Min(Distance, PursuitSpeed * SafeDelta);
    FHitResult Hit;
    AddActorWorldOffset(Direction * Step, true, &Hit);
    if (Hit.IsValidBlockingHit())
    {
        // Try a swept lateral avoidance move; if both sides are blocked, back off.
        FVector SlideDirection = FVector::CrossProduct(FVector::UpVector, Hit.ImpactNormal).GetSafeNormal();
        if (SlideDirection.IsNearlyZero())
        {
            SlideDirection = GetActorRightVector();
        }

        FHitResult SideHit;
        AddActorWorldOffset(SlideDirection * 170.0f, true, &SideHit);
        if (SideHit.IsValidBlockingHit())
        {
            FHitResult BackoffHit;
            AddActorWorldOffset(-Direction * 110.0f, true, &BackoffHit);
        }
    }
}
