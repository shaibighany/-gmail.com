#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MoMCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UMoMStereoComponent;

/**
 * 3D strategy camera over the hex map: pan, zoom, orbit.
 * The orbit range follows "لقطات التصوير" (90 / 180 / 360 / custom 0-360).
 */
UCLASS()
class MOMKING_API AMoMCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	AMoMCameraPawn();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoM") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoM") TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoM") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoM") TObjectPtr<UMoMStereoComponent> Stereo;

	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float PanSpeed = 2500.f;
	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float RotateSpeed = 90.f;
	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float ZoomStep = 400.f;
	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float MinZoom = 800.f;
	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float MaxZoom = 6000.f;
	UPROPERTY(EditAnywhere, Category = "MoM|Camera") float Pitch = -55.f;

	void AddPan(const FVector2D& Dir) { PendingPan += Dir; }
	void AddRotate(float Dir) { PendingRotate += Dir; }
	void Zoom(float Dir);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	FVector2D PendingPan = FVector2D::ZeroVector;
	float PendingRotate = 0.f;
	float TargetZoom = 2500.f;
	float StartYaw = 0.f;
	float YawOffset = 0.f;
};
