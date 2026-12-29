#include "HeistTouchWidget.h"

#include "HeistCharacter.h"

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

    AddControlButton(TEXT("InteractButton"), FText::FromString(TEXT("ДЕЙСТВИЕ")),
        FVector2D(-18.0f, -282.0f), FLinearColor(0.10f, 0.19f, 0.28f, 0.92f))
        ->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnInteractClicked);

    AddControlButton(TEXT("FireButton"), FText::FromString(TEXT("ДЕЙСТВИЕ ТРЕВОРА")),
        FVector2D(-172.0f, -282.0f), FLinearColor(0.48f, 0.10f, 0.10f, 0.94f))
        ->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnFireClicked);

    AddControlButton(TEXT("SwitchButton"), FText::FromString(TEXT("СМЕНА")),
        FVector2D(-18.0f, -210.0f), FLinearColor(0.18f, 0.20f, 0.25f, 0.92f))
        ->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnSwitchClicked);

    AddControlButton(TEXT("SprintButton"), FText::FromString(TEXT("БЕГ")),
        FVector2D(-172.0f, -210.0f), FLinearColor(0.10f, 0.31f, 0.20f, 0.94f))
        ->OnClicked.AddDynamic(this, &UHeistTouchWidget::OnSprintClicked);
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
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchInteract();
}

void UHeistTouchWidget::OnFireClicked()
{
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchFire();
}

void UHeistTouchWidget::OnSwitchClicked()
{
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchSwitchHero();
}

void UHeistTouchWidget::OnSprintClicked()
{
    if (AHeistCharacter* Character = GetControlledHeistCharacter()) Character->TouchSprint();
}
