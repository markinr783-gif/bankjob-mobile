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
    Franklin = SpawnCharacter(EHeistRole::Franklin, FVector(17600.0f, -1120.0f, 87.0f));
    if (Franklin)
    {
        Franklin->SetActorHiddenInGame(true);
        Franklin->SetActorEnableCollision(false);
    }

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

void ABadThefAutoGameMode::UnlockFranklin()
{
    if (bFranklinUnlocked || !Franklin) return;

    bFranklinUnlocked = true;
    Franklin->SetActorLocation(FVector(17600.0f, -1120.0f, 87.0f), false, nullptr, ETeleportType::TeleportPhysics);
    Franklin->SetActorRotation(FRotator(0.0f, 90.0f, 0.0f));
    Franklin->SetActorHiddenInGame(false);
    Franklin->SetActorEnableCollision(true);

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    AHeistCharacter* ActiveCharacter = PC ? Cast<AHeistCharacter>(PC->GetPawn()) : nullptr;
    if (ActiveCharacter && ActiveCharacter != Franklin)
    {
        Franklin->SetFollowTarget(ActiveCharacter);
    }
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

    // Cycle only the active protagonists. Brad and civilian roles remain story NPCs.
    AHeistCharacter* TargetHero = nullptr;
    if (Current == Michael) TargetHero = Trevor;
    else if (Current == Trevor) TargetHero = Franklin;
    else if (Current == Franklin) TargetHero = Michael;
    else return;

    auto IsAvailableHero = [](const AHeistCharacter* Hero)
    {
        return Hero && !Hero->IsActorHiddenInGame() &&
            Hero->GetPose() != EHeistPose::Down &&
            Hero->GetPose() != EHeistPose::Bound &&
            Hero->GetPose() != EHeistPose::Grappled;
    };

    for (int32 Attempt = 0; Attempt < 3; ++Attempt)
    {
        const bool bUnlocked = TargetHero != Franklin || bFranklinUnlocked;
        if (TargetHero && TargetHero != Current && bUnlocked && IsAvailableHero(TargetHero))
        {
            PossessRole(TargetHero->GetRole());
            return;
        }

        if (TargetHero == Michael) TargetHero = Trevor;
        else if (TargetHero == Trevor) TargetHero = Franklin;
        else TargetHero = Michael;
    }
}

void ABadThefAutoGameMode::EnterVan(AHeistCharacter* Driver)
{
    if (!Driver || !Van || VehicleDriver ||
        (Driver == Franklin && !bFranklinUnlocked)) return;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    VehicleDriver = Driver;
    Van->PrepareForDrive();
    Driver->SetFollowTarget(nullptr);
    Driver->GetCharacterMovement()->StopMovementImmediately();
    Driver->SetActorHiddenInGame(true);
    Driver->SetActorEnableCollision(false);

    // All unlocked, able crew members ride with the driver; incapacitated characters
    // are not silently revived or removed from the world.
    AHeistCharacter* Crew[] = { Michael, Trevor, Franklin };
    for (AHeistCharacter* CrewMember : Crew)
    {
        if (!CrewMember || CrewMember == Driver || CrewMember->IsActorHiddenInGame() ||
            CrewMember->GetPose() == EHeistPose::Down ||
            CrewMember->GetPose() == EHeistPose::Bound ||
            CrewMember->GetPose() == EHeistPose::Grappled)
        {
            continue;
        }

        CrewMember->SetFollowTarget(nullptr);
        CrewMember->GetCharacterMovement()->StopMovementImmediately();
        CrewMember->SetActorHiddenInGame(true);
        CrewMember->SetActorEnableCollision(false);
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
    const FRotator ExitRotation(0.0f, Van->GetActorRotation().Yaw, 0.0f);
    Driver->SetActorLocation(
        Van->GetActorLocation() - Van->GetActorForwardVector() * 265.0f
            + Van->GetActorRightVector() * 235.0f,
        false, nullptr, ETeleportType::TeleportPhysics);
    Driver->SetActorRotation(ExitRotation);
    Driver->SetActorHiddenInGame(false);
    Driver->SetActorEnableCollision(true);
    Driver->SetFollowTarget(nullptr);

    AHeistCharacter* Crew[] = { Michael, Trevor, Franklin };
    int32 CompanionIndex = 0;
    for (AHeistCharacter* CrewMember : Crew)
    {
        if (!CrewMember || CrewMember == Driver || !CrewMember->IsActorHiddenInGame() ||
            (CrewMember == Franklin && !bFranklinUnlocked))
        {
            continue;
        }

        const float SideOffset = CompanionIndex == 0 ? -235.0f : 235.0f;
        const float BackOffset = CompanionIndex < 2 ? 265.0f : 430.0f;
        const FVector CompanionLocation = Van->GetActorLocation()
            - Van->GetActorForwardVector() * BackOffset
            + Van->GetActorRightVector() * SideOffset;
        CrewMember->SetActorLocation(CompanionLocation, false, nullptr, ETeleportType::TeleportPhysics);
        CrewMember->SetActorRotation(ExitRotation);
        CrewMember->SetActorHiddenInGame(false);
        CrewMember->SetActorEnableCollision(true);
        CrewMember->SetFollowTarget(Driver);
        ++CompanionIndex;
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

    AHeistCharacter* TargetHero = nullptr;
    if (Role == EHeistRole::Michael && IsAvailableHero(Michael))
    {
        PC->Possess(Michael);
        TargetHero = Michael;
    }
    else if (Role == EHeistRole::Trevor && IsAvailableHero(Trevor))
    {
        PC->Possess(Trevor);
        TargetHero = Trevor;
    }
    else if (Role == EHeistRole::Franklin && bFranklinUnlocked && IsAvailableHero(Franklin))
    {
        PC->Possess(Franklin);
        TargetHero = Franklin;
    }

    if (!TargetHero) return;

    AHeistCharacter* Crew[] = { Michael, Trevor, Franklin };
    for (AHeistCharacter* CrewMember : Crew)
    {
        if (!CrewMember || CrewMember == TargetHero) continue;
        if (CrewMember == Franklin && !bFranklinUnlocked)
        {
            CrewMember->SetFollowTarget(nullptr);
            continue;
        }

        CrewMember->SetFollowTarget(IsAvailableHero(CrewMember) ? TargetHero : nullptr);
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
        case EHeistRole::Franklin: return TEXT("ФРАНКЛИН");
        default: return TEXT("КОМАНДА");
    }
}
