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
    if (RedBeacon) RedBeacon->SetVisibility(bActive, true);
    if (BlueBeacon) BlueBeacon->SetVisibility(bActive, true);
}

void AHeistPoliceCar::Deactivate()
{
    bActive = false;
    TargetVan = nullptr;
    SetActorTickEnabled(false);
    SetActorHiddenInGame(true);
}

void AHeistPoliceCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bActive || !TargetVan) return;

    SirenPhase += DeltaSeconds * 11.0f;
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

    const FVector DesiredLocation = TargetVan->GetActorLocation()
        - TargetVan->GetActorForwardVector() * 820.0f
        + TargetVan->GetActorRightVector() * 120.0f;
    FVector ToTarget = DesiredLocation - GetActorLocation();
    ToTarget.Z = 0.0f;
    const float Distance = ToTarget.Size();
    if (Distance < 8.0f) return;

    const FVector Direction = ToTarget / Distance;
    const FRotator DesiredRotation = Direction.Rotation();
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaSeconds, 2.8f));

    const float Step = FMath::Min(Distance, 1420.0f * DeltaSeconds);
    FHitResult Hit;
    AddActorWorldOffset(Direction * Step, true, &Hit);
    if (Hit.IsValidBlockingHit())
    {
        // Collision is retained; the pursuer re-approaches on the next tick.
        SetActorLocation(GetActorLocation() + GetActorForwardVector() * 4.0f);
    }
}
