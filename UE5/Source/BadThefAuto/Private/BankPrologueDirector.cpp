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
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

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

    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecoveryOilDrumAsset(TEXT("/Game/Environment/BankProps/RecoveryOilDrum.RecoveryOilDrum"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecoveryTireStackAsset(TEXT("/Game/Environment/BankProps/RecoveryTireStack.RecoveryTireStack"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecoveryToolChestAsset(TEXT("/Game/Environment/BankProps/RecoveryToolChestBody.RecoveryToolChestBody"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecoveryYardSignAsset(TEXT("/Game/Environment/BankProps/RecoveryYardSignFace.RecoveryYardSignFace"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecoveryPalletAsset(TEXT("/Game/Environment/BankProps/RecoveryPalletBase.RecoveryPalletBase"));
    if (RecoveryOilDrumAsset.Succeeded()) RecoveryOilDrumMesh = RecoveryOilDrumAsset.Object;
    if (RecoveryTireStackAsset.Succeeded()) RecoveryTireStackMesh = RecoveryTireStackAsset.Object;
    if (RecoveryToolChestAsset.Succeeded()) RecoveryToolChestMesh = RecoveryToolChestAsset.Object;
    if (RecoveryYardSignAsset.Succeeded()) RecoveryYardSignMesh = RecoveryYardSignAsset.Object;
    if (RecoveryPalletAsset.Succeeded()) RecoveryPalletMesh = RecoveryPalletAsset.Object;

}

void ABankPrologueDirector::Initialize(
    AHeistCharacter* InMichael,
    AHeistCharacter* InTrevor,
    AHeistCharacter* InBrad)
{
    Michael = InMichael;
    Trevor = InTrevor;
    Brad = InBrad;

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

    if (Beat == EPrologueBeat::PoliceChase || Beat == EPrologueBeat::ReachSafehouse)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const float DistanceFromBank = FVector::Dist2D(Van->GetActorLocation(), FVector::ZeroVector);

                if (Beat == EPrologueBeat::PoliceChase)
                {
                    if (!bBackupUnitDispatched && DistanceFromBank > 7600.0f)
                    {
                        BackupPoliceCar = GetWorld()->SpawnActor<AHeistPoliceCar>(
                            AHeistPoliceCar::StaticClass(),
                            FVector(5600.0f, -1120.0f, 87.0f),
                            FRotator::ZeroRotator);
                        if (BackupPoliceCar)
                        {
                            BackupPoliceCar->SetPursuitOffset(1380.0f, -360.0f);
                            BackupPoliceCar->Activate(Van);
                            bBackupUnitDispatched = true;
                            SetBeat(
                                EPrologueBeat::PoliceChase,
                                TEXT("ПОЛИЦИЯ ВЫЗЫВАЕТ ПОДКРЕПЛЕНИЕ"),
                                TEXT("Второй патрульный экипаж пытается перехватить фургон. Используй перекрёсток и не теряй скорость."));
                        }
                    }

                    if (!bRoadHazardSpawned && DistanceFromBank > 8400.0f)
                    {
                        if (UStaticMeshComponent* BarrierWest = AddBox(TEXT("RoadworkBarrierWest"), FVector(9300.0f, -330.0f, 90.0f),
                            FVector(180.0f, 760.0f, 180.0f), FLinearColor(0.92f, 0.34f, 0.055f)))
                        {
                            ChaseBlockingBarriers.Add(BarrierWest);
                        }
                        if (UStaticMeshComponent* BarrierEast = AddBox(TEXT("RoadworkBarrierEast"), FVector(10600.0f, 330.0f, 90.0f),
                            FVector(180.0f, 760.0f, 180.0f), FLinearColor(0.92f, 0.34f, 0.055f)))
                        {
                            ChaseBlockingBarriers.Add(BarrierEast);
                        }

                        for (int32 Stripe = 0; Stripe < 6; ++Stripe)
                        {
                            const float WestY = -650.0f + Stripe * 125.0f;
                            const float EastY = -40.0f + Stripe * 125.0f;
                            const FLinearColor StripeColor = (Stripe % 2 == 0)
                                ? FLinearColor(0.92f, 0.88f, 0.72f)
                                : FLinearColor(0.18f, 0.20f, 0.22f);
                            AddBox(TEXT("RoadworkReflectorWest"), FVector(9195.0f, WestY, 92.0f),
                                FVector(16.0f, 90.0f, 140.0f), StripeColor, false);
                            AddBox(TEXT("RoadworkReflectorEast"), FVector(10495.0f, EastY, 92.0f),
                                FVector(16.0f, 90.0f, 140.0f), StripeColor, false);
                        }

                        AddBox(TEXT("RoadworkWarningWest"), FVector(9000.0f, -850.0f, 120.0f),
                            FVector(90.0f, 110.0f, 240.0f), FLinearColor(0.95f, 0.48f, 0.07f), false);
                        AddBox(TEXT("RoadworkWarningEast"), FVector(10300.0f, 850.0f, 120.0f),
                            FVector(90.0f, 110.0f, 240.0f), FLinearColor(0.95f, 0.48f, 0.07f), false);

                        bRoadHazardSpawned = true;
                        SetBeat(
                            EPrologueBeat::PoliceChase,
                            TEXT("ДОРОГА ПЕРЕКРЫТА — ОБЪЕДЬ РЕМОНТ"),
                            TEXT("Стройбарьеры перекрывают часть полос. Маневрируй между ними, не сбрасывая скорость."));
                    }

                    if (bRoadHazardSpawned && !bRoadHazardCleared && DistanceFromBank > 11400.0f)
                    {
                        bRoadHazardCleared = true;
                        SetBeat(
                            EPrologueBeat::PoliceChase,
                            TEXT("ПРЕОДОЛЕЙ ПОСЛЕДНИЙ УЧАСТОК"),
                            TEXT("Ты прошёл ремонтную зону. Удерживай фургон на дороге и уходи от преследования."));
                    }

                    // Continue the escape into a distinct post-prologue objective.
                    if (!bSafehouseMissionStarted && DistanceFromBank > 12500.0f)
                    {
                        bSafehouseMissionStarted = true;
                        SetBeat(
                            EPrologueBeat::ReachSafehouse,
                            TEXT("МИССИЯ 2 — ДОБЕРИСЬ ДО ГАРАЖА"),
                            TEXT("Полиция всё ещё преследует вас. Двигайся по проспекту к старому гаражу и спрячь фургон."));
                    }
                }

                if (Beat == EPrologueBeat::ReachSafehouse)
                {
                    const FVector SafehouseLocation(18000.0f, 0.0f, 87.0f);
                    const float SafehouseDistance = FVector::Dist2D(Van->GetActorLocation(), SafehouseLocation);
                    const float VehicleSpeedKmh = FMath::Abs(Van->GetSpeedKmh());

                    if (SafehouseDistance < 1900.0f && !bSafehouseArrivalPromptShown)
                    {
                        bSafehouseArrivalPromptShown = true;
                        SetBeat(
                            EPrologueBeat::ReachSafehouse,
                            TEXT("ГАРАЖ ВПЕРЕДИ — СБРОСЬ СКОРОСТЬ"),
                            TEXT("Заедь внутрь гаража и полностью останови фургон. Нажми «ТОРМОЗ» перед завершением задания."));
                    }

                    if (SafehouseDistance < 620.0f && VehicleSpeedKmh <= 8.0f)
                    {
                        Van->StopVehicle();
                        FinishBradBeat();
                        GM->ExitVan();
                        SetBeat(
                            EPrologueBeat::MeetAtWorkbench,
                            TEXT("МИССИЯ 3 — ВСТРЕТЬТЕСЬ У ВЕРСТАКА"),
                            TEXT("Фургон спрятан. Подойди к верстаку: Майкл и Тревор должны обсудить исчезновение Брэда."));
                    }
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::DriveToDocks)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const FVector DockArrivalLocation(9500.0f, 3400.0f, 87.0f);
                const float DockDistance = FVector::Dist2D(Van->GetActorLocation(), DockArrivalLocation);
                const float VehicleSpeedKmh = FMath::Abs(Van->GetSpeedKmh());

                if (DockDistance < 1800.0f && !bDockArrivalPromptShown)
                {
                    bDockArrivalPromptShown = true;
                    SetBeat(
                        EPrologueBeat::DriveToDocks,
                        TEXT("СТАРЫЙ ПРИЧАЛ ВПЕРЕДИ — СБРОСЬ СКОРОСТЬ"),
                        TEXT("Сверни с проспекта на подъездную дорогу и остановись во дворе склада."));
                }

                if (DockDistance < 650.0f && VehicleSpeedKmh <= 8.0f)
                {
                    Van->StopVehicle();
                    GM->ExitVan();
                    DockContact = SpawnPerson(EHeistRole::BankEmployee, FVector(9300.0f, 3900.0f, 87.0f));
                    if (DockContact)
                    {
                        DockContact->SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
                    }
                    SetBeat(
                        EPrologueBeat::FindDockContact,
                        TEXT("МИССИЯ 3 — НАЙДИ КУРЬЕРА У СКЛАДА"),
                        TEXT("Фургон оставлен во дворе. Найди человека у контейнеров и нажми E."));
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::DriveToNorthline)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const FVector YardArrivalLocation(9500.0f, 3400.0f, 87.0f);
                const float YardDistance = FVector::Dist2D(Van->GetActorLocation(), YardArrivalLocation);
                const float VehicleSpeedKmh = FMath::Abs(Van->GetSpeedKmh());
                if (YardDistance < 1800.0f && !bNorthlineArrivalPromptShown)
                {
                    bNorthlineArrivalPromptShown = true;
                    SetBeat(EPrologueBeat::DriveToNorthline,
                        TEXT("АВТОПАРК NORTHLINE — НЕ ПОДНИМАЙ ШУМ"),
                        TEXT("Заедь во двор и останови фургон у внешней стены. Не приближайся к грузовикам."));
                }
                if (YardDistance < 650.0f && VehicleSpeedKmh <= 8.0f)
                {
                    Van->StopVehicle();
                    GM->ExitVan();
                    SetBeat(EPrologueBeat::NorthlineRecon,
                        TEXT("МИССИЯ 4 — НАБЛЮДЕНИЕ ЗА NORTHLINE"),
                        TEXT("Найди укрытие у разбитой стены. Из него можно проследить за погрузкой, не попавшись охране."));
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::NorthlineRecon)
    {
        if (BeatTimer > 0.0f)
        {
            const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
            const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
            const FVector Lookout(8500.0f, 3900.0f, 87.0f);
            if (!PlayerPawn || FVector::Dist2D(PlayerPawn->GetActorLocation(), Lookout) > 280.0f)
            {
                BeatTimer = 0.0f;
                SetBeat(EPrologueBeat::NorthlineRecon,
                    TEXT("НАБЛЮДЕНИЕ СОРВАНО — ВЕРНИСЬ В УКРЫТИЕ"),
                    TEXT("Ты отошёл от точки наблюдения. Охрана заметила движение; дождись, пока двор успокоится, и начни заново."));
            }
            else
            {
                BeatTimer = FMath::Max(0.0f, BeatTimer - DeltaSeconds);
                if (BeatTimer <= 0.0f)
                {
                    SetBeat(EPrologueBeat::NorthlineReconComplete,
                        TEXT("НАБЛЮДЕНИЕ ЗАВЕРШЕНО — МАРШРУТ ГРУЗОВИКА ЗАПИСАН"),
                        TEXT("Ты выяснил, что ночные поставки проходят через боковые ворота. Теперь можно выбрать способ проникновения."));
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::FranklinDriveToYard)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const FVector YardTarget(14600.0f, -2400.0f, 87.0f);
                const float Distance = FVector::Dist2D(Van->GetActorLocation(), YardTarget);
                const float Speed = FMath::Abs(Van->GetSpeedKmh());
                if (Distance < 1850.0f && !bRepoYardArrivalPromptShown)
                {
                    bRepoYardArrivalPromptShown = true;
                    SetBeat(EPrologueBeat::FranklinDriveToYard,
                        TEXT("ПЛОЩАДКА ВПЕРЕДИ — ЗАЕЗЖАЙ ВО ДВОР"),
                        TEXT("Сбавь скорость и остановись возле офиса хранения. Не въезжай в сервисный бокс."));
                }
                if (Distance < 620.0f && Speed <= 8.0f)
                {
                    Van->StopVehicle();
                    GM->ExitVan();
                    RepoContact = SpawnPerson(EHeistRole::BankEmployee, FVector(12820.0f, -2470.0f, 87.0f));
                    if (RepoContact) RepoContact->SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
                    SetBeat(EPrologueBeat::FranklinMeetContact,
                        TEXT("НАЙДИ КОНТАКТ У ОФИСА"),
                        TEXT("Контакт ждёт у стойки снаружи офиса. Подойди и поговори с ним."));
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::FranklinDriveToGarage)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Car = GM->GetRepoCar())
            {
                const FVector GarageTarget(18000.0f, 0.0f, 87.0f);
                const float Distance = FVector::Dist2D(Car->GetActorLocation(), GarageTarget);
                const float Speed = FMath::Abs(Car->GetSpeedKmh());
                if (Distance < 1900.0f && !bRepoGarageArrivalPromptShown)
                {
                    bRepoGarageArrivalPromptShown = true;
                    SetBeat(EPrologueBeat::FranklinDriveToGarage,
                        TEXT("ГАРАЖ ВПЕРЕДИ — ПРИПАРКУЙ КУПЕ"),
                        TEXT("Заедь в гараж и полностью останови автомобиль в отмеченной зоне."));
                }
                if (Distance < 620.0f && Speed <= 8.0f)
                {
                    Car->StopVehicle();
                    GM->ExitVan();
                    SetBeat(EPrologueBeat::FranklinMissionComplete,
                        TEXT("РАБОТА ЗАВЕРШЕНА — КУПЕ ДОСТАВЛЕНО"),
                        TEXT("Майкл встретит тебя в гараже. Франклин доказал, что ему можно доверить дело."));
                }
            }
        }
        return;
    }

    if (Beat == EPrologueBeat::ReturnToSafehouse)
    {
        if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
        {
            if (AHeistVanPawn* Van = GM->GetVan())
            {
                const FVector SafehouseLocation(18000.0f, 0.0f, 87.0f);
                const float SafehouseDistance = FVector::Dist2D(Van->GetActorLocation(), SafehouseLocation);
                const float VehicleSpeedKmh = FMath::Abs(Van->GetSpeedKmh());

                if (SafehouseDistance < 1900.0f && !bReturnArrivalPromptShown)
                {
                    bReturnArrivalPromptShown = true;
                    SetBeat(
                        EPrologueBeat::ReturnToSafehouse,
                        TEXT("ГАРАЖ ВПЕРЕДИ — ВОЗВРАЩАЙСЯ К ВЕРСТАКУ"),
                        TEXT("Заедь в гараж и останови фургон. Нужно прослушать найденную запись."));
                }

                if (SafehouseDistance < 620.0f && VehicleSpeedKmh <= 8.0f)
                {
                    Van->StopVehicle();
                    GM->ExitVan();
                    SetBeat(
                        EPrologueBeat::AnalyzePhone,
                        TEXT("ИЗУЧИ ЗАПИСЬ НА НОУТБУКЕ"),
                        TEXT("Подойди к ноутбуку на верстаке. Майкл и Тревор должны разобрать запись с телефона."));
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

        case EPrologueBeat::SafehouseDebrief:
            if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
            {
                GM->UnlockFranklin();
            }
            SetBeat(
                EPrologueBeat::MeetFranklin,
                TEXT("СПУСТЯ ГОДЫ — НАЙДИ ФРАНКЛИНА"),
                TEXT("Майкл снова оказался в Лос-Сантосе. Франклин ждёт у выезда из гаража — подойди и познакомься."));
            break;

        case EPrologueBeat::FranklinIntroduction:
            SetBeat(
                EPrologueBeat::FranklinMissionReady,
                TEXT("ФРАНКЛИН — ПЕРВАЯ РАБОТА В ЛОС-САНТОСЕ"),
                TEXT("Франклин предлагает вернуть автомобиль с площадки хранения. Подойди к нему и согласись на работу."));
            break;

        case EPrologueBeat::FranklinContactDialogue:
            SetBeat(
                EPrologueBeat::FranklinCollectKeys,
                TEXT("ЗАБЕРИ КЛЮЧИ ОТ КУПЕ"),
                TEXT("Контакт оставил брелок на стойке офиса. Забери его, затем осмотри машину у подъёмника."));
            break;

        case EPrologueBeat::DockContactDialogue:
            SetBeat(
                EPrologueBeat::SearchDockContainer,
                TEXT("ОСМОТРИ КОНТЕЙНЕР С ЗАПИСЬЮ"),
                TEXT("Курьер оставил телефон в ящике рядом с синим контейнером. Найди его и нажми E."));
            break;

        case EPrologueBeat::MissionThreeComplete:
            SetBeat(
                EPrologueBeat::ReturnToSafehouse,
                TEXT("ВОЗВРАЩАЙСЯ В ГАРАЖ — ПРОСЛУШАЙ ЗАПИСЬ"),
                TEXT("Телефон найден. Вернись к гаражу, чтобы разобрать запись и установить, кто передавал информацию полиции."));
            break;

        case EPrologueBeat::PhoneAnalysisDialogue:
            SetBeat(
                EPrologueBeat::MissionFourReady,
                TEXT("ВЕРНИСЬ К МАЙКЛУ — ОБСУДИТЕ СЛЕДУЮЩУЮ РАБОТУ"),
                TEXT("Запись подтверждает, что за утечкой стоит кто-то из старого окружения. Майкл хочет подключить Франклина к поискам."));
            break;

        default:
            break;
    }
}


FString ABankPrologueDirector::GetWaypointStatus() const
{
    const ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(
        GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr);

    if (Beat == EPrologueBeat::ReachSafehouse)
    {
        const AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
        if (!Van) return TEXT("МАРШРУТ ДО ГАРАЖА");
        const FVector Target(18000.0f, 0.0f, 87.0f);
        return FString::Printf(TEXT("ДО ГАРАЖА: %.0f м"),
            FVector::Dist2D(Van->GetActorLocation(), Target) / 100.0f);
    }

    const APlayerController* PC = GM ? UGameplayStatics::GetPlayerController(GM, 0) : nullptr;
    const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;

    if (Beat == EPrologueBeat::FranklinDriveToYard)
    {
        const AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
        if (!Van) return TEXT("МАРШРУТ ДО ПЛОЩАДКИ ХРАНЕНИЯ");
        return FString::Printf(TEXT("ДО ПЛОЩАДКИ: %.0f м"),
            FVector::Dist2D(Van->GetActorLocation(), FVector(14600.0f, -2400.0f, 87.0f)) / 100.0f);
    }

    if (Beat == EPrologueBeat::FranklinMeetContact)
    {
        if (!PlayerPawn || !RepoContact) return TEXT("НАЙДИ КОНТАКТ У ОФИСА");
        return FString::Printf(TEXT("ДО КОНТАКТА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), RepoContact->GetActorLocation()) / 100.0f);
    }

    if (Beat == EPrologueBeat::FranklinCollectKeys)
    {
        if (!PlayerPawn) return TEXT("ЗАБЕРИ КЛЮЧИ В ОФИСЕ");
        return FString::Printf(TEXT("ДО КЛЮЧЕЙ: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), FVector(12820.0f, -2600.0f, 87.0f)) / 100.0f);
    }

    if (Beat == EPrologueBeat::FranklinTakeCar)
    {
        const AHeistVanPawn* Car = GM ? GM->GetRepoCar() : nullptr;
        if (!PlayerPawn || !Car) return TEXT("ЗАБЕРИ КУПЕ У ПОДЪЁМНИКА");
        return FString::Printf(TEXT("ДО КУПЕ: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Car->GetActorLocation()) / 100.0f);
    }

    if (Beat == EPrologueBeat::FranklinDriveToGarage)
    {
        const AHeistVanPawn* Car = GM ? GM->GetRepoCar() : nullptr;
        if (!Car) return TEXT("МАРШРУТ ДО ГАРАЖА");
        return FString::Printf(TEXT("ДО ГАРАЖА: %.0f м"),
            FVector::Dist2D(Car->GetActorLocation(), FVector(18000.0f, 0.0f, 87.0f)) / 100.0f);
    }

    if (Beat == EPrologueBeat::MeetFranklin)
    {
        const AHeistCharacter* Franklin = GM ? GM->GetFranklin() : nullptr;
        if (!PlayerPawn || !Franklin) return TEXT("НАЙДИ ФРАНКЛИНА У ГАРАЖА");
        return FString::Printf(TEXT("ДО ФРАНКЛИНА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Franklin->GetActorLocation()) / 100.0f);
    }

    if (Beat == EPrologueBeat::FranklinMissionReady)
    {
        return TEXT("ПЕРЕКЛЮЧЕНИЕ ГЕРОЕВ: МАЙКЛ / ТРЕВОР / ФРАНКЛИН");
    }

    if (Beat == EPrologueBeat::MeetAtWorkbench)
    {
        if (!PlayerPawn) return TEXT("МАРШРУТ ДО ВЕРСТАКА");
        const FVector Target(18280.0f, 0.0f, 87.0f);
        return FString::Printf(TEXT("ДО ВЕРСТАКА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::CampaignReady)
    {
        if (!PlayerPawn) return TEXT("МАРШРУТ ДО ДОСКИ ПЛАНА");
        const FVector Target(18760.0f, -450.0f, 87.0f);
        return FString::Printf(TEXT("ДО ДОСКИ ПЛАНА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::DriveToDocks)
    {
        const AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
        if (!Van) return TEXT("МАРШРУТ ДО СТАРОГО ПРИЧАЛА");
        const FVector Target(9500.0f, 3400.0f, 87.0f);
        return FString::Printf(TEXT("ДО ПРИЧАЛА: %.0f м"),
            FVector::Dist2D(Van->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::DriveToNorthline)
    {
        const AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
        if (!Van) return TEXT("МАРШРУТ ДО АВТОПАРКА NORTHLINE");
        const FVector Target(9500.0f, 3400.0f, 87.0f);
        return FString::Printf(TEXT("ДО NORTHLINE: %.0f м"),
            FVector::Dist2D(Van->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::NorthlineReconComplete)
    {
        if (!PlayerPawn) return TEXT("ВЫБЕРИ ПУТЬ ПРОНИКНОВЕНИЯ");
        const FVector GateRoute(11600.0f, 4300.0f, 87.0f);
        const FVector FenceRoute(9000.0f, 5000.0f, 87.0f);
        const float GateDistance = FVector::Dist2D(PlayerPawn->GetActorLocation(), GateRoute);
        const float FenceDistance = FVector::Dist2D(PlayerPawn->GetActorLocation(), FenceRoute);
        return FString::Printf(TEXT("ВЫБОР: ВОРОТА %.0f м | ПРОЛОМ %.0f м"),
            GateDistance / 100.0f, FenceDistance / 100.0f);
    }

    if (Beat == EPrologueBeat::NorthlineRecon)
    {
        const APlayerController* PC = GM ? UGameplayStatics::GetPlayerController(GM, 0) : nullptr;
        const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
        if (!PlayerPawn) return TEXT("ТОЧКА НАБЛЮДЕНИЯ У СТЕНЫ");
        const FVector Target(8500.0f, 3900.0f, 87.0f);
        if (BeatTimer > 0.0f)
            return FString::Printf(TEXT("ЗАПИСЬ МАРШРУТА: %.0f СЕК"), FMath::CeilToFloat(BeatTimer));
        return FString::Printf(TEXT("ДО УКРЫТИЯ: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::NorthlineGateRoute)
        return TEXT("МАРШРУТ: ПОДОЙДИ К БОКОВЫМ ВОРОТАМ NORTHLINE");

    if (Beat == EPrologueBeat::NorthlineFenceRoute)
        return TEXT("МАРШРУТ: ПРОЙДИ ЧЕРЕЗ ПРОЛОМ В ОГРАЖДЕНИИ");

    if (Beat == EPrologueBeat::ReturnToSafehouse)
    {
        const AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
        if (!Van) return TEXT("МАРШРУТ ДО ГАРАЖА");
        const FVector Target(18000.0f, 0.0f, 87.0f);
        return FString::Printf(TEXT("ДО ГАРАЖА: %.0f м"),
            FVector::Dist2D(Van->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::AnalyzePhone)
    {
        if (!PlayerPawn) return TEXT("МАРШРУТ ДО НОУТБУКА");
        const FVector Target(18550.0f, -430.0f, 87.0f);
        return FString::Printf(TEXT("ДО НОУТБУКА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::FindDockContact)
    {
        if (!PlayerPawn) return TEXT("НАЙДИ КУРЬЕРА У СКЛАДА");
        const FVector Target = DockContact
            ? DockContact->GetActorLocation()
            : FVector(9300.0f, 3900.0f, 87.0f);
        return FString::Printf(TEXT("ДО КУРЬЕРА: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    if (Beat == EPrologueBeat::SearchDockContainer)
    {
        if (!PlayerPawn) return TEXT("НАЙДИ КОНТЕЙНЕР С ЗАПИСЬЮ");
        const FVector Target(10150.0f, 4350.0f, 87.0f);
        return FString::Printf(TEXT("ДО ЗАПИСИ: %.0f м"),
            FVector::Dist2D(PlayerPawn->GetActorLocation(), Target) / 100.0f);
    }

    return FString();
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

        case EPrologueBeat::CampaignReady:
        {
            const FVector BoardTarget(18760.0f, -450.0f, 87.0f);
            if (!IsNear(InteractingCharacter, BoardTarget, 430.0f))
            {
                SetBeat(Beat, Objective, TEXT("Доска плана находится у дальней стены гаража, справа от верстака."));
                break;
            }

            if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
            {
                if (AHeistVanPawn* Van = GM->GetVan())
                {
                    GM->EnterVan(InteractingCharacter);
                    Van->SetActorLocation(FVector(16800.0f, 0.0f, 87.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    Van->SetActorRotation(FRotator(0.0f, 180.0f, 0.0f));
                    bDockArrivalPromptShown = false;
                    SetBeat(
                        EPrologueBeat::DriveToDocks,
                        TEXT("МИССИЯ 3 — ДОБЕРИСЬ ДО СТАРОГО ПРИЧАЛА"),
                        TEXT("Покинь гараж через передний выезд. На старом складе тебя ждёт курьер."));
                }
            }
            break;
        }

        case EPrologueBeat::ReturnToSafehouse:
        {
            if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
            {
                if (AHeistVanPawn* Van = GM->GetVan())
                {
                    if (IsNear(InteractingCharacter, Van->GetActorLocation(), 720.0f))
                    {
                        GM->EnterVan(InteractingCharacter);
                        SetBeat(
                            EPrologueBeat::ReturnToSafehouse,
                            TEXT("ВОЗВРАЩАЙСЯ В ГАРАЖ"),
                            TEXT("Двигайся обратно по подъездной дороге и останови фургон в гараже."));
                    }
                    else
                    {
                        SetBeat(Beat, Objective, TEXT("Фургон стоит во дворе склада. Подойди к водительской двери и нажми E."));
                    }
                }
            }
            break;
        }

        case EPrologueBeat::MeetFranklin:
        {
            const ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistCharacter* Franklin = GM ? GM->GetFranklin() : nullptr;
            if (Franklin && IsNear(InteractingCharacter, Franklin->GetActorLocation(), 520.0f))
            {
                SetBeat(
                    EPrologueBeat::FranklinIntroduction,
                    TEXT("ФРАНКЛИН: ТЫ МАЙКЛ? Я СЛЫШАЛ, ТЕБЕ НУЖЕН ВОДИТЕЛЬ"),
                    TEXT("Майкл предлагает Франклину держаться рядом: впереди работа, в которой пригодятся три разных взгляда."));
                BeatTimer = 4.5f;
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Франклин стоит у выезда из гаража. Подойди к нему и нажми E."));
            }
            break;
        }

        case EPrologueBeat::FranklinMissionReady:
        {
            ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistCharacter* Franklin = GM ? GM->GetFranklin() : nullptr;
            if (Franklin && IsNear(InteractingCharacter, Franklin->GetActorLocation(), 560.0f))
            {
                SetBeat(EPrologueBeat::FranklinDriveToYard,
                    TEXT("ПЕРВАЯ РАБОТА ФРАНКЛИНА — ДОБЕРИСЬ ДО ПЛОЩАДКИ"),
                    TEXT("Франклин знает короткий путь к машине. Подойди к фургону у гаража и отправляйся на площадку."));
                if (GM) GM->PossessRole(EHeistRole::Franklin);
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Франклин ждёт у выезда из гаража. Подойди к нему."));
            }
            break;
        }

        case EPrologueBeat::FranklinDriveToYard:
        {
            ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;
            if (Van && IsNear(InteractingCharacter, Van->GetActorLocation(), 760.0f))
            {
                GM->EnterVan(InteractingCharacter);
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Фургон стоит у гаража. Подойди к водительской двери и нажми E."));
            }
            break;
        }

        case EPrologueBeat::FranklinMeetContact:
            if (RepoContact && IsNear(InteractingCharacter, RepoContact->GetActorLocation(), 480.0f))
            {
                SetBeat(EPrologueBeat::FranklinContactDialogue,
                    TEXT("КОНТАКТ: МАШИНА ГОТОВА, НО КЛЮЧИ У МЕНЯ"),
                    TEXT("Он проверяет документы и просит забрать брелок со стойки офиса."));
                BeatTimer = 3.0f;
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Контакт стоит возле офиса, рядом с площадкой. Подойди ближе."));
            }
            break;

        case EPrologueBeat::FranklinCollectKeys:
        {
            const FVector KeyTarget(12820.0f, -2600.0f, 260.0f);
            if (IsNear(InteractingCharacter, KeyTarget, 420.0f))
            {
                if (RepoKeysProp) RepoKeysProp->SetVisibility(false, true);
                if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
                {
                    if (AHeistVanPawn* Car = GM->GetRepoCar())
                    {
                        Car->SetActorHiddenInGame(false);
                        Car->SetActorEnableCollision(true);
                        Car->PrepareForDrive();
                    }
                }
                SetBeat(EPrologueBeat::FranklinTakeCar,
                    TEXT("ЗАБЕРИ КУПЕ У ПОДЪЁМНИКА"),
                    TEXT("Автомобиль открыт. Подойди к водительской двери и нажми E."));
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Брелок лежит на стойке возле окна офиса."));
            }
            break;
        }

        case EPrologueBeat::FranklinTakeCar:
        {
            ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistVanPawn* Car = GM ? GM->GetRepoCar() : nullptr;
            if (Role == EHeistRole::Franklin && Car && !Car->IsActorHiddenInGame() &&
                IsNear(InteractingCharacter, Car->GetActorLocation(), 620.0f))
            {
                if (GM->EnterRepoCar(InteractingCharacter))
                {
                    SetBeat(EPrologueBeat::FranklinDriveToGarage,
                        TEXT("ДОСТАВЬ КУПЕ В ГАРАЖ"),
                        TEXT("Верни автомобиль к гаражу Майкла. Следи за поворотами: купе манёвреннее фургона."));
                }
                else
                {
                    SetBeat(Beat, Objective, TEXT("Не удалось сесть за руль. Подойди к водительской двери и попробуй ещё раз."));
                }
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Управлять машиной должен Франклин. Подойди к купе и нажми E."));
            }
            break;
        }

        case EPrologueBeat::FranklinDriveToGarage:
        {
            ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistVanPawn* Car = GM ? GM->GetRepoCar() : nullptr;
            if (Role == EHeistRole::Franklin && Car &&
                IsNear(InteractingCharacter, Car->GetActorLocation(), 760.0f))
            {
                if (!GM->EnterRepoCar(InteractingCharacter))
                {
                    SetBeat(Beat, Objective, TEXT("Не удалось сесть в купе. Освободи место и попробуй ещё раз."));
                }
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Эту машину должен доставить Франклин. Переключись на него."));
            }
            break;
        }

        case EPrologueBeat::FranklinMissionComplete:
        {
            ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
            AHeistVanPawn* Car = GM ? GM->GetRepoCar() : nullptr;
            AHeistVanPawn* Van = GM ? GM->GetVan() : nullptr;

            if (Car && !Car->IsActorHiddenInGame() &&
                IsNear(InteractingCharacter, Car->GetActorLocation(), 760.0f))
            {
                GM->EnterRepoCar(InteractingCharacter);
            }
            else if (Van && IsNear(InteractingCharacter, Van->GetActorLocation(), 760.0f))
            {
                GM->EnterVan(InteractingCharacter);
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Купе стоит в гараже, фургон — на площадке. Подойди к одному из автомобилей."));
            }
            break;
        }

        case EPrologueBeat::MissionFourReady:
        {
            const FVector BoardTarget(18760.0f, -450.0f, 87.0f);
            if (!IsNear(InteractingCharacter, BoardTarget, 430.0f))
            {
                SetBeat(Beat, Objective, TEXT("Вернись к доске плана у дальней стены гаража."));
                break;
            }
            if (ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode()))
            {
                if (AHeistVanPawn* Van = GM->GetVan())
                {
                    GM->EnterVan(InteractingCharacter);
                    Van->SetActorLocation(FVector(16800.0f, 0.0f, 87.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    Van->SetActorRotation(FRotator(0.0f, 180.0f, 0.0f));
                    bNorthlineArrivalPromptShown = false;
                    SetBeat(EPrologueBeat::DriveToNorthline,
                        TEXT("МИССИЯ 4 — ДОБЕРИСЬ ДО АВТОПАРКА NORTHLINE"),
                        TEXT("Доберись до грузового двора. Не начинай перестрелку: сначала выясни, кто передаёт маршруты."));
                }
            }
            break;
        }

        case EPrologueBeat::NorthlineReconComplete:
        {
            const FVector GateRoute(11600.0f, 4300.0f, 87.0f);
            const FVector FenceRoute(9000.0f, 5000.0f, 87.0f);
            if (IsNear(InteractingCharacter, GateRoute, 480.0f))
            {
                SetBeat(EPrologueBeat::NorthlineGateRoute,
                    TEXT("ВЫБРАН МАРШРУТ: БОКОВЫЕ ВОРОТА"),
                    TEXT("Ты решил проникнуть под видом ночной доставки. Следующая задача — достать пропуск диспетчера."));
            }
            else if (IsNear(InteractingCharacter, FenceRoute, 480.0f))
            {
                SetBeat(EPrologueBeat::NorthlineFenceRoute,
                    TEXT("ВЫБРАН МАРШРУТ: ПРОЛОМ В ОГРАЖДЕНИИ"),
                    TEXT("Ты решил обойти пост охраны через пролом. Следующая задача — найти тихий путь к диспетчерской."));
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Выбери маршрут: подойди к боковым воротам или к пролому в западной ограде."));
            }
            break;
        }

        case EPrologueBeat::NorthlineRecon:
        {
            const FVector Lookout(8500.0f, 3900.0f, 87.0f);
            if (!IsNear(InteractingCharacter, Lookout, 420.0f))
            {
                SetBeat(Beat, Objective, TEXT("Точка наблюдения находится у низкой разбитой стены с западной стороны двора."));
                break;
            }
            if (BeatTimer > 0.0f)
            {
                SetBeat(Beat, Objective, TEXT("Не двигайся. Продолжай наблюдение, пока грузовик не завершит погрузку."));
                break;
            }
            BeatTimer = 9.0f;
            SetBeat(EPrologueBeat::NorthlineRecon,
                TEXT("НАБЛЮДЕНИЕ — НЕ ВЫХОДИ ИЗ УКРЫТИЯ"),
                TEXT("Следи за двором девять секунд. Если покинешь укрытие, охрана заметит тебя и придётся начать заново."));
            break;
        }

        case EPrologueBeat::AnalyzePhone:
        {
            const FVector LaptopTarget(18550.0f, -430.0f, 87.0f);
            if (IsNear(InteractingCharacter, LaptopTarget, 470.0f))
            {
                SetBeat(
                    EPrologueBeat::PhoneAnalysisDialogue,
                    TEXT("ТРЕВОР: NORTHLINE — ЭТО НЕ СЛУЧАЙНЫЙ ЗВОНОК"),
                    TEXT("Майкл сверяет время звонка с записью диспетчера. На фоне слышен код ворот грузового автопарка."));
                BeatTimer = 5.0f;
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Ноутбук стоит на верстаке в дальнем углу гаража. Подойди ближе."));
            }
            break;
        }

        case EPrologueBeat::FindDockContact:
            if (DockContact && IsNear(InteractingCharacter, DockContact->GetActorLocation(), 470.0f))
            {
                DockContact->SetPose(EHeistPose::Calming);
                SetBeat(
                    EPrologueBeat::DockContactDialogue,
                    TEXT("КУРЬЕР: Я НЕ ЗВОНИЛ В ПОЛИЦИЮ"),
                    TEXT("Курьер говорит, что видел передачу телефона у склада. Запись должна быть в контейнере."));
                BeatTimer = 4.5f;
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Курьер стоит возле контейнеров во дворе склада. Подойди ближе."));
            }
            break;

        case EPrologueBeat::SearchDockContainer:
        {
            const FVector EvidenceTarget(10150.0f, 4350.0f, 87.0f);
            if (IsNear(InteractingCharacter, EvidenceTarget, 470.0f))
            {
                if (DockEvidenceItem) DockEvidenceItem->SetVisibility(false, true);
                SetBeat(
                    EPrologueBeat::MissionThreeComplete,
                    TEXT("ДЕЛО №3 ЗАВЕРШЕНО — ЗАПИСЬ НАЙДЕНА"),
                    TEXT("Телефон найден. Возвращайся в гараж: там можно прослушать запись и вычислить следующую зацепку."));
                BeatTimer = 3.5f;
                bReturnArrivalPromptShown = false;
            }
            else
            {
                SetBeat(Beat, Objective, TEXT("Ищи телефон на ящике рядом с синим контейнером."));
            }
            break;
        }

        case EPrologueBeat::MeetAtWorkbench:
        {
            const FVector WorkbenchTarget(18280.0f, 0.0f, 87.0f);
            if (!IsNear(InteractingCharacter, WorkbenchTarget, 440.0f))
            {
                SetBeat(Beat, Objective, TEXT("Верстак находится у дальней стены гаража. Подойди к золотой отметке."));
                break;
            }

            AHeistCharacter* Companion = InteractingCharacter == Michael ? Trevor : Michael;
            if (Companion && !IsNear(Companion, WorkbenchTarget, 700.0f))
            {
                SetBeat(Beat, Objective, TEXT("Подожди, пока напарник подойдёт к верстаку."));
                break;
            }

            SetBeat(
                EPrologueBeat::SafehouseDebrief,
                TEXT("МАЙКЛ: БРЭД ДОЛЖЕН БЫЛ ВЫЙТИ С НАМИ"),
                TEXT("ТРЕВОР: Сначала выясним, кто сообщил полиции наш маршрут. Потом вернёмся за ним."));
            BeatTimer = 5.5f;
            break;
        }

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

UStaticMeshComponent* ABankPrologueDirector::AddPropMesh(
    const TCHAR* Name,
    UStaticMesh* Mesh,
    const FVector& Location,
    const FVector& Scale,
    bool bBlockPlayers)
{
    if (!Mesh) return nullptr;

    UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, FName(Name));
    if (!Component) return nullptr;

    Component->SetupAttachment(RootComponent);
    Component->SetStaticMesh(Mesh);
    Component->SetRelativeLocation(Location);
    Component->SetRelativeScale3D(Scale);
    Component->SetGenerateOverlapEvents(false);
    if (bBlockPlayers)
    {
        Component->SetCollisionProfileName(TEXT("BlockAll"));
        Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
    else
    {
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    Component->RegisterComponent();
    return Component;
}

void ABankPrologueDirector::BuildBankInterior()
{
    AddBox(TEXT("MarbleFloor"), FVector(0, 0, -55), FVector(2800, 3800, 100), FLinearColor(0.55f, 0.53f, 0.49f));
    AddBox(TEXT("RearExitApron"), FVector(10400, 0, -55), FVector(19200, 2800, 100), FLinearColor(0.12f, 0.14f, 0.15f));
    AddBox(TEXT("RearExitRoadStripe"), FVector(10400, 0, -2), FVector(19200, 22, 4), FLinearColor(0.77f, 0.68f, 0.38f), false);
    for (int32 X = 1900; X <= 11800; X += 900)
    {
        AddBox(TEXT("ParkingDivider"), FVector(X, 760, -2), FVector(360, 12, 4), FLinearColor(0.78f, 0.78f, 0.72f), false);
    }

    // Expanded getaway avenue: keep a curb opening where the dock access road branches north.
    for (int32 Side : {-1, 1})
    {
        AddBox(TEXT("AvenueSidewalk"), FVector(10400, Side * 1490, -2), FVector(19200, 220, 30),
            FLinearColor(0.36f, 0.37f, 0.36f), false);
        if (Side < 0)
        {
            AddBox(TEXT("AvenueCurb"), FVector(10400, -1360, 18), FVector(19200, 42, 44),
                FLinearColor(0.56f, 0.55f, 0.51f), false);
        }
        else
        {
            // Two curb sections leave a 2600 cm-wide opening aligned with the dock junction.
            AddBox(TEXT("AvenueCurbNorthWest"), FVector(4200, 1360, 18), FVector(6800, 42, 44),
                FLinearColor(0.56f, 0.55f, 0.51f), false);
            AddBox(TEXT("AvenueCurbNorthEast"), FVector(15100, 1360, 18), FVector(9800, 42, 44),
                FLinearColor(0.56f, 0.55f, 0.51f), false);
        }
    }
    for (int32 X = 1900; X <= 18900; X += 850)
    {
        AddBox(TEXT("AvenueLaneDashL"), FVector(X, -420, 3), FVector(320, 16, 6),
            FLinearColor(0.82f, 0.80f, 0.70f), false);
        AddBox(TEXT("AvenueLaneDashR"), FVector(X, 420, 3), FVector(320, 16, 6),
            FLinearColor(0.82f, 0.80f, 0.70f), false);
    }

    // Marked crossing and a darker perpendicular side-street surface.
    AddBox(TEXT("CityCrossStreet"), FVector(7900, 0, -1), FVector(920, 2800, 16),
        FLinearColor(0.095f, 0.11f, 0.125f), false);
    for (int32 Y = -1050; Y <= 1050; Y += 210)
    {
        AddBox(TEXT("CityCrosswalkStripe"), FVector(7900, Y, 9), FVector(112, 150, 6),
            FLinearColor(0.82f, 0.83f, 0.80f), false);
    }
    AddBox(TEXT("CityStopLine"), FVector(7600, 0, 8), FVector(18, 2300, 6),
        FLinearColor(0.88f, 0.87f, 0.82f), false);

    // Low-poly parked cars use blocking bodies; glass, wheels and lamps stay visual-only.
    const FLinearColor CarPaints[] = {
        FLinearColor(0.12f, 0.20f, 0.28f),
        FLinearColor(0.34f, 0.20f, 0.14f),
        FLinearColor(0.22f, 0.28f, 0.23f),
        FLinearColor(0.38f, 0.37f, 0.34f)
    };
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const float CarX = 2200.0f + Index * 2500.0f;
        const float CarY = (Index % 2 == 0 ? -1.0f : 1.0f) * 980.0f;
        const FLinearColor Paint = CarPaints[Index];
        AddBox(TEXT("ParkedCarBody"), FVector(CarX, CarY, 53), FVector(430, 190, 106), Paint);
        AddBox(TEXT("ParkedCarCabin"), FVector(CarX - 10, CarY, 130), FVector(220, 150, 58),
            FLinearColor(0.11f, 0.20f, 0.24f), false);
        AddBox(TEXT("ParkedCarRoof"), FVector(CarX - 10, CarY, 163), FVector(190, 138, 12), Paint, false);
        AddBox(TEXT("ParkedCarWindshield"), FVector(CarX + 104, CarY, 130), FVector(8, 132, 45),
            FLinearColor(0.20f, 0.34f, 0.39f), false);
        AddBox(TEXT("ParkedCarRearGlass"), FVector(CarX - 124, CarY, 130), FVector(8, 132, 45),
            FLinearColor(0.20f, 0.34f, 0.39f), false);
        for (int32 Side : {-1, 1})
        {
            for (int32 Axle : {-1, 1})
            {
                AddBox(TEXT("ParkedCarWheel"),
                    FVector(CarX + Axle * 130.0f, CarY + Side * 98.0f, 46),
                    FVector(76, 26, 68), FLinearColor(0.025f, 0.03f, 0.035f), false);
            }
            AddBox(TEXT("ParkedCarHeadlamp"), FVector(CarX + 210, CarY + Side * 58.0f, 66),
                FVector(22, 42, 20), FLinearColor(0.88f, 0.82f, 0.62f), false);
            AddBox(TEXT("ParkedCarTailLamp"), FVector(CarX - 210, CarY + Side * 58.0f, 66),
                FVector(22, 42, 20), FLinearColor(0.58f, 0.055f, 0.035f), false);
        }
    }

    // Six city blocks face the avenue; repeated window panels provide scale and depth.
    for (int32 Segment = 0; Segment < 3; ++Segment)
    {
        const float BuildingX = 3600.0f + Segment * 3600.0f;
        const float BuildingHeight = (Segment % 2 == 0 ? 1080.0f : 1420.0f);
        for (int32 Side : {-1, 1})
        {
            const float BuildingY = Side * 2550.0f;
            const FLinearColor Facade = Segment % 2 == 0
                ? FLinearColor(0.23f, 0.27f, 0.30f)
                : FLinearColor(0.30f, 0.27f, 0.23f);
            AddBox(TEXT("CityBuildingMass"),
                FVector(BuildingX, BuildingY, BuildingHeight * 0.5f - 5.0f),
                FVector(1850, 1050, BuildingHeight), Facade);
            AddBox(TEXT("CityBuildingRoof"),
                FVector(BuildingX, BuildingY, BuildingHeight + 8.0f),
                FVector(1880, 1080, 26), FLinearColor(0.12f, 0.15f, 0.18f), false);
            AddBox(TEXT("CityStorefrontBand"),
                FVector(BuildingX, Side * 1990.0f, 150),
                FVector(1450, 24, 230), FLinearColor(0.09f, 0.14f, 0.18f), false);
            for (int32 Window = 0; Window < 3; ++Window)
            {
                const float WindowX = BuildingX + (Window - 1) * 470.0f;
                AddBox(TEXT("CityWindow"),
                    FVector(WindowX, Side * 1980.0f, 500),
                    FVector(190, 18, 180), FLinearColor(0.20f, 0.36f, 0.42f), false);
                if (BuildingHeight > 1200.0f)
                {
                    AddBox(TEXT("CityUpperWindow"),
                        FVector(WindowX, Side * 1980.0f, 930),
                        FVector(190, 18, 180), FLinearColor(0.18f, 0.31f, 0.37f), false);
                }
            }
        }
    }

    // Street lamps are kept outside the drivable lane.
    for (int32 X = 3000; X <= 18000; X += 3000)
    {
        for (int32 Side : {-1, 1})
        {
            AddBox(TEXT("StreetLampPole"), FVector(X, Side * 1660.0f, 250),
                FVector(28, 28, 500), FLinearColor(0.12f, 0.14f, 0.16f), false);
            AddBox(TEXT("StreetLampArm"), FVector(X, Side * 1550.0f, 490),
                FVector(220, 26, 28), FLinearColor(0.12f, 0.14f, 0.16f), false);
            AddBox(TEXT("StreetLampHead"), FVector(X, Side * 1450.0f, 480),
                FVector(150, 90, 34), FLinearColor(0.82f, 0.74f, 0.55f), false);
        }
    }
    // Safehouse garage at the far end of the extended avenue; the open end faces oncoming traffic.
    AddBox(TEXT("SafehouseDriveway"), FVector(16900, 0, -4), FVector(3600, 1700, 12),
        FLinearColor(0.16f, 0.18f, 0.19f), false);
    AddBox(TEXT("SafehouseGarageFloor"), FVector(18000, 0, -18), FVector(1900, 1580, 32),
        FLinearColor(0.24f, 0.25f, 0.25f));
    AddBox(TEXT("SafehouseGarageWallNorth"), FVector(18000, 760, 300), FVector(1800, 100, 600),
        FLinearColor(0.25f, 0.28f, 0.29f));
    AddBox(TEXT("SafehouseGarageWallSouth"), FVector(18000, -760, 300), FVector(1800, 100, 600),
        FLinearColor(0.25f, 0.28f, 0.29f));
    AddBox(TEXT("SafehouseGarageBackWall"), FVector(18900, 0, 300), FVector(100, 1600, 600),
        FLinearColor(0.20f, 0.23f, 0.25f));
    AddBox(TEXT("SafehouseGarageRoof"), FVector(18000, 0, 650), FVector(1900, 1600, 80),
        FLinearColor(0.13f, 0.15f, 0.17f));
    AddBox(TEXT("SafehouseGaragePostNorth"), FVector(17100, 700, 300), FVector(100, 120, 600),
        FLinearColor(0.18f, 0.20f, 0.21f));
    AddBox(TEXT("SafehouseGaragePostSouth"), FVector(17100, -700, 300), FVector(100, 120, 600),
        FLinearColor(0.18f, 0.20f, 0.21f));
    AddBox(TEXT("SafehouseGarageFrontBeam"), FVector(17100, 0, 590), FVector(100, 1500, 90),
        FLinearColor(0.17f, 0.19f, 0.20f));
    AddBox(TEXT("SafehouseGarageSign"), FVector(17035, 0, 720), FVector(35, 620, 90),
        FLinearColor(0.78f, 0.55f, 0.22f), false);
    AddBox(TEXT("SafehouseGarageMarker"), FVector(16600, 0, 6), FVector(600, 18, 8),
        FLinearColor(0.90f, 0.73f, 0.35f), false);

    UPointLightComponent* SafehouseLight = NewObject<UPointLightComponent>(this, TEXT("SafehouseGarageLight"));
    SafehouseLight->SetupAttachment(RootComponent);
    SafehouseLight->SetRelativeLocation(FVector(18000.0f, 0.0f, 500.0f));
    SafehouseLight->SetIntensity(3200.0f);
    SafehouseLight->SetAttenuationRadius(1500.0f);
    SafehouseLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.52f));
    SafehouseLight->RegisterComponent();

    // A readable mission-planning corner gives the next story beat a physical destination.
    AddBox(TEXT("SafehouseWorkbenchTop"), FVector(18550.0f, 0.0f, 130.0f),
        FVector(300.0f, 720.0f, 30.0f), FLinearColor(0.30f, 0.20f, 0.13f));
    for (int32 LegX : {18425, 18675})
    {
        for (int32 LegY : {-315, 315})
        {
            AddBox(TEXT("SafehouseWorkbenchLeg"), FVector(LegX, LegY, 62.0f),
                FVector(42.0f, 42.0f, 124.0f), FLinearColor(0.16f, 0.12f, 0.09f));
        }
    }
    AddBox(TEXT("SafehouseMissionBoard"), FVector(18838.0f, 0.0f, 390.0f),
        FVector(22.0f, 700.0f, 390.0f), FLinearColor(0.10f, 0.14f, 0.16f), false);
    AddBox(TEXT("SafehouseBoardMarkerA"), FVector(18822.0f, -210.0f, 430.0f),
        FVector(10.0f, 180.0f, 14.0f), FLinearColor(0.86f, 0.55f, 0.20f), false);
    AddBox(TEXT("SafehouseBoardMarkerB"), FVector(18822.0f, 80.0f, 350.0f),
        FVector(10.0f, 230.0f, 14.0f), FLinearColor(0.68f, 0.76f, 0.78f), false);
    AddBox(TEXT("SafehouseWorkbenchMarker"), FVector(18280.0f, 0.0f, 7.0f),
        FVector(90.0f, 520.0f, 8.0f), FLinearColor(0.90f, 0.73f, 0.35f), false);
    AddBox(TEXT("SafehouseLaptopScreen"), FVector(18550.0f, -130.0f, 174.0f),
        FVector(12.0f, 150.0f, 92.0f), FLinearColor(0.08f, 0.20f, 0.24f), false);
    AddBox(TEXT("SafehouseLaptopKeyboard"), FVector(18550.0f, -290.0f, 145.0f),
        FVector(112.0f, 180.0f, 12.0f), FLinearColor(0.12f, 0.14f, 0.16f), false);
    AddBox(TEXT("SafehouseLaptopScreenGlow"), FVector(18543.0f, -130.0f, 174.0f),
        FVector(4.0f, 116.0f, 62.0f), FLinearColor(0.12f, 0.58f, 0.58f), false);

    // Dock access branches off the city junction and opens into a small container yard.
    AddBox(TEXT("DockAccessJunction"), FVector(8700.0f, 1250.0f, -3.0f),
        FVector(2600.0f, 1400.0f, 16.0f), FLinearColor(0.10f, 0.12f, 0.13f), false);
    AddBox(TEXT("DockAccessRoad"), FVector(9500.0f, 2700.0f, -3.0f),
        FVector(1300.0f, 3000.0f, 16.0f), FLinearColor(0.095f, 0.11f, 0.12f), false);
    AddBox(TEXT("DockContainerYard"), FVector(9500.0f, 4250.0f, -4.0f),
        FVector(2600.0f, 1800.0f, 18.0f), FLinearColor(0.18f, 0.20f, 0.20f), false);

    AddBox(TEXT("DockWarehouseBody"), FVector(9500.0f, 5850.0f, 470.0f),
        FVector(1800.0f, 300.0f, 940.0f), FLinearColor(0.25f, 0.28f, 0.29f));
    AddBox(TEXT("DockWarehouseRoof"), FVector(9500.0f, 5850.0f, 950.0f),
        FVector(1880.0f, 360.0f, 40.0f), FLinearColor(0.12f, 0.15f, 0.17f), false);
    AddBox(TEXT("DockWarehouseDoor"), FVector(9500.0f, 5688.0f, 300.0f),
        FVector(620.0f, 18.0f, 600.0f), FLinearColor(0.12f, 0.16f, 0.18f), false);

    AddBox(TEXT("DockContainerWest"), FVector(8500.0f, 4800.0f, 260.0f),
        FVector(620.0f, 300.0f, 520.0f), FLinearColor(0.12f, 0.26f, 0.31f));
    AddBox(TEXT("DockContainerCenter"), FVector(9500.0f, 4950.0f, 260.0f),
        FVector(620.0f, 300.0f, 520.0f), FLinearColor(0.31f, 0.22f, 0.14f));
    AddBox(TEXT("DockContainerEast"), FVector(10600.0f, 4800.0f, 260.0f),
        FVector(620.0f, 300.0f, 520.0f), FLinearColor(0.16f, 0.29f, 0.22f));

    AddBox(TEXT("DockEvidenceCrate"), FVector(10150.0f, 4350.0f, 100.0f),
        FVector(260.0f, 240.0f, 200.0f), FLinearColor(0.34f, 0.25f, 0.16f));
    DockEvidenceItem = AddBox(TEXT("DockEvidencePhone"), FVector(10150.0f, 4350.0f, 215.0f),
        FVector(62.0f, 38.0f, 18.0f), FLinearColor(0.08f, 0.52f, 0.48f), false);

    // Northline stakeout set: a marked freight truck, loading pallets and a low observation wall.
    AddBox(TEXT("NorthlineTruckBody"), FVector(10800.0f, 4700.0f, 92.0f),
        FVector(720.0f, 245.0f, 150.0f), FLinearColor(0.10f, 0.20f, 0.29f));
    AddBox(TEXT("NorthlineTruckCab"), FVector(11180.0f, 4700.0f, 150.0f),
        FVector(220.0f, 235.0f, 210.0f), FLinearColor(0.16f, 0.25f, 0.32f));
    AddBox(TEXT("NorthlineTruckCargo"), FVector(10550.0f, 4700.0f, 185.0f),
        FVector(430.0f, 230.0f, 205.0f), FLinearColor(0.20f, 0.24f, 0.27f));
    AddBox(TEXT("NorthlineTruckMarking"), FVector(10550.0f, 4580.0f, 195.0f),
        FVector(230.0f, 8.0f, 58.0f), FLinearColor(0.78f, 0.66f, 0.28f), false);
    for (int32 Pallet = 0; Pallet < 4; ++Pallet)
    {
        AddBox(TEXT("NorthlineCargoPallet"), FVector(10150.0f + Pallet * 170.0f, 4920.0f, 38.0f),
            FVector(125.0f, 110.0f, 76.0f), FLinearColor(0.36f, 0.23f, 0.12f));
    }
    AddBox(TEXT("NorthlineLookoutWall"), FVector(8500.0f, 3900.0f, 68.0f),
        FVector(420.0f, 85.0f, 136.0f), FLinearColor(0.25f, 0.27f, 0.25f));
    AddBox(TEXT("NorthlineSideGateMarker"), FVector(11600.0f, 4300.0f, 18.0f),
        FVector(180.0f, 26.0f, 36.0f), FLinearColor(0.76f, 0.60f, 0.20f), false);
    AddBox(TEXT("NorthlineFenceGapMarker"), FVector(9000.0f, 5000.0f, 18.0f),
        FVector(180.0f, 26.0f, 36.0f), FLinearColor(0.24f, 0.52f, 0.34f), false);
    AddBox(TEXT("DockYardLampPole"), FVector(10900.0f, 4100.0f, 260.0f),
        FVector(24.0f, 24.0f, 520.0f), FLinearColor(0.13f, 0.15f, 0.17f), false);
    AddBox(TEXT("DockYardLampHead"), FVector(10900.0f, 4100.0f, 525.0f),
        FVector(130.0f, 90.0f, 30.0f), FLinearColor(0.85f, 0.72f, 0.45f), false);
    // Franklin's first city job: a small recovery yard with a service bay and a marked coupe slot.
    AddBox(TEXT("RepoLotAsphalt"), FVector(13700.0f, -2920.0f, -5.0f),
        FVector(3000.0f, 1850.0f, 18.0f), FLinearColor(0.12f, 0.14f, 0.15f), false);
    AddBox(TEXT("RepoLotAccessLane"), FVector(14600.0f, -1880.0f, -5.0f),
        FVector(1050.0f, 2200.0f, 18.0f), FLinearColor(0.10f, 0.12f, 0.13f), false);
    AddBox(TEXT("RepoServiceBayWall"), FVector(13700.0f, -3890.0f, 370.0f),
        FVector(2500.0f, 120.0f, 740.0f), FLinearColor(0.22f, 0.26f, 0.28f));
    AddBox(TEXT("RepoServiceBayRoof"), FVector(13700.0f, -3260.0f, 770.0f),
        FVector(2500.0f, 1200.0f, 90.0f), FLinearColor(0.12f, 0.15f, 0.18f));
    AddBox(TEXT("RepoOfficeFront"), FVector(12450.0f, -3280.0f, 220.0f),
        FVector(110.0f, 900.0f, 440.0f), FLinearColor(0.25f, 0.28f, 0.29f));
    AddBox(TEXT("RepoOfficeSide"), FVector(12820.0f, -2850.0f, 220.0f),
        FVector(850.0f, 110.0f, 440.0f), FLinearColor(0.25f, 0.28f, 0.29f));
    AddBox(TEXT("RepoOfficeWindow"), FVector(12400.0f, -3060.0f, 280.0f),
        FVector(18.0f, 250.0f, 150.0f), FLinearColor(0.12f, 0.29f, 0.36f), false);
    AddBox(TEXT("RepoOfficeDoor"), FVector(12400.0f, -3540.0f, 150.0f),
        FVector(22.0f, 115.0f, 300.0f), FLinearColor(0.08f, 0.12f, 0.15f), false);
    AddBox(TEXT("RepoCounter"), FVector(12650.0f, -2600.0f, 115.0f),
        FVector(360.0f, 170.0f, 230.0f), FLinearColor(0.29f, 0.19f, 0.12f));
    AddBox(TEXT("RepoCounterTop"), FVector(12650.0f, -2600.0f, 238.0f),
        FVector(390.0f, 190.0f, 16.0f), FLinearColor(0.54f, 0.48f, 0.38f), false);
    RepoKeysProp = AddBox(TEXT("RepoKeyFob"), FVector(12820.0f, -2600.0f, 260.0f),
        FVector(38.0f, 25.0f, 12.0f), FLinearColor(0.88f, 0.68f, 0.22f), false);
    if (RepoKeysProp) RepoKeysProp->SetVisibility(false, true);

    for (int32 FenceX : {13000, 14250, 15150, 15800})
    {
        AddBox(TEXT("RepoFencePost"), FVector(FenceX, -2020.0f, 125.0f),
            FVector(28.0f, 28.0f, 250.0f), FLinearColor(0.16f, 0.19f, 0.20f), false);
    }
    AddBox(TEXT("RepoFenceNorthWest"), FVector(13650.0f, -2020.0f, 120.0f),
        FVector(1250.0f, 16.0f, 190.0f), FLinearColor(0.30f, 0.34f, 0.35f), false);
    AddBox(TEXT("RepoFenceNorthEast"), FVector(15475.0f, -2020.0f, 120.0f),
        FVector(650.0f, 16.0f, 190.0f), FLinearColor(0.30f, 0.34f, 0.35f), false);
    AddBox(TEXT("RepoLiftColumnA"), FVector(13500.0f, -3510.0f, 185.0f),
        FVector(70.0f, 70.0f, 370.0f), FLinearColor(0.77f, 0.28f, 0.08f));
    AddBox(TEXT("RepoLiftColumnB"), FVector(13900.0f, -3510.0f, 185.0f),
        FVector(70.0f, 70.0f, 370.0f), FLinearColor(0.77f, 0.28f, 0.08f));
    AddBox(TEXT("RepoLiftArm"), FVector(13700.0f, -3510.0f, 210.0f),
        FVector(500.0f, 90.0f, 24.0f), FLinearColor(0.78f, 0.31f, 0.08f), false);

    for (int32 Drum = 0; Drum < 3; ++Drum)
    {
        const FVector DrumLocation(15100.0f + Drum * 155.0f, -3650.0f, 78.0f);
        if (RecoveryOilDrumMesh)
        {
            AddPropMesh(TEXT("RepoOilDrumImported"), RecoveryOilDrumMesh, DrumLocation, FVector(1.0f), false);
        }
        else
        {
            AddBox(TEXT("RepoOilDrumFallback"), DrumLocation, FVector(95.0f, 95.0f, 156.0f),
                Drum == 1 ? FLinearColor(0.54f, 0.14f, 0.09f) : FLinearColor(0.18f, 0.27f, 0.30f));
        }
    }

    if (RecoveryTireStackMesh)
        AddPropMesh(TEXT("RepoTireStackImported"), RecoveryTireStackMesh, FVector(14900.0f, -3400.0f, 58.0f), FVector(1.0f), false);
    if (RecoveryToolChestMesh)
        AddPropMesh(TEXT("RepoToolChestImported"), RecoveryToolChestMesh, FVector(13150.0f, -2600.0f, 60.0f), FVector(1.0f), false);
    if (RecoveryYardSignMesh)
        AddPropMesh(TEXT("RepoYardSignImported"), RecoveryYardSignMesh, FVector(14750.0f, -2040.0f, 360.0f), FVector(1.0f), false);
    if (RecoveryPalletMesh)
        AddPropMesh(TEXT("RepoPalletImported"), RecoveryPalletMesh, FVector(15000.0f, -3180.0f, 25.0f), FVector(1.0f), false);
    AddBox(TEXT("RepoYardSign"), FVector(14750.0f, -2040.0f, 360.0f),
        FVector(700.0f, 34.0f, 150.0f), FLinearColor(0.13f, 0.20f, 0.26f), false);
    AddBox(TEXT("RepoYardSignStripe"), FVector(14750.0f, -2060.0f, 360.0f),
        FVector(520.0f, 8.0f, 14.0f), FLinearColor(0.86f, 0.62f, 0.23f), false);
    AddBox(TEXT("RepoCoupeParkingMarker"), FVector(14100.0f, -2920.0f, 8.0f),
        FVector(620.0f, 18.0f, 8.0f), FLinearColor(0.87f, 0.68f, 0.24f), false);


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
    AddBox(TEXT("TellerCounterL"), FVector(-690, 650, 105), FVector(650, 150, 210), FLinearColor(0.25f, 0.18f, 0.13f));
    AddBox(TEXT("TellerCounterR"), FVector(250, 650, 105), FVector(720, 150, 210), FLinearColor(0.27f, 0.19f, 0.14f));
    AddBox(TEXT("TellerMarbleTopL"), FVector(-690, 650, 218), FVector(680, 170, 22), FLinearColor(0.72f, 0.69f, 0.61f), false);
    AddBox(TEXT("TellerMarbleTopR"), FVector(250, 650, 218), FVector(750, 170, 22), FLinearColor(0.72f, 0.69f, 0.61f), false);

    for (int32 X : {-980, -520, -60, 400})
    {
        AddBox(TEXT("TellerGlass"), FVector(X, 650, 365), FVector(8, 156, 270), FLinearColor(0.35f, 0.62f, 0.70f), false);
        AddBox(TEXT("TellerMonitor"), FVector(X, 520, 265), FVector(88, 18, 65), FLinearColor(0.08f, 0.15f, 0.20f), false);
    }

    for (int32 X : {-1080, 1080})
    {
        AddBox(TEXT("ATMBody"), FVector(X, -720, 120), FVector(115, 80, 240), FLinearColor(0.08f, 0.12f, 0.15f));
        AddBox(TEXT("ATMDisplay"), FVector(X, -765, 170), FVector(80, 8, 58), FLinearColor(0.21f, 0.55f, 0.63f), false);
    }

    for (int32 X : {-1000, 1000})
    {
        AddBox(TEXT("WaitingBenchSeat"), FVector(X, -250, 50), FVector(390, 125, 70), FLinearColor(0.12f, 0.15f, 0.18f));
        AddBox(TEXT("WaitingBenchBack"), FVector(X, -315, 145), FVector(390, 35, 180), FLinearColor(0.09f, 0.12f, 0.15f));
    }

    for (int32 X : {-1180, 1180})
    {
        AddBox(TEXT("LobbyColumn"), FVector(X, 500, 290), FVector(125, 125, 580), FLinearColor(0.65f, 0.62f, 0.55f));
    }

    for (int32 Y : {-1200, -400, 400, 1200})
    {
        AddBox(TEXT("CeilingLight"), FVector(0, Y, 585), FVector(650, 280, 20), FLinearColor(0.95f, 0.86f, 0.66f), false);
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
    AddBox(TEXT("VaultFrame"), FVector(-720, 1585, 235), FVector(520, 32, 560), FLinearColor(0.18f, 0.20f, 0.22f), false);

    AddBox(TEXT("VaultShelf"), FVector(-720, 1660, 120), FVector(640, 110, 30), FLinearColor(0.27f, 0.22f, 0.16f));
    CashPile = AddBox(TEXT("CashBundles"), FVector(-720, 1630, 175), FVector(420, 70, 95), FLinearColor(0.23f, 0.45f, 0.27f), false);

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
    if (BackupPoliceCar) BackupPoliceCar->Deactivate();

    // Roadwork blockers are temporary chase gameplay and must not obstruct later free driving.
    for (UStaticMeshComponent* Barrier : ChaseBlockingBarriers)
    {
        if (Barrier)
        {
            Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Barrier->SetVisibility(false, true);
        }
    }
    ChaseBlockingBarriers.Reset();
    // Brad remains at the rear exit where the crew last saw him; do not teleport him to the safehouse.
    if (Brad)
    {
        Brad->SetDowned(true);
    }

    SetBeat(
        EPrologueBeat::Complete,
        TEXT("ПРОЛОГ ЗАВЕРШЁН — ФУРГОН СПРЯТАН"),
        TEXT("Майкл и Тревор спрятали фургон. Брэд не вернулся с места ограбления."));
}
