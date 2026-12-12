#include "UI/MoMCursorSubsystem.h"
#include "Settings/MoMGameUserSettings.h"
#include "MoMKing.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void UMoMCursorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->OnMoMSettingsApplied.AddUObject(this, &UMoMCursorSubsystem::ApplyCursorSet);
	}
}

TArray<FName> UMoMCursorSubsystem::GetCursorSets()
{
	return { TEXT("wizard"), TEXT("lizardfolk"), TEXT("dead"), TEXT("summoner"), TEXT("warlock") };
}

bool UMoMCursorSubsystem::SetCursor(EMouseCursor::Type Type, FName Context)
{
	UGameViewportClient* VC = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!VC || !S) { return false; }

	const FString Rel = FString::Printf(TEXT("Slate/Cursors/%s/%s"), *S->CursorSet.ToString(), *Context.ToString());
	if (!IFileManager::Get().FileExists(*(FPaths::ProjectContentDir() / Rel + TEXT(".png"))))
	{
		UE_LOG(LogMoM, Warning, TEXT("Cursor file missing: %s.png (run Tools/stage_assets)"), *Rel);
		return false;
	}
	// GUESS: hotspots. Arrow-like cursors point from the top-left; target/crosshair from the centre.
	const bool bCentre = Context == TEXT("target") || Context == TEXT("busy") || Context == TEXT("move");
	const FVector2D HotSpot = bCentre ? FVector2D(0.5f, 0.5f) : FVector2D(0.08f, 0.08f);
	return VC->SetHardwareCursor(Type, FName(*Rel), HotSpot);
}

void UMoMCursorSubsystem::ApplyCursorSet()
{
	SetCursor(EMouseCursor::Default, CurrentContext);
	SetCursor(EMouseCursor::Hand, TEXT("grab"));
	SetCursor(EMouseCursor::GrabHand, TEXT("grab"));
	SetCursor(EMouseCursor::GrabHandClosed, TEXT("fortify"));
	SetCursor(EMouseCursor::Crosshairs, TEXT("target"));
	SetCursor(EMouseCursor::TextEditBeam, TEXT("default"));
}

void UMoMCursorSubsystem::SetContext(FName Context)
{
	if (Context == CurrentContext) { return; }
	if (SetCursor(EMouseCursor::Default, Context)) { CurrentContext = Context; }
}
