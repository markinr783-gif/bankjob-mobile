#include "HeistHUD.h"

#include "HeistGameMode.h"
#include "HeistCharacter.h"
#include "GameFramework/PlayerController.h"
#include "BankPrologueDirector.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void AHeistHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;

    const ABadThefAutoGameMode* GM = Cast<ABadThefAutoGameMode>(GetWorld()->GetAuthGameMode());
    if (!GM) return;

    UFont* Font = GEngine->GetLargeFont();
    const FLinearColor Gold(0.91f, 0.72f, 0.34f, 1.0f);
    const FLinearColor White(0.93f, 0.95f, 0.98f, 1.0f);

    FCanvasTextItem Title(FVector2D(38.0f, 32.0f), FText::FromString(TEXT("BAD THEF AUTO / КАМПАНИЯ")), Font, Gold);
    Title.Scale = FVector2D(1.0f, 1.0f);
    Canvas->DrawItem(Title);

    FCanvasTextItem Objective(FVector2D(38.0f, 72.0f), FText::FromString(GM->GetObjective()), Font, White);
    Objective.Scale = FVector2D(0.8f, 0.8f);
    Canvas->DrawItem(Objective);

    FCanvasTextItem Hint(FVector2D(38.0f, 110.0f), FText::FromString(GM->GetHint()), GEngine->GetSmallFont(), White);
    Hint.Scale = FVector2D(1.0f, 1.0f);
    Canvas->DrawItem(Hint);

    if (const ABankPrologueDirector* Director = GM->GetDirector())
    {
        const FString WaypointStatus = Director->GetWaypointStatus();
        if (!WaypointStatus.IsEmpty())
        {
            FCanvasTextItem Waypoint(
                FVector2D(38.0f, 148.0f),
                FText::FromString(WaypointStatus),
                GEngine->GetSmallFont(),
                Gold);
            Waypoint.Scale = FVector2D(1.1f, 1.1f);
            Canvas->DrawItem(Waypoint);
        }
    }

    if (PlayerOwner)
    {
        if (const AHeistCharacter* ActiveCharacter = Cast<AHeistCharacter>(PlayerOwner->GetPawn()))
        {
            const FString HealthLabel = FString::Printf(
                TEXT("ЗДОРОВЬЕ  %.0f / %.0f"),
                ActiveCharacter->GetHealth(),
                ActiveCharacter->GetMaxHealth());
            FCanvasTextItem HealthItem(
                FVector2D(38.0f, 184.0f),
                FText::FromString(HealthLabel),
                GEngine->GetSmallFont(),
                White);
            HealthItem.Scale = FVector2D(1.15f, 1.15f);
            Canvas->DrawItem(HealthItem);

            const FString AmmoLabel = FString::Printf(
                TEXT("ПАТРОНЫ  %d / %d"),
                ActiveCharacter->GetAmmoInMagazine(),
                ActiveCharacter->GetReserveAmmo());
            FCanvasTextItem AmmoItem(
                FVector2D(38.0f, 216.0f),
                FText::FromString(AmmoLabel),
                GEngine->GetSmallFont(),
                White);
            AmmoItem.Scale = FVector2D(1.15f, 1.15f);
            Canvas->DrawItem(AmmoItem);
        }
    }

    FCanvasTextItem ActiveHero(
        FVector2D(Canvas->ClipX - 240.0f, 34.0f),
        FText::FromString(GM->GetActiveHeroLabel()),
        Font,
        Gold);
    ActiveHero.Scale = FVector2D(0.9f, 0.9f);
    Canvas->DrawItem(ActiveHero);
}
