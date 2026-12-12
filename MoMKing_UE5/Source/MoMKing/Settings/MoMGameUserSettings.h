#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "MoMTypes.h"
#include "MoMGameUserSettings.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnMoMSettingsApplied);

/**
 * لوحة الإعدادات - every option from "شرح أيكونة إعدادات اللعبة.pptx".
 * Saved to Saved/Config/<Platform>/GameUserSettings.ini
 * Get it anywhere with UMoMGameUserSettings::Get().
 */
UCLASS(Config = GameUserSettings, configdonotcheckdefaults)
class MOMKING_API UMoMGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UMoMGameUserSettings();

	UFUNCTION(BlueprintPure, Category = "MoM|Settings", meta = (DisplayName = "Get MoM Settings"))
	static UMoMGameUserSettings* Get();

	// ---- Display ----
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Display") EMoMResolution ResolutionPreset = EMoMResolution::FHD;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Display") EMoMViewMode ViewMode = EMoMViewMode::Normal3D;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Display") EMoMAnaglyphStyle AnaglyphStyle = EMoMAnaglyphStyle::HalfColor;
	/** 3D depth strength 0..100 (eye separation). Default kept low for eye comfort. */
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Display") int32 StereoDepth = 35;
	/** الضوء 0..100 */
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Display") int32 Brightness = 50;

	// ---- Audio (0..100) ----
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Audio") int32 MusicVolume = 70;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Audio") int32 SfxVolume = 80;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Audio") bool bMusicMuted = false;

	// ---- Camera shots ----
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Camera") EMoMCameraShot CameraShot = EMoMCameraShot::Deg360;
	/** 0..360, used when CameraShot == Custom */
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Camera") int32 CustomCameraAngle = 120;

	// ---- Input ----
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Input") EMoMInputDevice InputDevice = EMoMInputDevice::KeyboardMouse;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Input") EMoMGamepadType GamepadType = EMoMGamepadType::Xbox;
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Input") TArray<FMoMKeyBinding> KeyBindings;

	// ---- Cursor ----
	/** wizard / lizardfolk / dead / summoner / warlock */
	UPROPERTY(Config, BlueprintReadWrite, Category = "MoM|Cursor") FName CursorSet = TEXT("wizard");

	/** Allowed camera orbit in degrees for the current shot preset. */
	UFUNCTION(BlueprintPure, Category = "MoM|Camera") float GetCameraOrbitDegrees() const;

	UFUNCTION(BlueprintPure, Category = "MoM|Display") static FIntPoint GetPresetSize(EMoMResolution Preset);

	/** Applies resolution (with supersampling when the monitor is smaller), brightness, then broadcasts. */
	UFUNCTION(BlueprintCallable, Category = "MoM|Settings") void ApplyMoMSettings();

	/** "نفس الإعدادات القديمة" - reload what is on disk and drop unsaved edits. */
	UFUNCTION(BlueprintCallable, Category = "MoM|Settings") void RevertToSaved();

	UFUNCTION(BlueprintCallable, Category = "MoM|Input") void ResetKeyBindingsToDefault();
	UFUNCTION(BlueprintPure, Category = "MoM|Input") FKey GetKeyFor(FName Action, bool bGamepad) const;
	UFUNCTION(BlueprintCallable, Category = "MoM|Input") void SetKeyFor(FName Action, bool bGamepad, FKey NewKey);

	/** Fired after ApplyMoMSettings: stereo rig, audio, cursor and input listen to this. */
	FOnMoMSettingsApplied OnMoMSettingsApplied;

	virtual void SetToDefaults() override;
	virtual void LoadSettings(bool bForceReload = false) override;
};
