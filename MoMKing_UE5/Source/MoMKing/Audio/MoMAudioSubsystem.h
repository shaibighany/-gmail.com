#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "MoMAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

/** UI sounds, same names as the web sound system (js/audio.js). */
UENUM(BlueprintType)
enum class EMoMUISound : uint8
{
	Click, Hover, Open, Close, ToggleOn, ToggleOff, Tick, Error, Enter
};

/**
 * Music playlist with crossfade + UI sounds, volumes driven by the settings (0..100).
 * Assets are imported by Content/Python/mom_import_assets.py into /Game/MoM/Audio.
 */
UCLASS()
class MOMKING_API UMoMAudioSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "MoM|Audio") void PlayUI(EMoMUISound Sound);
	UFUNCTION(BlueprintCallable, Category = "MoM|Audio") void StartMusic();
	UFUNCTION(BlueprintCallable, Category = "MoM|Audio") void NextTrack();
	UFUNCTION(BlueprintCallable, Category = "MoM|Audio") void SetMusicMuted(bool bMuted);
	UFUNCTION(BlueprintPure, Category = "MoM|Audio") bool IsMusicMuted() const;
	/** Re-reads volumes from UMoMGameUserSettings. */
	UFUNCTION(BlueprintCallable, Category = "MoM|Audio") void RefreshVolumes();

	// FTickableGameObject (crossfade + auto next track)
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UMoMAudioSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual ETickableTickType GetTickableTickType() const override { return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Always; }

private:
	void LoadAssets();
	UAudioComponent* MakeMusicComponent();
	float MusicVol() const;
	float SfxVol() const;

	UPROPERTY() TArray<TObjectPtr<USoundBase>> Playlist;
	UPROPERTY() TMap<EMoMUISound, TObjectPtr<USoundBase>> UISounds;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicA;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicB;

	int32 TrackIndex = -1;
	bool bAIsActive = true;
	float FadeAlpha = 1.f;        // 0 -> 1 while crossfading into the active component
	float TrackTime = 0.f;
	float TrackDuration = 0.f;
	static constexpr float FadeSeconds = 3.f;
	FDelegateHandle SettingsHandle;
};
