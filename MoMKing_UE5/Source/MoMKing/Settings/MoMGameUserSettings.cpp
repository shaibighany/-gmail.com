#include "Settings/MoMGameUserSettings.h"
#include "Input/MoMInputActions.h"
#include "MoMKing.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"

UMoMGameUserSettings::UMoMGameUserSettings()
{
}

UMoMGameUserSettings* UMoMGameUserSettings::Get()
{
	return GEngine ? Cast<UMoMGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UMoMGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	ResolutionPreset = EMoMResolution::FHD;
	ViewMode = EMoMViewMode::Normal3D;
	AnaglyphStyle = EMoMAnaglyphStyle::HalfColor;
	StereoDepth = 35;
	Brightness = 50;
	MusicVolume = 70;
	SfxVolume = 80;
	bMusicMuted = false;
	CameraShot = EMoMCameraShot::Deg360;
	CustomCameraAngle = 120;
	InputDevice = EMoMInputDevice::KeyboardMouse;
	GamepadType = EMoMGamepadType::Xbox;
	CursorSet = TEXT("wizard");
	ResetKeyBindingsToDefault();
}

void UMoMGameUserSettings::LoadSettings(bool bForceReload)
{
	Super::LoadSettings(bForceReload);
	if (KeyBindings.Num() == 0)
	{
		ResetKeyBindingsToDefault();
	}
}

float UMoMGameUserSettings::GetCameraOrbitDegrees() const
{
	switch (CameraShot)
	{
	case EMoMCameraShot::Deg90:  return 90.f;
	case EMoMCameraShot::Deg180: return 180.f;
	case EMoMCameraShot::Deg360: return 360.f;
	default:                     return (float)FMath::Clamp(CustomCameraAngle, 0, 360);
	}
}

FIntPoint UMoMGameUserSettings::GetPresetSize(EMoMResolution Preset)
{
	switch (Preset)
	{
	case EMoMResolution::SD:    return FIntPoint(1280, 720);
	case EMoMResolution::FHD:   return FIntPoint(1920, 1080);
	case EMoMResolution::UHD4K: return FIntPoint(3840, 2160);
	case EMoMResolution::UHD8K: return FIntPoint(7680, 4320);
	}
	return FIntPoint(1920, 1080);
}

void UMoMGameUserSettings::ApplyMoMSettings()
{
	// 1) Resolution. If the monitor is smaller than the preset (e.g. 8K on a 4K screen),
	//    keep the window at the desktop size and render internally at the preset size
	//    through r.ScreenPercentage (supersampling). Picture quality = preset, window fits screen.
	const FIntPoint Want = GetPresetSize(ResolutionPreset);
	FIntPoint Desktop = GetDesktopResolution();
	if (Desktop.X <= 0) { Desktop = Want; }

	float ScreenPct = 100.f;
	FIntPoint WindowSize = Want;
	if (Want.X > Desktop.X || Want.Y > Desktop.Y)
	{
		WindowSize = Desktop;
		ScreenPct = FMath::Clamp(100.f * (float)Want.Y / (float)Desktop.Y, 100.f, 400.f);
	}
	else if (GetFullscreenMode() != EWindowMode::Windowed)
	{
		// Fullscreen at a lower preset: keep native window, render smaller (sharper than a mode switch)
		WindowSize = Desktop;
		ScreenPct = FMath::Clamp(100.f * (float)Want.Y / (float)Desktop.Y, 25.f, 100.f);
	}
	SetScreenResolution(WindowSize);
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		CVar->Set(ScreenPct, ECVF_SetByGameSetting);
	}

	// 2) Brightness 0..100 -> display gamma 1.6..3.0 (2.2 at 43). Affects the whole picture.
	if (GEngine)
	{
		GEngine->DisplayGamma = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 100.f), FVector2D(1.6f, 3.0f), (float)Brightness);
	}

	ApplySettings(false);   // also writes config to disk
	UE_LOG(LogMoM, Log, TEXT("Settings applied: %dx%d @ %.0f%% , view mode %d"), WindowSize.X, WindowSize.Y, ScreenPct, (int32)ViewMode);
	OnMoMSettingsApplied.Broadcast();
}

void UMoMGameUserSettings::RevertToSaved()
{
	LoadSettings(true);
	if (GEngine)
	{
		GEngine->DisplayGamma = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 100.f), FVector2D(1.6f, 3.0f), (float)Brightness);
	}
	OnMoMSettingsApplied.Broadcast();
}

void UMoMGameUserSettings::ResetKeyBindingsToDefault()
{
	KeyBindings = MoMInput::GetDefaultBindings();
}

FKey UMoMGameUserSettings::GetKeyFor(FName Action, bool bGamepad) const
{
	for (const FMoMKeyBinding& B : KeyBindings)
	{
		if (B.Action == Action && B.bGamepad == bGamepad) { return B.Key; }
	}
	return EKeys::Invalid;
}

void UMoMGameUserSettings::SetKeyFor(FName Action, bool bGamepad, FKey NewKey)
{
	// A key can only do one thing per layout: unbind it elsewhere first.
	for (FMoMKeyBinding& B : KeyBindings)
	{
		if (B.bGamepad == bGamepad && B.Key == NewKey && B.Action != Action) { B.Key = EKeys::Invalid; }
	}
	for (FMoMKeyBinding& B : KeyBindings)
	{
		if (B.Action == Action && B.bGamepad == bGamepad) { B.Key = NewKey; return; }
	}
	KeyBindings.Add(FMoMKeyBinding(Action, NewKey, bGamepad));
}
