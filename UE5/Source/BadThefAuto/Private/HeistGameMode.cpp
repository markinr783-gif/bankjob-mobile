#include "HeistGameMode.h"

#include "BankPrologueDirector.h"
#include "HeistHUD.h"
#include "HeistTouchWidget.h"
#include "HeistVanPawn.h"

#include "Blueprint/UserWidget.h"
#include "HAL/Platform.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ABadThefAutoGameMode::ABadThefAutoGameMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AHeistHUD::StaticClass();
}

void ABadThefAutoGameMode::BeginPlay()
{
    Super::BeginPlay();

    Director = GetWorld()->SpawnActor<ABankPrologueDirector>(
        ABankPrologueDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

    Michael = SpawnCharacter(EHeistRole::Michael, FVector(0.0f, -650.0f, 87.0f));
    Trevor = SpawnCharacter(EHeistRole::Trevor, FVector(-340.0f, -520.0f, 87.0f));
    Brad = SpawnCharacter(EHeistRole::Brad, FVector(-760.0f, -180.0f, 87.0f));

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        if (Michael)
        {
            PC->Possess(Michael);
            PC->SetControlRotation(FRotator(-8.0f, 90.0f, 0.0f));
        }
    }

    PossessRole(EHeistRole::Michael);

    if (Director)
    {
        Director->Initialize(Michael, Trevor, Brad);
    }

    Van = GetWorld()->SpawnActor<AHeistVanPawn>(
        AHeistVanPawn::StaticClass(),
        FVector(2500.0f, 0.0f, 87.0f),
        FRotator::ZeroRotator);

#if PLATFORM_ANDROID
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        UHeistTouchWidget* TouchUI = CreateWidget<UHeistTouchWidget>(PC, UHeistTouchWidget::StaticClass());
        if (TouchUI) TouchUI->AddToViewport(20);
        PC->bShowMouseCursor = false;
    }
#endif
}

AHeistCharacter* ABadThefAutoGameMode::SpawnCharacter(EHeistRole Role, const FVector& Location)
{
    AHeistCharacter* Character = GetWorld()->SpawnActor<AHeistCharacter>(
        AHeistCharacter::StaticClass(), Location, FRotator::ZeroRotator);
    if (Character)
    {
        Character->SetRole(Role);
        Character->SetActorRotation(FRotator(0.0f, 90.0f, 0.0f));
    }
    return Character;
}

void ABadThefAutoGameMode::SwitchHero()
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    if (Cast<AHeistVanPawn>(PC->GetPawn()))
    {
        ExitVan();
        return;
    }

    AHeistCharacter* Current = Cast<AHeistCharacter>(PC->GetPawn());
    if (!Current) return;

    // Only the two active crew members are switchable in the current story chapter.
    // Brad is a story NPC here and must not be selected while his prologue fate is unresolved.
    AHeistCharacter* TargetHero = nullptr;
    if (Current == Michael) TargetHero = Trevor;
    else if (Current == Trevor) TargetHero = Michael;
    else return;

    if (!TargetHero || TargetHero->IsActorHiddenInGame() ||
        TargetHero->GetPose() == EHeistPose::Down ||
        TargetHero->GetPose() == EHeistPose::Bound ||
        TargetHero->GetPose() == EHeistPose::Grappled)
    {
        return;
    }

    PossessRole(TargetHero->GetRole());
}

void ABadThefAutoGameMode::EnterVan(AHeistCharacter* Driver)
{
    if (!Driver || !Van || VehicleDriver) return;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    VehicleDriver = Driver;
    Van->PrepareForDrive();
    Driver->SetFollowTarget(nullptr);
    Driver->GetCharacterMovement()->StopMovementImmediately();
    Driver->SetActorHiddenInGame(true);
    Driver->SetActorEnableCollision(false);

    AHeistCharacter* Passenger = Driver == Michael ? Trevor : Michael;
    if (Passenger)
    {
        Passenger->SetFollowTarget(nullptr);
        Passenger->GetCharacterMovement()->StopMovementImmediately();
        Passenger->SetActorHiddenInGame(true);
        Passenger->SetActorEnableCollision(false);
    }

    PC->Possess(Van);
}

void ABadThefAutoGameMode::ExitVan()
{
    if (!Van || !VehicleDriver) return;
    // Signed velocity allowed exiting while reversing quickly. Check magnitude instead.
    if (FMath::Abs(Van->GetSpeedKmh()) > 8.0f) return;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    AHeistCharacter* Driver = VehicleDriver;
    const FVector ExitLocation = Van->GetActorLocation()
        - Van->GetActorForwardVector() * 265.0f
        + Van->GetActorRightVector() * 235.0f;

    const FVector PassengerLocation = Van->GetActorLocation()
        - Van->GetActorForwardVector() * 265.0f
        - Van->GetActorRightVector() * 235.0f;

    AHeistCharacter* Passenger = Driver == Michael ? Trevor : Michael;
    Driver->SetActorLocation(ExitLocation, false, nullptr, ETeleportType::TeleportPhysics);
    Driver->SetActorRotation(FRotator(0.0f, Van->GetActorRotation().Yaw, 0.0f));
    Driver->SetActorHiddenInGame(false);
    Driver->SetActorEnableCollision(true);
    Driver->SetDowned(false);
    Driver->SetFollowTarget(nullptr);

    if (Passenger)
    {
        Passenger->SetActorLocation(PassengerLocation, false, nullptr, ETeleportType::TeleportPhysics);
        Passenger->SetActorRotation(Driver->GetActorRotation());
        Passenger->SetActorHiddenInGame(false);
        Passenger->SetActorEnableCollision(true);
        Passenger->SetDowned(false);
        Passenger->SetFollowTarget(Driver);
    }

    PC->Possess(Driver);
    VehicleDriver = nullptr;
}

void ABadThefAutoGameMode::PossessRole(EHeistRole Role)
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    auto IsAvailableHero = [](const AHeistCharacter* Hero)
    {
        return Hero && !Hero->IsActorHiddenInGame() &&
            Hero->GetPose() != EHeistPose::Down &&
            Hero->GetPose() != EHeistPose::Bound &&
            Hero->GetPose() != EHeistPose::Grappled;
    };

    if (Role == EHeistRole::Michael && IsAvailableHero(Michael))
    {
        PC->Possess(Michael);
        Michael->SetFollowTarget(nullptr);
        if (Trevor && IsAvailableHero(Trevor)) Trevor->SetFollowTarget(Michael);
    }
    else if (Role == EHeistRole::Trevor && IsAvailableHero(Trevor))
    {
        PC->Possess(Trevor);
        Trevor->SetFollowTarget(nullptr);
        if (Michael && IsAvailableHero(Michael)) Michael->SetFollowTarget(Trevor);
    }
}

FString ABadThefAutoGameMode::GetObjective() const
{
    return Director ? Director->GetObjective() : TEXT("BAD THEF AUTO");
}

FString ABadThefAutoGameMode::GetHint() const
{
    return Director ? Director->GetHint() : TEXT("Ограбление начинается.");
}

FString ABadThefAutoGameMode::GetActiveHeroLabel() const
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (PC)
    {
        if (const AHeistVanPawn* ActiveVan = Cast<AHeistVanPawn>(PC->GetPawn()))
        {
            return FString::Printf(TEXT("ФУРГОН  %.0f км/ч"), ActiveVan->GetSpeedKmh());
        }
    }
    const AHeistCharacter* Active = PC ? Cast<AHeistCharacter>(PC->GetPawn()) : nullptr;
    if (!Active) return TEXT("НЕТ ПЕРСОНАЖА");

    switch (Active->GetRole())
    {
        case EHeistRole::Michael: return TEXT("МАЙКЛ");
        case EHeistRole::Trevor: return TEXT("ТРЕВОР");
        default: return TEXT("КОМАНДА");
    }
}
