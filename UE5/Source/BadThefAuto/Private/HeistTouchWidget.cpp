#include "HeistTouchWidget.h"

#include "HeistCharacter.h"
#include "HeistVanPawn.h"

#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

void UHeistTouchWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (!WidgetTree) return;

    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TouchControlsRoot"));
    WidgetTree->RootWidget = Root;

    if (UButton* InteractButton = AddControlButton(TEXT("InteractButton"), FText::FromString(TEXT("ДЕЙСТВИЕ")),
        FVector2D(-18.0f, -282.0f), FLinearColor(0.10f, 0.19f, 0.28f, 0.92f)))
        InteractButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnInteractClicked);

    if (UButton* FireButton = AddControlButton(TEXT("FireButton"), FText::FromString(TEXT("ВЫСТРЕЛ")),
        FVector2D(-172.0f, -282.0f), FLinearColor(0.48f, 0.10f, 0.10f, 0.94f)))
        FireButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnFireClicked);

    if (UButton* SwitchButton = AddControlButton(TEXT("SwitchButton"), FText::FromString(TEXT("СМЕНА")),
        FVector2D(-18.0f, -210.0f), FLinearColor(0.18f, 0.20f, 0.25f, 0.92f)))
        SwitchButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnSwitchClicked);

    if (UButton* SprintButton = AddControlButton(TEXT("SprintButton"), FText::FromString(TEXT("БЕГ / ТУРБО")),
        FVector2D(-172.0f, -210.0f), FLinearColor(0.10f, 0.31f, 0.20f, 0.94f)))
        SprintButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnSprintClicked);

    if (UButton* BrakeButton = AddControlButton(TEXT("BrakeButton"), FText::FromString(TEXT("ТОРМОЗ")),
        FVector2D(-172.0f, -138.0f), FLinearColor(0.42f, 0.20f, 0.08f, 0.94f)))
        BrakeButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnBrakeClicked);

    if (UButton* ReloadButton = AddControlButton(TEXT("ReloadButton"), FText::FromString(TEXT("ПЕРЕЗАРЯДКА")),
        FVector2D(-18.0f, -138.0f), FLinearColor(0.16f, 0.24f, 0.34f, 0.94f)))
        ReloadButton->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnReloadClicked);
}

UButton* UHeistTouchWidget::AddControlButton(
    FName Name,
    const FText& Label,
    const FVector2D& Position,
    const FLinearColor& Color)
{
    UCanvasPanel* Root = Cast<UCanvasPanel>(WidgetTree ? WidgetTree->RootWidget : nullptr);
    if (!Root) return nullptr;

    UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
    Button->SetBackgroundColor(Color);

    UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Text->SetText(Label);
    Text->SetJustification(ETextJustify::Center);
    Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    Button->AddChild(Text);

    UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Button);
    Slot->SetAnchors(FAnchors(1.0f, 1.0f));
    Slot->SetAlignment(FVector2D(1.0f, 1.0f));
    Slot->SetPosition(Position);
    Slot->SetSize(FVector2D(150.0f, 60.0f));
    Slot->SetZOrder(20);
    return Button;
}

AHeistCharacter* UHeistTouchWidget::GetControlledHeistCharacter() const
{
    return Cast<AHeistCharacter>(GetOwningPlayerPawn());
}

void UHeistTouchWidget::OnInteractClicked()
{
    if (AHeistVanPawn* Van = Cast<AHeistVanPawn>(GetOwningPlayerPawn()))
    {
        Van->TouchInteract();
        return;
    }
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchInteract();
}

void UHeistTouchWidget::OnFireClicked()
{
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchFire();
}

void UHeistTouchWidget::OnSwitchClicked()
{
    if (AHeistVanPawn* Van = Cast<AHeistVanPawn>(GetOwningPlayerPawn()))
    {
        Van->TouchInteract();
        return;
    }
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchSwitchHero();
}

void UHeistTouchWidget::OnSprintClicked()
{
    if (AHeistVanPawn* Van = Cast<AHeistVanPawn>(GetOwningPlayerPawn()))
    {
        Van->TouchBoost();
        return;
    }
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchSprint();
}

void UHeistTouchWidget::OnReloadClicked()
{
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchReload();
}

void UHeistTouchWidget::OnBrakeClicked()
{
    if (AHeistVanPawn* Van = Cast<AHeistVanPawn>(GetOwningPlayerPawn()))
    {
        Van->TouchBrake();
    }
}
