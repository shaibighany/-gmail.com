#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MoMMainMenuWidget.generated.h"

class UImage;
class UTextBlock;
class UMoMButton;
class UMediaPlayer;
class UMediaTexture;

/**
 * الواجهة الرئيسية (from the PPTX mockups):
 *  - animated castle background (Content/Movies/menu-bg.mp4, falls back to T_menu_bg)
 *  - KING logo, Groupy Games logo
 *  - right column: مغامرات، لعبة فردية، لعب مع الأصدقاء، لعب مع العالم، فتح لعبة محفوظة، خروج اللعبة
 *  - top row icons: settings, music on/off, language, help, add friend, messages, shop, tournament, updates
 * The whole tree is built in C++ so it shows up with no Widget Blueprint work.
 * You can still subclass it in a WBP and restyle.
 */
UCLASS()
class MOMKING_API UMoMMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Level opened by مغامرات / لعبة فردية */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM") FName BattleLevel = TEXT("L_Battle");

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

private:
	void BuildTree();
	void OnButton(FName Id);
	void ShowToast(const FString& Msg);
	void RefreshMusicIcon();

	UPROPERTY(Transient) TObjectPtr<UImage> Background;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Toast;
	UPROPERTY(Transient) TObjectPtr<UMoMButton> MusicButton;
	UPROPERTY(Transient) TObjectPtr<UImage> MusicOffMark;
	UPROPERTY(Transient) TObjectPtr<UMediaPlayer> MediaPlayer;
	UPROPERTY(Transient) TObjectPtr<UMediaTexture> MediaTexture;
	FTimerHandle ToastTimer;
};
