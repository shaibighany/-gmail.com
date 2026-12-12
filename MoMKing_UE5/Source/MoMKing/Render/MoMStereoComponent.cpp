#include "Render/MoMStereoComponent.h"
#include "Settings/MoMGameUserSettings.h"
#include "MoMKing.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

UMoMStereoComponent::UMoMStereoComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;   // after the camera has moved
	AnaglyphMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/MoM/Materials/M_MoM_Anaglyph.M_MoM_Anaglyph")));
}

void UMoMStereoComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		SettingsHandle = S->OnMoMSettingsApplied.AddUObject(this, &UMoMStereoComponent::ApplyFromSettings);
	}
	ApplyFromSettings();
}

void UMoMStereoComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		S->OnMoMSettingsApplied.Remove(SettingsHandle);
	}
	Super::EndPlay(Reason);
}

UCameraComponent* UMoMStereoComponent::FindCamera() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UCameraComponent>() : nullptr;
}

void UMoMStereoComponent::ApplyFromSettings()
{
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	SetAnaglyphEnabled(S && S->ViewMode == EMoMViewMode::Anaglyph);
}

void UMoMStereoComponent::CreateCaptures()
{
	UCameraComponent* Cam = FindCamera();
	if (!Cam || LeftEye) { return; }

	auto Make = [this, Cam](const TCHAR* Name) -> USceneCaptureComponent2D*
	{
		USceneCaptureComponent2D* C = NewObject<USceneCaptureComponent2D>(GetOwner(), Name);
		C->SetupAttachment(Cam);
		C->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;  // includes lighting + post process
		C->bCaptureEveryFrame = true;
		C->bCaptureOnMovement = false;
		C->bAlwaysPersistRenderingState = true;   // keeps TAA / Lumen history between frames
		// Each eye gets a clean post-process (no anaglyph blendable, so it never recurses)
		C->PostProcessSettings = FPostProcessSettings();
		C->RegisterComponent();
		return C;
	};
	LeftEye = Make(TEXT("MoM_LeftEye"));
	RightEye = Make(TEXT("MoM_RightEye"));

	UMaterialInterface* Base = AnaglyphMaterial.LoadSynchronous();
	if (!Base)
	{
		UE_LOG(LogMoM, Error, TEXT("M_MoM_Anaglyph not found. Run Content/Python/mom_build_materials.py in the editor."));
		return;
	}
	AnaglyphMID = UMaterialInstanceDynamic::Create(Base, this);
}

void UMoMStereoComponent::ResizeTargets()
{
	FVector2D ViewSize(1920, 1080);
	if (GetWorld() && GetWorld()->GetGameViewport()) { GetWorld()->GetGameViewport()->GetViewportSize(ViewSize); }
	const FIntPoint Size(FMath::Max(64, FMath::RoundToInt(ViewSize.X * StereoResolutionScale)),
	                     FMath::Max(64, FMath::RoundToInt(ViewSize.Y * StereoResolutionScale)));
	if (Size == LastSize && LeftRT) { return; }
	LastSize = Size;

	auto MakeRT = [this, Size](TObjectPtr<UTextureRenderTarget2D>& RT)
	{
		if (!RT) { RT = NewObject<UTextureRenderTarget2D>(this); RT->RenderTargetFormat = RTF_RGBA8; RT->bForceLinearGamma = true; RT->ClearColor = FLinearColor::Black; }
		RT->ResizeTarget(Size.X, Size.Y);
	};
	MakeRT(LeftRT);
	MakeRT(RightRT);
	if (LeftEye)  { LeftEye->TextureTarget = LeftRT; }
	if (RightEye) { RightEye->TextureTarget = RightRT; }
	if (AnaglyphMID)
	{
		AnaglyphMID->SetTextureParameterValue(TEXT("LeftEye"), LeftRT);
		AnaglyphMID->SetTextureParameterValue(TEXT("RightEye"), RightRT);
	}
}

void UMoMStereoComponent::SetAnaglyphEnabled(bool bEnable)
{
	UCameraComponent* Cam = FindCamera();
	if (!Cam) { return; }
	if (bEnable) { CreateCaptures(); ResizeTargets(); }
	if (!AnaglyphMID) { bEnable = false; }

	bEnabled = bEnable;
	if (LeftEye)  { LeftEye->SetVisibility(bEnable);  LeftEye->bCaptureEveryFrame = bEnable; }
	if (RightEye) { RightEye->SetVisibility(bEnable); RightEye->bCaptureEveryFrame = bEnable; }

	FPostProcessSettings& PP = Cam->PostProcessSettings;
	if (AnaglyphMID)
	{
		PP.RemoveBlendable(AnaglyphMID);
		if (bEnable) { PP.AddBlendable(AnaglyphMID, 1.f); }
	}
	SetComponentTickEnabled(bEnable);
	UE_LOG(LogMoM, Log, TEXT("Anaglyph (red/cyan) %s"), bEnable ? TEXT("ON") : TEXT("OFF"));
}

void UMoMStereoComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UCameraComponent* Cam = FindCamera();
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (!bEnabled || !Cam || !LeftEye || !RightEye || !S) { return; }

	ResizeTargets();

	const float Sep = MaxEyeSeparation * FMath::Clamp(S->StereoDepth, 0, 100) / 100.f;
	const float Conv = ConvergenceDistance > 0.f ? ConvergenceDistance : FocusDistance;
	// Toe-in towards the convergence point (small angle, simple and robust).
	const float ToeIn = FMath::RadiansToDegrees(FMath::Atan2(Sep * 0.5f, FMath::Max(Conv, 100.f)));

	LeftEye->SetRelativeLocationAndRotation(FVector(0, -Sep * 0.5f, 0), FRotator(0, ToeIn, 0));
	RightEye->SetRelativeLocationAndRotation(FVector(0, Sep * 0.5f, 0), FRotator(0, -ToeIn, 0));
	LeftEye->FOVAngle = RightEye->FOVAngle = Cam->FieldOfView;

	if (AnaglyphMID)
	{
		const float Style = S->AnaglyphStyle == EMoMAnaglyphStyle::FullColor ? 0.f
		                  : S->AnaglyphStyle == EMoMAnaglyphStyle::HalfColor ? 1.f : 2.f;
		AnaglyphMID->SetScalarParameterValue(TEXT("Style"), Style);
	}
}
