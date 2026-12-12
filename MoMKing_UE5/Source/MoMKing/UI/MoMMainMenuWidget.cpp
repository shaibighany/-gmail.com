#include "UI/MoMMainMenuWidget.h"
#include "UI/MoMUI.h"
#include "Game/MoMPlayerController.h"
#include "Audio/MoMAudioSubsystem.h"
#include "MoMKing.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/ButtonSlot.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "FileMediaSource.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "Engine/World.h"

TSharedRef<SWidget> UMoMMainMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UMoMMainMenuWidget::NativeDestruct()
{
	if (MediaPlayer) { MediaPlayer->Close(); }
	Super::NativeDestruct();
}

static UOverlaySlot* Place(UOverlay* O, UWidget* W, EHorizontalAlignment H, EVerticalAlignment V, FMargin Pad = FMargin(0))
{
	UOverlaySlot* S = O->AddChildToOverlay(W);
	S->SetHorizontalAlignment(H);
	S->SetVerticalAlignment(V);
	S->SetPadding(Pad);
	return S;
}

void UMoMMainMenuWidget::BuildTree()
{
	UWidgetTree* T = WidgetTree;
	UOverlay* Root = T->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	T->RootWidget = Root;

	// ---- Background: looping video, else still image ----
	Background = T->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
	const FString Movie = FPaths::ProjectContentDir() / TEXT("Movies/menu-bg.mp4");
	if (FPaths::FileExists(Movie))
	{
		UFileMediaSource* Src = NewObject<UFileMediaSource>(this);
		Src->SetFilePath(Movie);
		MediaPlayer = NewObject<UMediaPlayer>(this);
		MediaPlayer->SetLooping(true);
		MediaPlayer->PlayOnOpen = true;
		MediaTexture = NewObject<UMediaTexture>(this);
		MediaTexture->SetMediaPlayer(MediaPlayer);
		MediaTexture->UpdateResource();
		FSlateBrush B; B.SetResourceObject(MediaTexture); B.DrawAs = ESlateBrushDrawType::Image;
		Background->SetBrush(B);
		MediaPlayer->OpenSource(Src);
	}
	else if (UTexture2D* Still = MoMUI::Tex(TEXT("menu_bg")))
	{
		Background->SetBrush(MoMUI::Brush(Still, FVector2D(1920, 1080)));
	}
	else
	{
		Background->SetBrush(MoMUI::ColorBrush(FLinearColor(0.02f, 0.03f, 0.08f), 0.f));
	}
	Place(Root, Background, HAlign_Fill, VAlign_Fill);

	// Soft dark gradient on the right so the buttons read well
	UImage* Shade = T->ConstructWidget<UImage>();
	Shade->SetBrush(MoMUI::ColorBrush(FLinearColor(0, 0, 0, 0.35f), 0.f));
	Place(Root, Shade, HAlign_Right, VAlign_Fill)->SetPadding(FMargin(0));
	Shade->SetDesiredSizeOverride(FVector2D(560, 1080));

	// ---- Logos ----
	Place(Root, MoMUI::Image(T, TEXT("logo_mom_king"), FVector2D(620, 300)), HAlign_Left, VAlign_Top, FMargin(60, 30, 0, 0));
	Place(Root, MoMUI::Image(T, TEXT("logo_groupy"), FVector2D(180, 90)), HAlign_Left, VAlign_Bottom, FMargin(40, 0, 0, 30));

	// ---- Right column: 6 main buttons (bar + medallion icon on the right, RTL) ----
	struct FMain { const TCHAR* Id; const TCHAR* Label; const TCHAR* Icon; };
	const FMain Mains[] = {
		{ TEXT("adventure"), TEXT("مغامرات"),        TEXT("icon_adventure") },
		{ TEXT("single"),    TEXT("لعبة فردية"),      TEXT("icon_single") },
		{ TEXT("friends"),   TEXT("لعب مع الأصدقاء"), TEXT("icon_friends") },
		{ TEXT("world"),     TEXT("لعب مع العالم"),   TEXT("icon_world") },
		{ TEXT("load"),      TEXT("فتح لعبة محفوظة"), TEXT("icon_load") },
		{ TEXT("exit"),      TEXT("خروج اللعبة"),     TEXT("icon_exit") },
	};
	UVerticalBox* Column = T->ConstructWidget<UVerticalBox>();
	for (const FMain& M : Mains)
	{
		UHorizontalBox* Row = T->ConstructWidget<UHorizontalBox>();
		UMoMButton* Bar = MoMUI::TextButton(T, M.Id, M.Label, 26, FVector2D(330, 64));
		Bar->OnMoMClicked.AddUObject(this, &UMoMMainMenuWidget::OnButton);
		if (M.Id == FString(TEXT("exit"))) { Bar->ClickSound = EMoMUISound::Close; }
		UHorizontalBoxSlot* S1 = Row->AddChildToHorizontalBox(Bar);
		S1->SetVerticalAlignment(VAlign_Center);
		UMoMButton* Icon = MoMUI::ImageButton(T, M.Id, M.Icon, FVector2D(96, 96));
		Icon->OnMoMClicked.AddUObject(this, &UMoMMainMenuWidget::OnButton);
		UHorizontalBoxSlot* S2 = Row->AddChildToHorizontalBox(Icon);
		S2->SetPadding(FMargin(-18, 0, 0, 0));   // medallion overlaps the bar end, as in the mockup
		S2->SetVerticalAlignment(VAlign_Center);
		Column->AddChildToVerticalBox(Row)->SetPadding(FMargin(0, 6));
	}
	Place(Root, Column, HAlign_Right, VAlign_Center, FMargin(0, 80, 50, 0));

	// ---- Top row icons ----
	struct FTop { const TCHAR* Id; const TCHAR* Icon; };
	const FTop Tops[] = {
		{ TEXT("settings"), TEXT("icon_settings") }, { TEXT("music"), TEXT("icon_music_on") },
		{ TEXT("language"), TEXT("icon_language") }, { TEXT("help"), TEXT("icon_help") },
		{ TEXT("addfriend"), TEXT("icon_add_friend") }, { TEXT("messages"), TEXT("icon_messages") },
		{ TEXT("shop"), TEXT("icon_shop") }, { TEXT("tournament"), TEXT("icon_trophy") },
		{ TEXT("updates"), TEXT("icon_gamedev") }, { TEXT("daily"), TEXT("icon_quests") },
	};
	UHorizontalBox* TopRow = T->ConstructWidget<UHorizontalBox>();
	for (const FTop& Top : Tops)
	{
		UMoMButton* B = MoMUI::ImageButton(T, Top.Id, Top.Icon, FVector2D(78, 78));
		B->OnMoMClicked.AddUObject(this, &UMoMMainMenuWidget::OnButton);
		if (Top.Id == FString(TEXT("music")))
		{
			// red X over the icon when music is off
			MusicButton = B;
			UOverlay* O = T->ConstructWidget<UOverlay>();
			MusicOffMark = MoMUI::Image(T, TEXT("mark_x"), FVector2D(60, 60));
			MusicOffMark->SetVisibility(ESlateVisibility::HitTestInvisible);
			Place(O, MusicOffMark, HAlign_Center, VAlign_Center);
			B->AddChild(O);
		}
		TopRow->AddChildToHorizontalBox(B)->SetPadding(FMargin(6, 0));
	}
	Place(Root, TopRow, HAlign_Right, VAlign_Top, FMargin(0, 24, 40, 0));

	// ---- Toast ----
	Toast = MoMUI::Text(T, TEXT(""), 24, MoMUI::Gold);
	Toast->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, Toast, HAlign_Center, VAlign_Bottom, FMargin(0, 0, 0, 60));

	RefreshMusicIcon();
}

void UMoMMainMenuWidget::RefreshMusicIcon()
{
	UMoMAudioSubsystem* A = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMoMAudioSubsystem>() : nullptr;
	if (MusicOffMark)
	{
		MusicOffMark->SetVisibility(A && A->IsMusicMuted() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMoMMainMenuWidget::ShowToast(const FString& Msg)
{
	if (!Toast) { return; }
	Toast->SetText(FText::FromString(Msg));
	Toast->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(ToastTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (Toast) { Toast->SetVisibility(ESlateVisibility::Collapsed); }
		}), 2.5f, false);
	}
}

void UMoMMainMenuWidget::OnButton(FName Id)
{
	AMoMPlayerController* PC = Cast<AMoMPlayerController>(GetOwningPlayer());
	UMoMAudioSubsystem* A = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMoMAudioSubsystem>() : nullptr;

	if (Id == TEXT("settings")) { if (PC) { PC->OpenSettings(); } }
	else if (Id == TEXT("music") && A) { A->SetMusicMuted(!A->IsMusicMuted()); RefreshMusicIcon(); }
	else if (Id == TEXT("adventure") || Id == TEXT("single"))
	{
		if (A) { A->PlayUI(EMoMUISound::Enter); }
		UGameplayStatics::OpenLevel(this, BattleLevel);
	}
	else if (Id == TEXT("exit"))
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
	else
	{
		// The other panels (friends, world, messages, shop, alliance ...) come in the next steps.
		ShowToast(TEXT("قريباً"));
	}
}
