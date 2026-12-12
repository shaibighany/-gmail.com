#include "UI/MoMSettingsWidget.h"
#include "UI/MoMUI.h"
#include "Settings/MoMGameUserSettings.h"
#include "Input/MoMInputActions.h"
#include "Game/MoMPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/ComboBoxString.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Engine/Engine.h"
#include "Templates/GuardValue.h"

// ---------------- UMoMKeySelector ----------------

void UMoMKeySelector::InitMoM(FName InAction, bool bInGamepad, UTextBlock* InLabel)
{
	Action = InAction;
	bGamepad = bInGamepad;
	StyledLabel = InLabel;
	SetAllowGamepadKeys(bInGamepad);
	SetAllowModifierKeys(false);
	SetEscapeKeys({ EKeys::Escape });
	OnKeySelected.AddUniqueDynamic(this, &UMoMKeySelector::HandleKeySelected);
}

void UMoMKeySelector::HandleKeySelected(FInputChord Chord)
{
	UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!S || !Chord.Key.IsValid()) { return; }
	if (Chord.Key.IsGamepadKey() != bGamepad) { return; }   // keep each layout clean
	S->SetKeyFor(Action, bGamepad, Chord.Key);
	if (StyledLabel) { StyledLabel->SetText(MoMInput::GetKeyLabel(Chord.Key, S->GamepadType)); }
}

// ---------------- UMoMSettingsWidget ----------------

namespace
{
	UVerticalBoxSlot* AddV(UVerticalBox* Box, UWidget* W, FMargin Pad = FMargin(0, 6), EHorizontalAlignment H = HAlign_Fill)
	{
		UVerticalBoxSlot* S = Box->AddChildToVerticalBox(W);
		S->SetPadding(Pad);
		S->SetHorizontalAlignment(H);
		return S;
	}
	UHorizontalBoxSlot* AddH(UHorizontalBox* Box, UWidget* W, FMargin Pad = FMargin(6, 0), bool bFill = false)
	{
		UHorizontalBoxSlot* S = Box->AddChildToHorizontalBox(W);
		S->SetPadding(Pad);
		S->SetVerticalAlignment(VAlign_Center);
		if (bFill) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		return S;
	}
}

TSharedRef<SWidget> UMoMSettingsWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget) { BuildTree(); }
	return Super::RebuildWidget();
}

void UMoMSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (Pages) { Pages->SetActiveWidgetIndex(0); }
	RefreshFromSettings();
}

void UMoMSettingsWidget::BuildTree()
{
	UWidgetTree* T = WidgetTree;
	UOverlay* Root = T->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	T->RootWidget = Root;

	// Dim the game behind the panel
	UBorder* Dim = T->ConstructWidget<UBorder>();
	Dim->SetBrush(MoMUI::ColorBrush(FLinearColor(0, 0, 0, 0.55f), 0.f));
	UOverlaySlot* DS = Root->AddChildToOverlay(Dim);
	DS->SetHorizontalAlignment(HAlign_Fill); DS->SetVerticalAlignment(VAlign_Fill);

	// Gold-edged panel
	UBorder* Panel = T->ConstructWidget<UBorder>();
	Panel->SetBrush(MoMUI::ColorBrush(MoMUI::PanelDark, 18.f, MoMUI::Gold));
	Panel->SetPadding(FMargin(36, 24));
	UOverlaySlot* PS = Root->AddChildToOverlay(Panel);
	PS->SetHorizontalAlignment(HAlign_Center); PS->SetVerticalAlignment(VAlign_Center);

	USizeBox* Size = T->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(980);
	Size->SetMinDesiredHeight(640);
	Panel->SetContent(Size);

	UVerticalBox* Outer = T->ConstructWidget<UVerticalBox>();
	Size->AddChild(Outer);

	// Header: title + close X
	UHorizontalBox* Header = T->ConstructWidget<UHorizontalBox>();
	UMoMButton* Close = MoMUI::ImageButton(T, TEXT("close"), TEXT("mark_x"), FVector2D(44, 44));
	Close->ClickSound = EMoMUISound::Close;
	Close->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Header, Close);
	AddH(Header, MoMUI::Text(T, TEXT("لوحة الإعدادات"), 34, MoMUI::Gold), FMargin(6, 0), true);
	UMoMButton* Back = MoMUI::TextButton(T, TEXT("back"), TEXT("رجوع"), 18, FVector2D(110, 40));
	Back->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Header, Back);
	AddV(Outer, Header, FMargin(0, 0, 0, 12));

	Pages = T->ConstructWidget<UWidgetSwitcher>();
	Pages->AddChild(BuildMainPage());
	Pages->AddChild(BuildInputPage());
	Pages->AddChild(BuildCameraPage());
	Pages->AddChild(BuildGlassesPage());
	AddV(Outer, Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Footer: حفظ الإعدادات / نفس الإعدادات القديمة
	UHorizontalBox* Footer = T->ConstructWidget<UHorizontalBox>();
	UMoMButton* Save = MoMUI::TextButton(T, TEXT("save"), TEXT("حفظ الإعدادات"), 22, FVector2D(260, 56));
	Save->ClickSound = EMoMUISound::Enter;
	Save->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	UMoMButton* Revert = MoMUI::TextButton(T, TEXT("revert"), TEXT("نفس الإعدادات القديمة"), 22, FVector2D(300, 56));
	Revert->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Footer, Revert);
	AddH(Footer, T->ConstructWidget<USpacer>(), FMargin(0), true);
	AddH(Footer, Save);
	AddV(Outer, Footer, FMargin(0, 16, 0, 0));
}

UWidget* UMoMSettingsWidget::SliderRow(const FString& Label, USlider*& OutSlider, UTextBlock*& OutValue, float Max)
{
	UWidgetTree* T = WidgetTree;
	UHorizontalBox* Row = T->ConstructWidget<UHorizontalBox>();
	OutValue = MoMUI::Text(T, TEXT("0"), 22, MoMUI::Gold);
	USizeBox* ValBox = T->ConstructWidget<USizeBox>(); ValBox->SetWidthOverride(70); ValBox->AddChild(OutValue);
	AddH(Row, ValBox);
	OutSlider = T->ConstructWidget<USlider>();
	OutSlider->SetMinValue(0.f);
	OutSlider->SetMaxValue(Max);
	OutSlider->SetStepSize(1.f);
	OutSlider->SetSliderBarColor(FLinearColor(0.3f, 0.3f, 0.35f));
	OutSlider->SetSliderHandleColor(MoMUI::Gold);
	AddH(Row, OutSlider, FMargin(6, 0), true);
	UTextBlock* L = MoMUI::Text(T, Label, 22, MoMUI::Ivory);
	USizeBox* LBox = T->ConstructWidget<USizeBox>(); LBox->SetWidthOverride(230); LBox->AddChild(L);
	L->SetJustification(ETextJustify::Right);
	AddH(Row, LBox);
	return Row;
}

UWidget* UMoMSettingsWidget::BuildMainPage()
{
	UWidgetTree* T = WidgetTree;
	UVerticalBox* Page = T->ConstructWidget<UVerticalBox>();

	// دقة الشاشة
	UHorizontalBox* ResRow = T->ConstructWidget<UHorizontalBox>();
	ResolutionCombo = T->ConstructWidget<UComboBoxString>();
	for (const TCHAR* Opt : { TEXT("SD"), TEXT("FHD"), TEXT("4K"), TEXT("8K") }) { ResolutionCombo->AddOption(Opt); }
	ResolutionCombo->OnSelectionChanged.AddDynamic(this, &UMoMSettingsWidget::OnResolutionChanged);
	USizeBox* CB = T->ConstructWidget<USizeBox>(); CB->SetWidthOverride(220); CB->AddChild(ResolutionCombo);
	AddH(ResRow, CB);
	AddH(ResRow, T->ConstructWidget<USpacer>(), FMargin(0), true);
	AddH(ResRow, MoMUI::Text(T, TEXT("دقة الشاشة"), 24, MoMUI::Ivory));
	AddV(Page, ResRow);

	// التصوير: عادي / تقنية النظارة
	UHorizontalBox* ModeRow = T->ConstructWidget<UHorizontalBox>();
	UMoMButton* Info = MoMUI::TextButton(T, TEXT("glasses_info"), TEXT("أنواع النظارات"), 18, FVector2D(170, 48));
	Info->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(ModeRow, Info);
	AddH(ModeRow, T->ConstructWidget<USpacer>(), FMargin(0), true);
	BtnAnaglyph = MoMUI::TextButton(T, TEXT("mode_anaglyph"), TEXT("3D تقنية النظارة 👓"), 20, FVector2D(240, 52));
	BtnAnaglyph->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(ModeRow, BtnAnaglyph);
	BtnNormal3D = MoMUI::TextButton(T, TEXT("mode_normal"), TEXT("3D عادي"), 20, FVector2D(180, 52));
	BtnNormal3D->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(ModeRow, BtnNormal3D);
	AddH(ModeRow, MoMUI::Text(T, TEXT("التصوير"), 24, MoMUI::Ivory));
	AddV(Page, ModeRow);

	// Anaglyph options (only shown in glasses mode)
	AnaglyphOptions = T->ConstructWidget<UVerticalBox>();
	UTextBlock* Hint = MoMUI::Text(T, TEXT("ضع العدسة الحمراء على العين اليسرى والزرقاء على العين اليمنى"), 18, FLinearColor(1.f, 0.55f, 0.55f));
	AddV(AnaglyphOptions, Hint, FMargin(0, 2));
	UHorizontalBox* StyleRow = T->ConstructWidget<UHorizontalBox>();
	const TPair<const TCHAR*, const TCHAR*> Styles[] = {
		{ TEXT("style_gray"), TEXT("رمادي") }, { TEXT("style_half"), TEXT("نصف ألوان (مريح)") }, { TEXT("style_full"), TEXT("ألوان كاملة") } };
	for (const auto& St : Styles)
	{
		UMoMButton* B = MoMUI::TextButton(T, St.Key, St.Value, 18, FVector2D(190, 46));
		B->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
		StyleButtons.Add(B);
		AddH(StyleRow, B);
	}
	AddH(StyleRow, T->ConstructWidget<USpacer>(), FMargin(0), true);
	AddH(StyleRow, MoMUI::Text(T, TEXT("ألوان النظارة"), 20, MoMUI::Ivory));
	AddV(AnaglyphOptions, StyleRow, FMargin(0, 4));
	USlider* D; UTextBlock* DV;
	AddV(AnaglyphOptions, SliderRow(TEXT("عمق 3D"), D, DV, 100.f), FMargin(0, 4));
	SliderDepth = D; ValDepth = DV;
	SliderDepth->OnValueChanged.AddDynamic(this, &UMoMSettingsWidget::OnDepth);
	AddV(Page, AnaglyphOptions, FMargin(0, 2));

	// الضوء / الموسيقى / الأصوات (0..100)
	USlider* S; UTextBlock* V;
	AddV(Page, SliderRow(TEXT("الضوء"), S, V, 100.f));    SliderBrightness = S; ValBrightness = V;
	AddV(Page, SliderRow(TEXT("الموسيقى"), S, V, 100.f)); SliderMusic = S; ValMusic = V;
	AddV(Page, SliderRow(TEXT("الأصوات"), S, V, 100.f));  SliderSfx = S; ValSfx = V;
	SliderBrightness->OnValueChanged.AddDynamic(this, &UMoMSettingsWidget::OnBrightness);
	SliderMusic->OnValueChanged.AddDynamic(this, &UMoMSettingsWidget::OnMusic);
	SliderSfx->OnValueChanged.AddDynamic(this, &UMoMSettingsWidget::OnSfx);

	// ضبط أداة اللعب / لقطات التصوير
	UHorizontalBox* Nav = T->ConstructWidget<UHorizontalBox>();
	UMoMButton* Shots = MoMUI::TextButton(T, TEXT("page_camera"), TEXT("لقطات التصوير"), 22, FVector2D(260, 60));
	Shots->ClickSound = EMoMUISound::Open;
	Shots->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	UMoMButton* Input = MoMUI::TextButton(T, TEXT("page_input"), TEXT("ضبط أداة اللعب"), 22, FVector2D(260, 60));
	Input->ClickSound = EMoMUISound::Open;
	Input->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Nav, Shots, FMargin(6, 0), true);
	AddH(Nav, Input, FMargin(6, 0), true);
	AddV(Page, Nav, FMargin(0, 14, 0, 0));
	return Page;
}

UWidget* UMoMSettingsWidget::BuildInputPage()
{
	UWidgetTree* T = WidgetTree;
	UVerticalBox* Page = T->ConstructWidget<UVerticalBox>();
	AddV(Page, MoMUI::Text(T, TEXT("ضبط إعدادات أداة لعب اللعبة"), 26, MoMUI::Gold));

	UHorizontalBox* Devices = T->ConstructWidget<UHorizontalBox>();
	// Controller type selector (arrow cycles Xbox <-> PlayStation)
	UMoMButton* Arrow = MoMUI::TextButton(T, TEXT("pad_cycle"), TEXT("◀ ▶"), 20, FVector2D(80, 52));
	Arrow->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Devices, Arrow);
	PadTypeText = MoMUI::Text(T, TEXT("إكس بوكس"), 22, MoMUI::Gold);
	AddH(Devices, PadTypeText);
	AddH(Devices, T->ConstructWidget<USpacer>(), FMargin(0), true);
	BtnPad = MoMUI::TextButton(T, TEXT("dev_pad"), TEXT("يد التحكم 🎮"), 22, FVector2D(220, 56));
	BtnPad->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Devices, BtnPad);
	BtnKBM = MoMUI::TextButton(T, TEXT("dev_kbm"), TEXT("لوحة المفاتيح والفأرة"), 22, FVector2D(280, 56));
	BtnKBM->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddH(Devices, BtnKBM);
	AddV(Page, Devices);

	UTextBlock* Tip = MoMUI::Text(T, TEXT("اضغط على الزر بجانب الأمر ثم اضغط الزر الجديد في لوحة المفاتيح أو الفأرة أو يد التحكم"), 16, FLinearColor(0.8f, 0.8f, 0.8f));
	AddV(Page, Tip);

	KeyList = T->ConstructWidget<UScrollBox>();
	USizeBox* ListBox = T->ConstructWidget<USizeBox>();
	ListBox->SetHeightOverride(330);
	ListBox->AddChild(KeyList);
	AddV(Page, ListBox);

	UMoMButton* Reset = MoMUI::TextButton(T, TEXT("keys_reset"), TEXT("الأزرار الافتراضية"), 18, FVector2D(220, 46));
	Reset->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
	AddV(Page, Reset, FMargin(0, 6), HAlign_Left);
	return Page;
}

void UMoMSettingsWidget::RebuildKeyList()
{
	UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!KeyList || !S) { return; }
	KeyList->ClearChildren();
	const bool bPad = S->InputDevice == EMoMInputDevice::Gamepad;
	UWidgetTree* T = WidgetTree;

	for (const MoMInput::FActionInfo& A : MoMInput::GetRemappableActions())
	{
		UHorizontalBox* Row = T->ConstructWidget<UHorizontalBox>();
		const FKey Key = S->GetKeyFor(A.Name, bPad);

		UTextBlock* Styled = MoMUI::Text(T, TEXT(""), 18, MoMUI::Gold);
		Styled->SetText(MoMInput::GetKeyLabel(Key, S->GamepadType));
		USizeBox* SB = T->ConstructWidget<USizeBox>(); SB->SetWidthOverride(140); SB->AddChild(Styled);
		AddH(Row, SB);

		UMoMKeySelector* Sel = T->ConstructWidget<UMoMKeySelector>();
		Sel->InitMoM(A.Name, bPad, Styled);
		Sel->SetSelectedKey(FInputChord(Key));
		Sel->SetNoKeySpecifiedText(FText::FromString(TEXT("—")));
		Sel->SetKeySelectionText(FText::FromString(TEXT("اضغط زراً...")));
		USizeBox* KB = T->ConstructWidget<USizeBox>(); KB->SetWidthOverride(260); KB->SetHeightOverride(42); KB->AddChild(Sel);
		AddH(Row, KB);

		AddH(Row, T->ConstructWidget<USpacer>(), FMargin(0), true);
		UTextBlock* L = MoMUI::Text(T, A.LabelAr, 20, MoMUI::Ivory);
		L->SetJustification(ETextJustify::Right);
		AddH(Row, L);
		KeyList->AddChild(Row);
	}
}

UWidget* UMoMSettingsWidget::BuildCameraPage()
{
	UWidgetTree* T = WidgetTree;
	UVerticalBox* Page = T->ConstructWidget<UVerticalBox>();
	AddV(Page, MoMUI::Text(T, TEXT("لوحة ضبط لقطات التصوير"), 26, MoMUI::Gold));
	AddV(Page, MoMUI::Text(T, TEXT("مدى دوران الكاميرا حول ساحة المعركة"), 18, FLinearColor(0.8f, 0.8f, 0.8f)));

	const TPair<const TCHAR*, const TCHAR*> Shots[] = {
		{ TEXT("shot_90"), TEXT("تصوير اللعبة 90") }, { TEXT("shot_180"), TEXT("تصوير اللعبة 180") },
		{ TEXT("shot_360"), TEXT("تصوير اللعبة 360") }, { TEXT("shot_custom"), TEXT("مخصص") } };
	for (const auto& Sh : Shots)
	{
		UMoMButton* B = MoMUI::TextButton(T, Sh.Key, Sh.Value, 22, FVector2D(420, 58));
		B->OnMoMClicked.AddUObject(this, &UMoMSettingsWidget::OnButton);
		ShotButtons.Add(B);
		AddV(Page, B, FMargin(0, 5), HAlign_Center);
	}
	USlider* S; UTextBlock* V;
	UWidget* Row = SliderRow(TEXT("الزاوية (0 - 360)"), S, V, 360.f);
	SliderAngle = S; ValAngle = V;
	SliderAngle->OnValueChanged.AddDynamic(this, &UMoMSettingsWidget::OnCustomAngle);
	CustomAngleRow = Row;
	AddV(Page, Row, FMargin(0, 10));
	return Page;
}

UWidget* UMoMSettingsWidget::BuildGlassesPage()
{
	UWidgetTree* T = WidgetTree;
	UScrollBox* Scroll = T->ConstructWidget<UScrollBox>();
	auto Line = [&](const TCHAR* Str, int32 Size, FLinearColor C)
	{
		UTextBlock* L = MoMUI::Text(T, Str, Size, C);
		L->SetJustification(ETextJustify::Right);
		L->SetAutoWrapText(true);
		Scroll->AddChild(L);
	};
	Line(TEXT("النظارات ثلاثية الأبعاد التي تعمل مع اللعبة"), 26, MoMUI::Gold);
	Line(TEXT("✔ نظارة أحمر / سماوي (Red-Cyan): الأفضل. ألوان أوضح وظلال أقل. العدسة الحمراء على العين اليسرى."), 20, MoMUI::Ivory);
	Line(TEXT("✔ نظارة أحمر / أزرق (Red-Blue): تعمل، لكن الألوان أغمق قليلاً. اختر نمط \"رمادي\" أو \"نصف ألوان\"."), 20, MoMUI::Ivory);
	Line(TEXT("✔ الإطار البلاستيكي بعدسات جيدة أفضل من الورقي: ظلال (تسرّب صورة العين الأخرى) أقل وإجهاد أقل."), 20, MoMUI::Ivory);
	Line(TEXT("✘ لا تعمل: نظارات السينما المستقطبة (RealD) والنظارات الإلكترونية النشطة؛ هذه تحتاج شاشة 3D خاصة."), 20, FLinearColor(1.f, 0.6f, 0.6f));
	Line(TEXT("للسلامة وصحة العين"), 26, MoMUI::Gold);
	Line(TEXT("• اختر نظارة من مصدر موثوق عليها علامة جودة (مثل CE)، عدساتها نظيفة وغير مخدوشة."), 20, MoMUI::Ivory);
	Line(TEXT("• العب 30 إلى 45 دقيقة ثم استرح 10 دقائق وانظر إلى مكان بعيد."), 20, MoMUI::Ivory);
	Line(TEXT("• إذا شعرت بصداع أو دوار أو تعب في العين: قلّل \"عمق 3D\" أو ارجع إلى 3D عادي."), 20, MoMUI::Ivory);
	Line(TEXT("• لا يُنصح به للأطفال دون 6 سنوات. من لديه حَوَل أو كسل في العين أو صرع ضوئي يستشير الطبيب أولاً."), 20, MoMUI::Ivory);
	Line(TEXT("• النظارة تُعتم الصورة: ارفع \"الضوء\" قليلاً، ولا تمشِ وأنت تلبسها."), 20, MoMUI::Ivory);
	return Scroll;
}

void UMoMSettingsWidget::RefreshFromSettings()
{
	UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!S || !Pages) { return; }
	TGuardValue<bool> Guard(bRefreshing, true);

	static const TCHAR* ResNames[] = { TEXT("SD"), TEXT("FHD"), TEXT("4K"), TEXT("8K") };
	ResolutionCombo->SetSelectedOption(ResNames[(int32)S->ResolutionPreset]);

	const bool bAna = S->ViewMode == EMoMViewMode::Anaglyph;
	BtnNormal3D->SetSelected(!bAna);
	BtnAnaglyph->SetSelected(bAna);
	AnaglyphOptions->SetVisibility(bAna ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	for (int32 i = 0; i < StyleButtons.Num(); ++i)
	{
		// order in UI: gray, half, full ; enum: Full=0, Half=1, Gray=2
		const int32 EnumIdx = 2 - i;
		StyleButtons[i]->SetSelected((int32)S->AnaglyphStyle == EnumIdx);
	}

	auto SetS = [](USlider* Sl, UTextBlock* Tx, int32 V) { Sl->SetValue((float)V); Tx->SetText(FText::AsNumber(V)); };
	SetS(SliderBrightness, ValBrightness, S->Brightness);
	SetS(SliderMusic, ValMusic, S->MusicVolume);
	SetS(SliderSfx, ValSfx, S->SfxVolume);
	SetS(SliderDepth, ValDepth, S->StereoDepth);
	SetS(SliderAngle, ValAngle, S->CustomCameraAngle);

	const bool bPad = S->InputDevice == EMoMInputDevice::Gamepad;
	BtnKBM->SetSelected(!bPad);
	BtnPad->SetSelected(bPad);
	PadTypeText->SetText(FText::FromString(S->GamepadType == EMoMGamepadType::Xbox ? TEXT("إكس بوكس") : TEXT("بلايستيشن")));
	RebuildKeyList();

	for (int32 i = 0; i < ShotButtons.Num(); ++i) { ShotButtons[i]->SetSelected((int32)S->CameraShot == i); }
	CustomAngleRow->SetVisibility(S->CameraShot == EMoMCameraShot::Custom ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UMoMSettingsWidget::OnButton(FName Id)
{
	UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!S) { return; }
	AMoMPlayerController* PC = Cast<AMoMPlayerController>(GetOwningPlayer());

	if (Id == TEXT("close"))            { S->RevertToSaved(); if (PC) { PC->CloseSettings(); } else { RemoveFromParent(); } return; }
	else if (Id == TEXT("back"))        { Pages->SetActiveWidgetIndex(0); }
	else if (Id == TEXT("save"))        { S->ApplyMoMSettings(); }
	else if (Id == TEXT("revert"))      { S->RevertToSaved(); }
	else if (Id == TEXT("page_input"))  { Pages->SetActiveWidgetIndex(1); }
	else if (Id == TEXT("page_camera")) { Pages->SetActiveWidgetIndex(2); }
	else if (Id == TEXT("glasses_info")){ Pages->SetActiveWidgetIndex(3); }
	// Switching 3D mode applies immediately so the player can compare with the glasses on
	else if (Id == TEXT("mode_normal"))   { S->ViewMode = EMoMViewMode::Normal3D; S->ApplyMoMSettings(); }
	else if (Id == TEXT("mode_anaglyph")) { S->ViewMode = EMoMViewMode::Anaglyph; S->ApplyMoMSettings(); }
	else if (Id == TEXT("style_full"))  { S->AnaglyphStyle = EMoMAnaglyphStyle::FullColor; }
	else if (Id == TEXT("style_half"))  { S->AnaglyphStyle = EMoMAnaglyphStyle::HalfColor; }
	else if (Id == TEXT("style_gray"))  { S->AnaglyphStyle = EMoMAnaglyphStyle::Gray; }
	else if (Id == TEXT("dev_kbm"))     { S->InputDevice = EMoMInputDevice::KeyboardMouse; }
	else if (Id == TEXT("dev_pad"))     { S->InputDevice = EMoMInputDevice::Gamepad; }
	else if (Id == TEXT("pad_cycle"))   { S->GamepadType = S->GamepadType == EMoMGamepadType::Xbox ? EMoMGamepadType::PlayStation : EMoMGamepadType::Xbox; }
	else if (Id == TEXT("keys_reset"))  { S->ResetKeyBindingsToDefault(); }
	else if (Id == TEXT("shot_90"))     { S->CameraShot = EMoMCameraShot::Deg90; }
	else if (Id == TEXT("shot_180"))    { S->CameraShot = EMoMCameraShot::Deg180; }
	else if (Id == TEXT("shot_360"))    { S->CameraShot = EMoMCameraShot::Deg360; }
	else if (Id == TEXT("shot_custom")) { S->CameraShot = EMoMCameraShot::Custom; }
	RefreshFromSettings();
}

void UMoMSettingsWidget::OnResolutionChanged(FString Item, ESelectInfo::Type How)
{
	if (bRefreshing) { return; }
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->ResolutionPreset = Item == TEXT("SD") ? EMoMResolution::SD : Item == TEXT("4K") ? EMoMResolution::UHD4K
		                    : Item == TEXT("8K") ? EMoMResolution::UHD8K : EMoMResolution::FHD;
	}
}

#define MOM_SLIDER(Func, Field, ValText) \
void UMoMSettingsWidget::Func(float V) \
{ \
	if (bRefreshing) { return; } \
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get()) { S->Field = FMath::RoundToInt(V); } \
	if (ValText) { ValText->SetText(FText::AsNumber(FMath::RoundToInt(V))); } \
}
MOM_SLIDER(OnMusic, MusicVolume, ValMusic)          // music volume is read live, you hear it change
MOM_SLIDER(OnSfx, SfxVolume, ValSfx)
MOM_SLIDER(OnDepth, StereoDepth, ValDepth)          // stereo depth is read live too
MOM_SLIDER(OnCustomAngle, CustomCameraAngle, ValAngle)
#undef MOM_SLIDER

void UMoMSettingsWidget::OnBrightness(float V)
{
	if (bRefreshing) { return; }
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->Brightness = FMath::RoundToInt(V);
		if (GEngine) { GEngine->DisplayGamma = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 100.f), FVector2D(1.6f, 3.0f), V); }  // live preview
	}
	if (ValBrightness) { ValBrightness->SetText(FText::AsNumber(FMath::RoundToInt(V))); }
}
