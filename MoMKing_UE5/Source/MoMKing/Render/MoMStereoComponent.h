#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MoMStereoComponent.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * التصوير بتقنية النظارة ثلاثية الأبعاد (أحمر / أزرق-سماوي).
 *
 * Real stereo, not a fake filter: two scene captures sit left and right of the game camera
 * (like two human eyes), aimed at the same convergence point. The post-process material
 * M_MoM_Anaglyph puts the LEFT eye in the red channel and the RIGHT eye in green+blue.
 * With red/cyan glasses each eye sees only its own picture, so the brain sees depth.
 *
 * Normal mode: captures are turned off, zero extra cost.
 * Anaglyph mode: about 2x render cost. Use StereoResolutionScale to trade sharpness for speed.
 *
 * The UI (UMG) is not affected, so menus stay sharp and readable in both modes.
 */
UCLASS(ClassGroup = (MoM), meta = (BlueprintSpawnableComponent))
class MOMKING_API UMoMStereoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMoMStereoComponent();

	/** Material created by Content/Python/mom_build_materials.py */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM|Stereo")
	TSoftObjectPtr<UMaterialInterface> AnaglyphMaterial;

	/** Eye separation in cm at StereoDepth = 100. Human eyes are ~6.4 cm apart; a strategy map
	 *  viewed from far away needs a wider "virtual" separation to show depth. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM|Stereo", meta = (ClampMin = "0"))
	float MaxEyeSeparation = 60.f;

	/** Distance (cm) of the zero-parallax plane. Objects here sit "on" the screen.
	 *  0 = use the spring arm / focus distance from the owner if found, else 2000. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM|Stereo")
	float ConvergenceDistance = 0.f;

	/** Render size of each eye relative to the viewport (0.5 = half, faster). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM|Stereo", meta = (ClampMin = "0.25", ClampMax = "1.0"))
	float StereoResolutionScale = 0.75f;

	UFUNCTION(BlueprintCallable, Category = "MoM|Stereo") void SetAnaglyphEnabled(bool bEnable);
	UFUNCTION(BlueprintPure, Category = "MoM|Stereo") bool IsAnaglyphEnabled() const { return bEnabled; }

	/** Called by the camera pawn every frame when the zoom changes. */
	void SetFocusDistance(float InCm) { FocusDistance = InCm; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void ApplyFromSettings();
	void CreateCaptures();
	void ResizeTargets();
	UCameraComponent* FindCamera() const;

	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> LeftEye;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> RightEye;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> LeftRT;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> RightRT;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> AnaglyphMID;

	bool bEnabled = false;
	float FocusDistance = 2000.f;
	FIntPoint LastSize = FIntPoint::ZeroValue;
	FDelegateHandle SettingsHandle;
};
