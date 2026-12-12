#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Audio/MoMAudioSubsystem.h"
#include "MoMUI.generated.h"

class UTextBlock;
class UImage;
class UTexture2D;
class UWidgetTree;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMoMButtonClicked, FName /*Id*/);

/**
 * Button with an id, click/hover sounds (BUTTON.wav), hover glow+scale and a selected state
 * that turns green (selected) / red (not selected) as the PPTX asks ("يتم تغير اللون من الأحمر إلى الأخضر").
 */
UCLASS()
class MOMKING_API UMoMButton : public UButton
{
	GENERATED_BODY()
public:
	void InitMoM(FName InId, EMoMUISound InClickSound = EMoMUISound::Click);
	void SetSelected(bool bSelected);

	FName Id;
	EMoMUISound ClickSound = EMoMUISound::Click;
	FOnMoMButtonClicked OnMoMClicked;

private:
	UFUNCTION() void HandleClicked();
	UFUNCTION() void HandleHovered();
	UFUNCTION() void HandleUnhovered();
};

/** Helpers to build UMG trees in C++ (so the menus work right after import, no WBP needed). */
namespace MoMUI
{
	/** Palette taken from the PPTX mockups */
	extern MOMKING_API const FLinearColor Gold;
	extern MOMKING_API const FLinearColor Ivory;
	extern MOMKING_API const FLinearColor PanelDark;
	extern MOMKING_API const FLinearColor Selected;   // green
	extern MOMKING_API const FLinearColor Unselected; // red

	/** /Game/MoM/UI/T_<name> imported by mom_import_assets.py (e.g. "icon_settings"). */
	MOMKING_API UTexture2D* Tex(const FString& Name);
	MOMKING_API FSlateFontInfo Font(int32 Size, bool bBold = true);
	MOMKING_API FSlateBrush Brush(UTexture2D* Texture, FVector2D Size, FLinearColor Tint = FLinearColor::White);
	MOMKING_API FSlateBrush ColorBrush(FLinearColor Color, float Radius = 10.f, FLinearColor Outline = FLinearColor::Transparent);

	MOMKING_API UTextBlock* Text(UWidgetTree* Tree, const FString& Str, int32 Size, FLinearColor Color = FLinearColor::White);
	MOMKING_API UImage* Image(UWidgetTree* Tree, const FString& TexName, FVector2D Size);

	/** Button whose picture is a texture (falls back to a gold-edged panel if the texture is missing). */
	MOMKING_API UMoMButton* ImageButton(UWidgetTree* Tree, FName Id, const FString& TexName, FVector2D Size);
	/** Panel-style button with a text label. */
	MOMKING_API UMoMButton* TextButton(UWidgetTree* Tree, FName Id, const FString& Label, int32 FontSize = 22, FVector2D MinSize = FVector2D(220, 56));
}
