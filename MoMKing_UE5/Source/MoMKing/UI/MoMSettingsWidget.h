#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputKeySelector.h"
#include "Settings/MoMTypes.h"
#include "MoMSettingsWidget.generated.h"

class UWidgetSwitcher;
class UTextBlock;
class USlider;
class UComboBoxString;
class UVerticalBox;
class UScrollBox;
class UMoMButton;

/** Key selector that knows which action/layout it edits. */
UCLASS()
class MOMKING_API UMoMKeySelector : public UInputKeySelector
{
	GENERATED_BODY()
public:
	void InitMoM(FName InAction, bool bInGamepad, UTextBlock* InLabel);
	FName Action;
	bool bGamepad = false;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StyledLabel;
private:
	UFUNCTION() void HandleKeySelected(FInputChord Chord);
};

/**
 * لوحة الإعدادات - built from "شرح أيكونة إعدادات اللعبة.pptx":
 *  page 0  لوحة الإعدادات: دقة الشاشة (SD/FHD/4K/8K), 3D عادي / تقنية النظارة, الضوء + الموسيقى + الأصوات (0-100),
 *          ضبط أداة اللعب, لقطات التصوير, أنواع النظارات, حفظ الإعدادات, نفس الإعدادات القديمة
 *  page 1  ضبط إعدادات أداة اللعب: لوحة المفاتيح والفأرة / يد التحكم (إكس بوكس / بلايستيشن) + remap list
 *  page 2  لوحة ضبط لقطات التصوير: 90 / 180 / 360 / مخصص (0-360)
 *  page 3  أنواع النظارات ثلاثية الأبعاد الآمنة (info)
 */
UCLASS()
class MOMKING_API UMoMSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildTree();
	UWidget* BuildMainPage();
	UWidget* BuildInputPage();
	UWidget* BuildCameraPage();
	UWidget* BuildGlassesPage();
	UWidget* SliderRow(const FString& Label, USlider*& OutSlider, UTextBlock*& OutValue, float Max);
	void RebuildKeyList();
	void RefreshFromSettings();
	void OnButton(FName Id);

	UFUNCTION() void OnResolutionChanged(FString Item, ESelectInfo::Type How);
	UFUNCTION() void OnBrightness(float V);
	UFUNCTION() void OnMusic(float V);
	UFUNCTION() void OnSfx(float V);
	UFUNCTION() void OnDepth(float V);
	UFUNCTION() void OnCustomAngle(float V);

	UPROPERTY(Transient) TObjectPtr<UWidgetSwitcher> Pages;
	UPROPERTY(Transient) TObjectPtr<UComboBoxString> ResolutionCombo;
	UPROPERTY(Transient) TObjectPtr<UMoMButton> BtnNormal3D;
	UPROPERTY(Transient) TObjectPtr<UMoMButton> BtnAnaglyph;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> AnaglyphOptions;
	UPROPERTY(Transient) TArray<TObjectPtr<UMoMButton>> StyleButtons;
	UPROPERTY(Transient) TObjectPtr<USlider> SliderBrightness;
	UPROPERTY(Transient) TObjectPtr<USlider> SliderMusic;
	UPROPERTY(Transient) TObjectPtr<USlider> SliderSfx;
	UPROPERTY(Transient) TObjectPtr<USlider> SliderDepth;
	UPROPERTY(Transient) TObjectPtr<USlider> SliderAngle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ValBrightness;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ValMusic;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ValSfx;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ValDepth;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ValAngle;
	UPROPERTY(Transient) TObjectPtr<UMoMButton> BtnKBM;
	UPROPERTY(Transient) TObjectPtr<UMoMButton> BtnPad;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> PadTypeText;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> KeyList;
	UPROPERTY(Transient) TArray<TObjectPtr<UMoMButton>> ShotButtons;
	UPROPERTY(Transient) TObjectPtr<UWidget> CustomAngleRow;
	bool bRefreshing = false;
};
