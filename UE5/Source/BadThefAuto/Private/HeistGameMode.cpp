#include "HeistGameMode.h"

#include "BankPrologueDirector.h"
#include "HeistHUD.h"
#include "HeistTouchWidget.h"

#include "Blueprint/UserWidget.h"
#include "HAL/Platform.h"

#include "GameFramework/PlayerController.h"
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

    AHeistCharacter* Current = Cast<AHeistCharacter>(PC->GetPawn());
    if (!Current) return;

    PossessRole(Current->GetRole() == EHeistRole::Michael
        ? EHeistRole::Trevor
        : EHeistRole::Michael);
}

void ABadThefAutoGameMode::PossessRole(EHeistRole Role)
{
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC) return;

    if (Role == EHeistRole::Michael && Michael)
    {
        PC->Possess(Michael);
        Michael->SetFollowTarget(nullptr);
        if (Trevor) Trevor->SetFollowTarget(Michael);
    }
    else if (Role == EHeistRole::Trevor && Trevor)
    {
        PC->Possess(Trevor);
        Trevor->SetFollowTarget(nullptr);
        if (Michael) Michael->SetFollowTarget(Trevor);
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
    const AHeistCharacter* Active = PC ? Cast<AHeistCharacter>(PC->GetPawn()) : nullptr;
    if (!Active) return TEXT("НЕТ ПЕРСОНАЖА");

    switch (Active->GetRole())
    {
        case EHeistRole::Michael: return TEXT("МАЙКЛ");
        case EHeistRole::Trevor: return TEXT("ТРЕВОР");
        default: return TEXT("КОМАНДА");
    }
}
