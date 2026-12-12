#include "UI/MoMUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/ButtonSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Styling/CoreStyle.h"

namespace MoMUI
{
const FLinearColor Gold(1.0f, 0.78f, 0.32f);
const FLinearColor Ivory(1.0f, 0.96f, 0.86f);
const FLinearColor PanelDark(0.02f, 0.025f, 0.05f, 0.92f);
const FLinearColor Selected(0.10f, 0.75f, 0.25f);
const FLinearColor Unselected(0.75f, 0.10f, 0.08f);

UTexture2D* Tex(const FString& Name)
{
	const FString Path = FString::Printf(TEXT("/Game/MoM/UI/T_%s.T_%s"), *Name, *Name);
	return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

FSlateFontInfo Font(int32 Size, bool bBold)
{
	// Optional Arabic font (e.g. Cairo / Amiri / Noto Naskh Arabic) imported as a Font asset.
	// Without it the engine's default font is used; it includes an Arabic fallback.
	static TWeakObjectPtr<UFont> Arabic = LoadObject<UFont>(nullptr, TEXT("/Game/MoM/UI/Fonts/F_MoM_Arabic.F_MoM_Arabic"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Arabic.IsValid())
	{
		return FSlateFontInfo(Arabic.Get(), Size, bBold ? TEXT("Bold") : TEXT("Regular"));
	}
	return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
}

FSlateBrush Brush(UTexture2D* Texture, FVector2D Size, FLinearColor Tint)
{
	FSlateBrush B;
	B.SetResourceObject(Texture);
	B.ImageSize = Size;
	B.DrawAs = ESlateBrushDrawType::Image;
	B.TintColor = FSlateColor(Tint);
	return B;
}

FSlateBrush ColorBrush(FLinearColor Color, float Radius, FLinearColor Outline)
{
	FSlateBrush B;
	B.DrawAs = ESlateBrushDrawType::RoundedBox;
	B.TintColor = FSlateColor(Color);
	B.OutlineSettings = FSlateBrushOutlineSettings(Radius, FSlateColor(Outline), Outline.A > 0.f ? 2.f : 0.f);
	B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	return B;
}

UTextBlock* Text(UWidgetTree* Tree, const FString& Str, int32 Size, FLinearColor Color)
{
	UTextBlock* T = Tree->ConstructWidget<UTextBlock>();
	T->SetText(FText::FromString(Str));
	T->SetFont(Font(Size));
	T->SetColorAndOpacity(FSlateColor(Color));
	T->SetShadowOffset(FVector2D(1.5f, 1.5f));
	T->SetShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.85f));
	T->SetJustification(ETextJustify::Center);
	return T;
}

UImage* Image(UWidgetTree* Tree, const FString& TexName, FVector2D Size)
{
	UImage* I = Tree->ConstructWidget<UImage>();
	if (UTexture2D* T = Tex(TexName)) { I->SetBrush(Brush(T, Size)); }
	else { I->SetBrush(ColorBrush(FLinearColor(0.1f, 0.1f, 0.15f, 0.6f))); I->SetDesiredSizeOverride(Size); }
	return I;
}

static void StyleButton(UMoMButton* Btn, const FSlateBrush& Normal)
{
	FButtonStyle Style;
	Style.SetNormal(Normal);
	FSlateBrush Hover = Normal;  Hover.TintColor = FSlateColor(FLinearColor(1.25f, 1.15f, 0.9f));
	FSlateBrush Press = Normal;  Press.TintColor = FSlateColor(FLinearColor(0.7f, 0.65f, 0.55f));
	Style.SetHovered(Hover);
	Style.SetPressed(Press);
	Style.SetNormalPadding(FMargin(0));
	Style.SetPressedPadding(FMargin(0, 2, 0, 0));
	Btn->SetStyle(Style);
}

UMoMButton* ImageButton(UWidgetTree* Tree, FName Id, const FString& TexName, FVector2D Size)
{
	UMoMButton* Btn = Tree->ConstructWidget<UMoMButton>();
	UTexture2D* T = Tex(TexName);
	StyleButton(Btn, T ? Brush(T, Size) : ColorBrush(PanelDark, Size.Y * 0.5f, Gold));
	Btn->InitMoM(Id);
	Btn->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return Btn;
}

UMoMButton* TextButton(UWidgetTree* Tree, FName Id, const FString& Label, int32 FontSize, FVector2D MinSize)
{
	UMoMButton* Btn = Tree->ConstructWidget<UMoMButton>();
	UTexture2D* Bar = Tex(TEXT("bar_blue"));
	StyleButton(Btn, Bar ? Brush(Bar, MinSize) : ColorBrush(FLinearColor(0.05f, 0.12f, 0.35f, 0.95f), 12.f, Gold));
	USizeBox* Box = Tree->ConstructWidget<USizeBox>();
	Box->SetMinDesiredWidth(MinSize.X);
	Box->SetMinDesiredHeight(MinSize.Y);
	UTextBlock* T = Text(Tree, Label, FontSize, Ivory);
	Box->AddChild(T);
	if (UButtonSlot* S = Cast<UButtonSlot>(Btn->AddChild(Box)))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(16, 6));
	}
	Btn->InitMoM(Id);
	Btn->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return Btn;
}
}

// ---------------- UMoMButton ----------------

void UMoMButton::InitMoM(FName InId, EMoMUISound InClickSound)
{
	Id = InId;
	ClickSound = InClickSound;
	OnClicked.AddUniqueDynamic(this, &UMoMButton::HandleClicked);
	OnHovered.AddUniqueDynamic(this, &UMoMButton::HandleHovered);
	OnUnhovered.AddUniqueDynamic(this, &UMoMButton::HandleUnhovered);
	SetCursor(EMouseCursor::Hand);   // shows the "grab" cursor of the current set
}

void UMoMButton::SetSelected(bool bSelected)
{
	SetBackgroundColor(bSelected ? MoMUI::Selected : MoMUI::Unselected);
}

void UMoMButton::HandleClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMoMAudioSubsystem* A = GI->GetSubsystem<UMoMAudioSubsystem>()) { A->PlayUI(ClickSound); }
	}
	OnMoMClicked.Broadcast(Id);
}

void UMoMButton::HandleHovered()
{
	SetRenderScale(FVector2D(1.06f, 1.06f));
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMoMAudioSubsystem* A = GI->GetSubsystem<UMoMAudioSubsystem>()) { A->PlayUI(EMoMUISound::Hover); }
	}
}

void UMoMButton::HandleUnhovered()
{
	SetRenderScale(FVector2D(1.f, 1.f));
}
