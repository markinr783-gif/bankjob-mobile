#include "BankPrologueDirector.h"

#include "HeistGameMode.h"
#include "HeistVanPawn.h"
#include "HeistPoliceCar.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"

ABankPrologueDirector::ABankPrologueDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorTickInterval(0.05f);
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));

    UDirectionalLightComponent* MainLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("BankMainLight"));
    MainLight->SetupAttachment(RootComponent);
    MainLight->SetIntensity(3500.0f);
    MainLight->SetRelativeRotation(FRotator(-42.0f, -28.0f, 0.0f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (CubeAsset.Succeeded()) CubeMesh = CubeAsset.Object;
    if (ShapeMaterial.Succeeded()) BaseShapeMaterial = ShapeMaterial.Object;
}

void ABankPrologueDirector::Initialize(
    AHeistCharacter* InMichael,
    AHeistCharacter* InTrevor,
    AHeistCharacter* InBrad)
{
    Michael = InMichael;
    Trevor = InTrevor;
    Brad = InBrad;

    TArray<AActor*> PropKitActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("BTA_BankPropsKit")), PropKitActors);
    bUseArtKit = PropKitActors.Num() > 0;

    TArray<AActor*> TaggedActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("BTA_VaultDoor")), TaggedActors);
    VaultVisualActor = TaggedActors.Num() > 0 ? TaggedActors[0] : nullptr;
    TaggedActors.Reset();
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("BTA_StaffDoor")), TaggedActors);
    StaffDoorVisualActor = TaggedActors.Num() > 0 ? TaggedActors[0] : nullptr;
    TaggedActors.Reset();
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("BTA_CashPile")), TaggedActors);
    CashVisualActor = TaggedActors.Num() > 0 ? TaggedActors[0] : nullptr;

    BuildBankInterior();
    SpawnBankPeople();

    if (Brad)
    {
        Brad->SetActorLocation(FVector(-760.0f, -180.0f, 87.0f));
        Brad->SetActorRotation(FRotator(0.0f, -35.0f, 0.0f));
        Brad->SetPose(EHeistPose::Threatening);
    }

    if (Hostage)
    {
        Hostage->SetActorLocation(FVector(-690.0f, -230.0f, 87.0f));
        Hostage->SetPose(EHeistPose::HandsUp);
    }

    SetBeat(
        EPrologueBeat::BradThreatensHostage,
        TEXT("ПРОЛОГ — БРЭД БЕРЁТ ЗАЛ ПОД КОНТРОЛЬ"),
        TEXT("Брэд толкает заложницу на пол. Через несколько секунд управление перейдёт к Тревору."));
    BeatTimer = 2.4f;
}

void ABankPrologueDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (ActionPoseTimer > 0.0f)
    {
        ActionPoseTimer -= DeltaSeconds;
        if (ActionPoseTimer <= 0.0f && TimedPoseCharacter)
        {
            TimedPoseCharacter->SetPose(EHeistPose::Neutral);
            TimedPoseCharacter = nullptr;
        }
    }

    if (Beat == EPrologueBeat::PoliceChase)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const float DistanceFromBank = FVector::Dist2D(Van->GetActorLocation(), FVector(0.0f, 0.0f, 0.0f));
                if (Van->GetSpeedKmh() > 35.0f && DistanceFromBank > 7600.0f)
                {
                    Van->StopVehicle();
                    FinishBradBeat();
                    GM->ExitVan();
                }
            }
        }
        return;
    }

    if (BeatTimer <= 0.0f) return;
    BeatTimer -= DeltaSeconds;
    if (BeatTimer > 0.0f) return;

    switch (Beat)
    {
        case EPrologueBeat::BradThreatensHostage:
            if (Hostage) Hostage->SetDowned(true);
            SetBeat(
                EPrologueBeat::TrevorKnocks,
                TEXT("ТРЕВОР — СТУЧИ В СЛУЖЕБНУЮ ДВЕРЬ"),
                TEXT("Подойди к служебной двери за стойкой и нажми E."));
            SwitchTo(EHeistRole::Trevor);
            break;

        case EPrologueBeat::MichaelCalmsWorkers:
            OpenStaffDoor();
            SetBeat(
                EPrologueBeat::TrevorStrikesGuard,
                TEXT("ТРЕВОР — ОСТАНОВИ ОХРАННИКА"),
                TEXT("Охранник вышел из служебной комнаты. Подойди к нему и нажми E."));
            SwitchTo(EHeistRole::Trevor);
            break;

        case EPrologueBeat::BradAtRearExit:
            BlowRearExit();
            SetBeat(
                EPrologueBeat::EscapeToVan,
                TEXT("ЧЁРНЫЙ ВЫХОД ОТКРЫТ — К ФУРГОНУ"),
                TEXT("Выходи из банка и найди фургон снаружи."));
            break;

        case EPrologueBeat::PoliceChase:
            FinishBradBeat();
            break;

        default:
            break;
    }
}

void ABankPrologueDirector::HandleInteract(AHeistCharacter* InteractingCharacter)
{
    if (!InteractingCharacter) return;

    const EHeistRole Role = InteractingCharacter->GetRole();
    const FVector StaffDoorTarget(520.0f, 1600.0f, 100.0f);
    const FVector VaultTarget(-720.0f, 1450.0f, 100.0f);
    const FVector CashTarget(-720.0f, 1630.0f, 100.0f);
    const FVector RearExitTarget(1250.0f, 0.0f, 100.0f);
    const FVector VanTarget(2500.0f, 0.0f, 87.0f);

    switch (Beat)
    {
        case EPrologueBeat::TrevorKnocks:
            if (Role == EHeistRole::Trevor && IsNear(InteractingCharacter, StaffDoorTarget, 390.0f))
            {
                Trevor->SetPose(EHeistPose::Knocking);
                TimedPoseCharacter = Trevor;
                ActionPoseTimer = 0.9f;
                SetBeat(
                    EPrologueBeat::MichaelCalmsWorkers,
                    TEXT("МАЙКЛ — УСПОКОЙ РАБОТНИКОВ БАНКА"),
                    TEXT("Переключись на Майкла и нажми E. Он постарается успокоить сотрудников."));
                SwitchTo(EHeistRole::Michael);
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Подойди ближе к служебной двери справа."));
            }
            break;

        case EPrologueBeat::MichaelCalmsWorkers:
            if (Role == EHeistRole::Michael)
            {
                Michael->SetPose(EHeistPose::Calming);
                TimedPoseCharacter = Michael;
                ActionPoseTimer = 1.5f;
                for (AHeistCharacter* Worker : BankWorkers)
                {
                    if (Worker) Worker->SetPose(EHeistPose::HandsUp);
                }
                SetBeat(
                    EPrologueBeat::MichaelCalmsWorkers,
                    TEXT("МАЙКЛ УСПОКАИВАЕТ РАБОТНИКОВ"),
                    TEXT("Майкл говорит сотрудникам сохранять спокойствие. Охранник скоро откроет дверь."));
                BeatTimer = 1.7f;
            }
            break;

        case EPrologueBeat::TrevorStrikesGuard:
            if (Role == EHeistRole::Trevor && MainGuard &&
                IsNear(InteractingCharacter, MainGuard->GetActorLocation(), 320.0f))
            {
                Trevor->SetPose(EHeistPose::Striking);
                TimedPoseCharacter = Trevor;
                ActionPoseTimer = 0.85f;
                KnockDownGuard();
                SetBeat(
                    EPrologueBeat::MichaelBindsGuard,
                    TEXT("МАЙКЛ — СВЯЖИ ОХРАННИКА"),
                    TEXT("Охранник упал. Переключись на Майкла, подойди к нему и нажми E."));
                SwitchTo(EHeistRole::Michael);
            }
            break;

        case EPrologueBeat::MichaelBindsGuard:
            if (Role == EHeistRole::Michael && MainGuard &&
                IsNear(InteractingCharacter, MainGuard->GetActorLocation(), 340.0f))
            {
                Michael->SetPose(EHeistPose::Binding);
                TimedPoseCharacter = Michael;
                ActionPoseTimer = 1.45f;
                MainGuard->SetBound(true);
                SetBeat(
                    EPrologueBeat::MichaelControlsLobby,
                    TEXT("МАЙКЛ ДЕРЖИТ РАБОТНИКОВ ПОД КОНТРОЛЕМ"),
                    TEXT("Нажми E ещё раз, чтобы перейти к двери хранилища."));
            }
            break;

        case EPrologueBeat::MichaelControlsLobby:
            if (Role == EHeistRole::Michael)
            {
                Michael->SetPose(EHeistPose::Aiming);
                SetBeat(
                    EPrologueBeat::VaultDoor,
                    TEXT("ОТКРОЙ ДВЕРЬ ХРАНИЛИЩА"),
                    TEXT("Подойди к большой круглой двери и нажми E."));
            }
            break;

        case EPrologueBeat::VaultDoor:
            if (IsNear(InteractingCharacter, VaultTarget, 440.0f))
            {
                OpenVault();
                SetBeat(
                    EPrologueBeat::CollectCash,
                    TEXT("ЗАБЕРИ ДЕНЬГИ ИЗ ХРАНИЛИЩА"),
                    TEXT("Подойди к пачкам денег внутри открытого хранилища и нажми E."));
            }
            break;

        case EPrologueBeat::CollectCash:
            if (IsNear(InteractingCharacter, CashTarget, 420.0f))
            {
                if (CashPile) CashPile->SetVisibility(false, true);
                if (CashVisualActor) CashVisualActor->SetActorHiddenInGame(true);
                if (Michael)
                {
                    Michael->SetGrappled(true);
                    Michael->SetMaskVisible(false);
                }
                if (MainGuard)
                {
                    MainGuard->SetDowned(false);
                    MainGuard->SetActorLocation(FVector(-390.0f, 1560.0f, 87.0f));
                    MainGuard->SetGrappled(true);
                }
                SetBeat(
                    EPrologueBeat::TrevorRescuesMichael,
                    TEXT("ТРЕВОР — ОСВОБОДИ МАЙКЛА"),
                    TEXT("Охранник схватил Майкла и сорвал маску. Управление у Тревора: нажми F."));
                SwitchTo(EHeistRole::Trevor);
            }
            break;

        case EPrologueBeat::BradAtRearExit:
            if (IsNear(InteractingCharacter, RearExitTarget, 420.0f))
            {
                if (Brad) Brad->SetPose(EHeistPose::Planting);
                if (ChargeProp) ChargeProp->SetVisibility(true, true);
                SetBeat(
                    EPrologueBeat::BradAtRearExit,
                    TEXT("БРЭД У ЧЁРНОГО ВЫХОДА"),
                    TEXT("Команда отошла от двери. Взрыв произойдёт автоматически."));
                BeatTimer = 3.5f;
            }
            break;

        case EPrologueBeat::EscapeToVan:
            if (IsNear(InteractingCharacter, VanTarget, 620.0f))
            {
                if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
                {
                    GM->EnterVan(InteractingCharacter);
                    if (GM->GetVan())
                    {
                        if (!PoliceCar)
                        {
                            PoliceCar = GetWorld()->SpawnActor<AHeistPoliceCar>(
                                AHeistPoliceCar::StaticClass(),
                                FVector(480.0f, -120.0f, 87.0f),
                                FRotator::ZeroRotator);
                        }
                        if (PoliceCar) PoliceCar->Activate(GM->GetVan());
                    }
                    SetBeat(
                        EPrologueBeat::PoliceChase,
                        TEXT("ПОГОНЯ — УХОДИ ОТ ПОЛИЦИИ"),
                        TEXT("Левый джойстик — газ и поворот. Нажми «ТОРМОЗ», чтобы замедлиться. Уезжай по дороге."));
                }
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Фургон ждёт на парковке справа от чёрного выхода."));
            }
            break;

        default:
            break;
    }
}

void ABankPrologueDirector::HandleFire(AHeistCharacter* FiringCharacter)
{
    if (Beat != EPrologueBeat::TrevorRescuesMichael ||
        !FiringCharacter || FiringCharacter->GetRole() != EHeistRole::Trevor)
    {
        return;
    }

    if (MainGuard)
    {
        MainGuard->SetDowned(true);
        MainGuard->SetActorLocation(FVector(-520.0f, 1540.0f, 87.0f));
    }

    if (Michael) Michael->SetGrappled(false);

    SetBeat(
        EPrologueBeat::BradAtRearExit,
        TEXT("БРЭД — К ЧЁРНОМУ ВЫХОДУ"),
        TEXT("Тревор освободил Майкла. Идите к чёрной двери, где ждёт Брэд."));
    if (Brad)
    {
        Brad->SetActorLocation(FVector(1250.0f, 0.0f, 87.0f));
        Brad->SetPose(EHeistPose::Threatening);
    }
    SwitchTo(EHeistRole::Michael);
}

void ABankPrologueDirector::BuildBankInterior()
{
    AddBox(TEXT("MarbleFloor"), FVector(0, 0, -55), FVector(2800, 3800, 100), FLinearColor(0.55f, 0.53f, 0.49f));
    AddBox(TEXT("RearExitApron"), FVector(5600, 0, -55), FVector(9000, 2400, 100), FLinearColor(0.12f, 0.14f, 0.15f));
    AddBox(TEXT("RearExitRoadStripe"), FVector(5600, 0, -2), FVector(9000, 22, 4), FLinearColor(0.77f, 0.68f, 0.38f), false);
    for (int32 X = 1900; X <= 7100; X += 900)
    {
        AddBox(TEXT("ParkingDivider"), FVector(X, 760, -2), FVector(360, 12, 4), FLinearColor(0.78f, 0.78f, 0.72f), false);
    }
    AddBox(TEXT("LeftWall"), FVector(-1400, 0, 300), FVector(80, 3600, 600), FLinearColor(0.31f, 0.32f, 0.33f));
    // Split the east wall around the rear exit.
    AddBox(TEXT("RightWallFront"), FVector(1400, -1025, 300), FVector(80, 1550, 600), FLinearColor(0.31f, 0.32f, 0.33f));
    AddBox(TEXT("RightWallRear"), FVector(1400, 1025, 300), FVector(80, 1550, 600), FLinearColor(0.31f, 0.32f, 0.33f));
    // Rear wall contains separate real openings for the vault and the staff door.
    AddBox(TEXT("BackWallVaultLeft"), FVector(-1190, 1800, 300), FVector(420, 80, 600), FLinearColor(0.28f, 0.29f, 0.30f));
    AddBox(TEXT("BackWallCenter"), FVector(-30, 1800, 300), FVector(860, 80, 600), FLinearColor(0.28f, 0.29f, 0.30f));
    AddBox(TEXT("BackWallRight"), FVector(1030, 1800, 300), FVector(740, 80, 600), FLinearColor(0.28f, 0.29f, 0.30f));
    AddBox(TEXT("FrontWallLeft"), FVector(-1000, -1800, 300), FVector(800, 80, 600), FLinearColor(0.28f, 0.29f, 0.30f));
    AddBox(TEXT("FrontWallRight"), FVector(1000, -1800, 300), FVector(800, 80, 600), FLinearColor(0.28f, 0.29f, 0.30f));

    AddBox(TEXT("BrandWall"), FVector(0, 1740, 410), FVector(1400, 24, 270), FLinearColor(0.19f, 0.20f, 0.22f), false);
    UStaticMeshComponent* TellerCounterLeft = AddBox(TEXT("TellerCounterL"), FVector(-690, 650, 105), FVector(650, 150, 210), FLinearColor(0.25f, 0.18f, 0.13f));
    UStaticMeshComponent* TellerCounterRight = AddBox(TEXT("TellerCounterR"), FVector(250, 650, 105), FVector(720, 150, 210), FLinearColor(0.27f, 0.19f, 0.14f));
    UStaticMeshComponent* TellerTopLeft = AddBox(TEXT("TellerMarbleTopL"), FVector(-690, 650, 218), FVector(680, 170, 22), FLinearColor(0.72f, 0.69f, 0.61f), false);
    UStaticMeshComponent* TellerTopRight = AddBox(TEXT("TellerMarbleTopR"), FVector(250, 650, 218), FVector(750, 170, 22), FLinearColor(0.72f, 0.69f, 0.61f), false);
    if (bUseArtKit)
    {
        TellerCounterLeft->SetVisibility(false, true);
        TellerCounterRight->SetVisibility(false, true);
        TellerTopLeft->SetVisibility(false, true);
        TellerTopRight->SetVisibility(false, true);
    }

    for (int32 X : {-980, -520, -60, 400})
    {
        UStaticMeshComponent* Glass = AddBox(TEXT("TellerGlass"), FVector(X, 650, 365), FVector(8, 156, 270), FLinearColor(0.35f, 0.62f, 0.70f), false);
        UStaticMeshComponent* Monitor = AddBox(TEXT("TellerMonitor"), FVector(X, 520, 265), FVector(88, 18, 65), FLinearColor(0.08f, 0.15f, 0.20f), false);
        if (bUseArtKit)
        {
            Glass->SetVisibility(false, true);
            Monitor->SetVisibility(false, true);
        }
    }

    for (int32 X : {-1080, 1080})
    {
        UStaticMeshComponent* ATMBody = AddBox(TEXT("ATMBody"), FVector(X, -720, 120), FVector(115, 80, 240), FLinearColor(0.08f, 0.12f, 0.15f));
        UStaticMeshComponent* ATMDisplay = AddBox(TEXT("ATMDisplay"), FVector(X, -765, 170), FVector(80, 8, 58), FLinearColor(0.21f, 0.55f, 0.63f), false);
        if (bUseArtKit)
        {
            ATMBody->SetVisibility(false, true);
            ATMDisplay->SetVisibility(false, true);
        }
    }

    for (int32 X : {-1000, 1000})
    {
        UStaticMeshComponent* BenchSeat = AddBox(TEXT("WaitingBenchSeat"), FVector(X, -250, 50), FVector(390, 125, 70), FLinearColor(0.12f, 0.15f, 0.18f));
        UStaticMeshComponent* BenchBack = AddBox(TEXT("WaitingBenchBack"), FVector(X, -315, 145), FVector(390, 35, 180), FLinearColor(0.09f, 0.12f, 0.15f));
        if (bUseArtKit)
        {
            BenchSeat->SetVisibility(false, true);
            BenchBack->SetVisibility(false, true);
        }
    }

    for (int32 X : {-1180, 1180})
    {
        AddBox(TEXT("LobbyColumn"), FVector(X, 500, 290), FVector(125, 125, 580), FLinearColor(0.65f, 0.62f, 0.55f));
    }

    for (int32 Y : {-1200, -400, 400, 1200})
    {
        UStaticMeshComponent* LightFixture = AddBox(TEXT("CeilingLight"), FVector(0, Y, 585), FVector(650, 280, 20), FLinearColor(0.95f, 0.86f, 0.66f), false);
        if (bUseArtKit) LightFixture->SetVisibility(false, true);
        UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
        Light->SetupAttachment(RootComponent);
        Light->SetRelativeLocation(FVector(0, Y, 520));
        Light->SetIntensity(2600.0f);
        Light->SetAttenuationRadius(1250.0f);
        Light->SetLightColor(FLinearColor(1.0f, 0.88f, 0.70f));
        Light->RegisterComponent();
    }

    StaffDoor = AddBox(TEXT("StaffDoor"), FVector(520, 1760, 150), FVector(280, 38, 300), FLinearColor(0.11f, 0.17f, 0.20f));
    VaultDoor = AddBox(TEXT("VaultDoor"), FVector(-720, 1550, 235), FVector(420, 50, 470), FLinearColor(0.34f, 0.38f, 0.42f));
    if (bUseArtKit)
    {
        StaffDoor->SetVisibility(false, true);
        VaultDoor->SetVisibility(false, true);
    }
    AddBox(TEXT("VaultFrame"), FVector(-720, 1585, 235), FVector(520, 32, 560), FLinearColor(0.18f, 0.20f, 0.22f), false);

    UStaticMeshComponent* VaultShelf = AddBox(TEXT("VaultShelf"), FVector(-720, 1660, 120), FVector(640, 110, 30), FLinearColor(0.27f, 0.22f, 0.16f));
    CashPile = AddBox(TEXT("CashBundles"), FVector(-720, 1630, 175), FVector(420, 70, 95), FLinearColor(0.23f, 0.45f, 0.27f), false);
    if (bUseArtKit)
    {
        VaultShelf->SetVisibility(false, true);
        CashPile->SetVisibility(false, true);
    }

    RearExitDoor = AddBox(TEXT("BlackExitDoor"), FVector(1360, 0, 150), FVector(45, 500, 300), FLinearColor(0.025f, 0.035f, 0.045f));
    ChargeProp = AddBox(TEXT("BradChargeProp"), FVector(1305, -12, 72), FVector(28, 38, 22), FLinearColor(0.68f, 0.12f, 0.08f), false);
    if (ChargeProp) ChargeProp->SetVisibility(false, true);
    // The getaway van is spawned as AHeistVanPawn by the game mode.
}

void ABankPrologueDirector::SpawnBankPeople()
{
    MainGuard = SpawnPerson(EHeistRole::SecurityGuard, FVector(520, 1940, 87));
    if (MainGuard)
    {
        MainGuard->SetActorHiddenInGame(true);
        MainGuard->SetActorEnableCollision(false);
    }

    Hostage = SpawnPerson(EHeistRole::Hostage, FVector(-690, -230, 87));
    if (Hostage) Hostage->SetPose(EHeistPose::HandsUp);

    BankWorkers.Add(SpawnPerson(EHeistRole::BankEmployee, FVector(180, 810, 87)));
    BankWorkers.Add(SpawnPerson(EHeistRole::BankEmployee, FVector(470, 850, 87)));
    BankWorkers.Add(SpawnPerson(EHeistRole::BankEmployee, FVector(760, 810, 87)));
    for (AHeistCharacter* Worker : BankWorkers)
    {
        if (Worker) Worker->SetPose(EHeistPose::HandsUp);
    }
}

UStaticMeshComponent* ABankPrologueDirector::AddBox(
    const TCHAR* Name, const FVector& Location, const FVector& Dimensions,
    const FLinearColor& Color, bool bBlockPlayers)
{
    UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this, FName(Name));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetStaticMesh(CubeMesh);
    Mesh->SetRelativeLocation(Location);
    Mesh->SetRelativeScale3D(Dimensions / 100.0f);
    Mesh->SetCollisionEnabled(bBlockPlayers ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Mesh->SetCollisionProfileName(bBlockPlayers ? TEXT("BlockAll") : TEXT("NoCollision"));
    if (BaseShapeMaterial)
    {
        UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseShapeMaterial, this);
        if (DynamicMaterial)
        {
            DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
            Mesh->SetMaterial(0, DynamicMaterial);
        }
    }
    Mesh->RegisterComponent();
    return Mesh;
}

AHeistCharacter* ABankPrologueDirector::SpawnPerson(EHeistRole Role, const FVector& Location)
{
    AHeistCharacter* Person = GetWorld()->SpawnActor<AHeistCharacter>(
        AHeistCharacter::StaticClass(), Location, FRotator::ZeroRotator);
    if (Person) Person->SetRole(Role);
    return Person;
}

bool ABankPrologueDirector::IsNear(const AHeistCharacter* Character, const FVector& Target, float Radius) const
{
    return Character && FVector::Dist2D(Character->GetActorLocation(), Target) <= Radius;
}

void ABankPrologueDirector::SetBeat(EPrologueBeat NewBeat, const FString& NewObjective, const FString& NewHint)
{
    Beat = NewBeat;
    Objective = NewObjective;
    Hint = NewHint;
}

void ABankPrologueDirector::SwitchTo(EHeistRole Role)
{
    if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
    {
        GM->PossessRole(Role);
    }
}

void ABankPrologueDirector::OpenStaffDoor()
{
    if (StaffDoor)
    {
        StaffDoor->SetRelativeRotation(FRotator(0.0f, 88.0f, 0.0f));
        StaffDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if (StaffDoorVisualActor) StaffDoorVisualActor->AddActorLocalRotation(FRotator(0.0f, 88.0f, 0.0f));

    if (MainGuard)
    {
        MainGuard->SetActorHiddenInGame(false);
        MainGuard->SetActorEnableCollision(true);
        MainGuard->SetActorLocation(FVector(520.0f, 1510.0f, 87.0f));
        MainGuard->SetActorRotation(FRotator(0.0f, 90.0f, 0.0f));
    }
}

void ABankPrologueDirector::KnockDownGuard()
{
    if (MainGuard)
    {
        MainGuard->SetDowned(true);
        MainGuard->SetActorLocation(FVector(520.0f, 1260.0f, 87.0f));
    }
}

void ABankPrologueDirector::OpenVault()
{
    if (VaultDoor)
    {
        VaultDoor->SetRelativeLocation(FVector(-970.0f, 1550.0f, 235.0f));
        VaultDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if (VaultVisualActor) VaultVisualActor->AddActorWorldOffset(FVector(-250.0f, 0.0f, 0.0f));
}

void ABankPrologueDirector::BlowRearExit()
{
    if (RearExitDoor)
    {
        RearExitDoor->SetVisibility(false, true);
        RearExitDoor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    if (ChargeProp) ChargeProp->SetVisibility(false, true);
    if (Brad) Brad->SetPose(EHeistPose::Neutral);
    AddBox(TEXT("ExitDebrisLeft"), FVector(1330, -235, 32), FVector(115, 120, 55), FLinearColor(0.22f, 0.23f, 0.25f), false);
    AddBox(TEXT("ExitDebrisRight"), FVector(1330, 235, 32), FVector(105, 130, 48), FLinearColor(0.18f, 0.20f, 0.22f), false);
}

void ABankPrologueDirector::FinishBradBeat()
{
    if (PoliceCar) PoliceCar->Deactivate();
    if (Brad)
    {
        Brad->SetDowned(true);
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                Brad->SetActorLocation(Van->GetActorLocation() - Van->GetActorForwardVector() * 520.0f);
            }
        }
    }

    SetBeat(
        EPrologueBeat::Complete,
        TEXT("ПРОЛОГ ЗАВЕРШЁН — БРЭД ПОГИБ"),
        TEXT("Майкл и Тревор выбрались. Брэд не пережил отход."));
}
