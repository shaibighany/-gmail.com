#include "Audio/MoMAudioSubsystem.h"
#include "Settings/MoMGameUserSettings.h"
#include "MoMKing.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"

namespace
{
	// Asset paths created by mom_import_assets.py
	const TCHAR* MusicPaths[] = {
		TEXT("/Game/MoM/Audio/Music/MUS_01_Before_the_Final_Gambit"),
		TEXT("/Game/MoM/Audio/Music/MUS_02_Sovereigns_March"),
		TEXT("/Game/MoM/Audio/Music/MUS_03_The_Generals_Table"),
		TEXT("/Game/MoM/Audio/Music/MUS_04_Crown_of_the_Fallen_Lands"),
		TEXT("/Game/MoM/Audio/Music/MUS_05_Sovereign_Siege"),
		TEXT("/Game/MoM/Audio/Music/MUS_06_The_Iron_Mandate"),
		TEXT("/Game/MoM/Audio/Music/MUS_07_The_Mapmakers_Gambit"),
		TEXT("/Game/MoM/Audio/Music/MUS_08_The_Sovereigns_Gambit"),
		TEXT("/Game/MoM/Audio/Music/MUS_09_Before_the_Final_Siege"),
		TEXT("/Game/MoM/Audio/Music/MUS_10_The_Last_Gambit"),
	};
}

void UMoMAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadAssets();
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		SettingsHandle = S->OnMoMSettingsApplied.AddUObject(this, &UMoMAudioSubsystem::RefreshVolumes);
	}
}

void UMoMAudioSubsystem::Deinitialize()
{
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->OnMoMSettingsApplied.Remove(SettingsHandle);
	}
	Super::Deinitialize();
}

void UMoMAudioSubsystem::LoadAssets()
{
	for (const TCHAR* P : MusicPaths)
	{
		if (USoundBase* Snd = LoadObject<USoundBase>(nullptr, P, nullptr, LOAD_NoWarn))
		{
			Playlist.Add(Snd);
		}
	}
	auto LoadUI = [this](EMoMUISound Id, const TCHAR* Path)
	{
		if (USoundBase* Snd = LoadObject<USoundBase>(nullptr, Path, nullptr, LOAD_NoWarn)) { UISounds.Add(Id, Snd); }
	};
	// BUTTON.wav is the click. The other sounds fall back to the click (pitch-shifted) until you add files.
	LoadUI(EMoMUISound::Click, TEXT("/Game/MoM/Audio/SFX/SFX_Button"));
	LoadUI(EMoMUISound::Hover, TEXT("/Game/MoM/Audio/SFX/SFX_Hover"));
	LoadUI(EMoMUISound::Open,  TEXT("/Game/MoM/Audio/SFX/SFX_Open"));
	LoadUI(EMoMUISound::Close, TEXT("/Game/MoM/Audio/SFX/SFX_Close"));
	LoadUI(EMoMUISound::Enter, TEXT("/Game/MoM/Audio/SFX/SFX_Enter"));
	UE_LOG(LogMoM, Log, TEXT("Audio: %d music tracks, %d UI sounds loaded"), Playlist.Num(), UISounds.Num());
}

float UMoMAudioSubsystem::MusicVol() const
{
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!S || S->bMusicMuted) { return 0.f; }
	return FMath::Clamp(S->MusicVolume, 0, 100) / 100.f;
}

float UMoMAudioSubsystem::SfxVol() const
{
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	return S ? FMath::Clamp(S->SfxVolume, 0, 100) / 100.f : 0.8f;
}

void UMoMAudioSubsystem::PlayUI(EMoMUISound Sound)
{
	const float Vol = SfxVol();
	if (Vol <= 0.f) { return; }
	float Pitch = 1.f;
	TObjectPtr<USoundBase>* Found = UISounds.Find(Sound);
	if (!Found)
	{
		Found = UISounds.Find(EMoMUISound::Click);
		switch (Sound)
		{
		case EMoMUISound::Hover:     Pitch = 1.6f; break;
		case EMoMUISound::Open:      Pitch = 0.85f; break;
		case EMoMUISound::Close:     Pitch = 0.7f; break;
		case EMoMUISound::ToggleOn:  Pitch = 1.25f; break;
		case EMoMUISound::ToggleOff: Pitch = 0.9f; break;
		case EMoMUISound::Tick:      Pitch = 2.0f; break;
		case EMoMUISound::Error:     Pitch = 0.5f; break;
		default: break;
		}
	}
	if (Found && *Found)
	{
		const float V = (Sound == EMoMUISound::Hover || Sound == EMoMUISound::Tick) ? Vol * 0.4f : Vol;
		UGameplayStatics::PlaySound2D(GetGameInstance(), *Found, V, Pitch, 0.f, nullptr, nullptr, false);
	}
}

UAudioComponent* UMoMAudioSubsystem::MakeMusicComponent()
{
	// CreateSound2D needs a sound; the real track is set in NextTrack().
	UAudioComponent* C = UGameplayStatics::CreateSound2D(GetGameInstance(), Playlist[0], 1.f, 1.f, 0.f, nullptr, /*bPersistAcrossLevelTransition*/ true, /*bAutoDestroy*/ false);
	if (C) { C->bIsUISound = true; C->bAllowSpatialization = false; }
	return C;
}

void UMoMAudioSubsystem::StartMusic()
{
	if (Playlist.Num() == 0) { return; }
	if (!MusicA) { MusicA = MakeMusicComponent(); }
	if (!MusicB) { MusicB = MakeMusicComponent(); }
	if (!MusicA || !MusicB) { UE_LOG(LogMoM, Warning, TEXT("Music: could not create audio components")); return; }
	if (TrackIndex < 0) { NextTrack(); }
}

void UMoMAudioSubsystem::NextTrack()
{
	if (Playlist.Num() == 0 || !MusicA || !MusicB) { return; }
	TrackIndex = (TrackIndex + 1) % Playlist.Num();
	bAIsActive = !bAIsActive;
	UAudioComponent* In = bAIsActive ? MusicA : MusicB;
	In->SetSound(Playlist[TrackIndex]);
	In->SetVolumeMultiplier(0.001f);
	In->Play();
	FadeAlpha = 0.f;
	TrackTime = 0.f;
	TrackDuration = Playlist[TrackIndex]->GetDuration();
}

void UMoMAudioSubsystem::Tick(float DeltaTime)
{
	if (!MusicA || !MusicB) { return; }
	UAudioComponent* In  = bAIsActive ? MusicA : MusicB;
	UAudioComponent* Out = bAIsActive ? MusicB : MusicA;
	const float Target = MusicVol();

	FadeAlpha = FMath::Min(1.f, FadeAlpha + DeltaTime / FadeSeconds);
	In->SetVolumeMultiplier(FMath::Max(0.001f, Target * FadeAlpha));
	if (Out->IsPlaying())
	{
		Out->SetVolumeMultiplier(FMath::Max(0.001f, Target * (1.f - FadeAlpha)));
		if (FadeAlpha >= 1.f) { Out->Stop(); }
	}

	TrackTime += DeltaTime;
	if (TrackDuration > FadeSeconds * 2.f && TrackTime >= TrackDuration - FadeSeconds)
	{
		NextTrack();
	}
}

void UMoMAudioSubsystem::SetMusicMuted(bool bMuted)
{
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->bMusicMuted = bMuted;
		S->SaveSettings();
	}
	PlayUI(bMuted ? EMoMUISound::ToggleOff : EMoMUISound::ToggleOn);
}

bool UMoMAudioSubsystem::IsMusicMuted() const
{
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	return S && S->bMusicMuted;
}

void UMoMAudioSubsystem::RefreshVolumes()
{
	// Volumes are read every tick; nothing to cache. Kept for Blueprint callers.
}
