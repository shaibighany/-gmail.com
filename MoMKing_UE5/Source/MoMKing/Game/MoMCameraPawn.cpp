#include "Game/MoMCameraPawn.h"
#include "Render/MoMStereoComponent.h"
#include "Settings/MoMGameUserSettings.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

AMoMCameraPawn::AMoMCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(Root);
	Arm->bDoCollisionTest = false;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 8.f;
	Arm->TargetArmLength = TargetZoom;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm);
	Camera->FieldOfView = 55.f;
	Stereo = CreateDefaultSubobject<UMoMStereoComponent>(TEXT("Stereo"));
}

void AMoMCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	StartYaw = GetActorRotation().Yaw;
	Arm->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
}

void AMoMCameraPawn::Zoom(float Dir)
{
	TargetZoom = FMath::Clamp(TargetZoom - Dir * ZoomStep, MinZoom, MaxZoom);
}

void AMoMCameraPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Orbit, clamped to the selected camera shot range
	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	const float Orbit = S ? S->GetCameraOrbitDegrees() : 360.f;
	YawOffset += PendingRotate * RotateSpeed * DeltaTime;
	if (Orbit < 359.f) { YawOffset = FMath::Clamp(YawOffset, -Orbit * 0.5f, Orbit * 0.5f); }
	else { YawOffset = FRotator::NormalizeAxis(YawOffset); }
	SetActorRotation(FRotator(0.f, StartYaw + YawOffset, 0.f));

	// Pan relative to where the camera looks; faster when zoomed out
	const FVector2D P = PendingPan.GetSafeNormal() * FMath::Min(1.f, PendingPan.Size());
	const float Speed = PanSpeed * (Arm->TargetArmLength / 2500.f);
	AddActorWorldOffset((GetActorForwardVector() * P.Y + GetActorRightVector() * P.X) * Speed * DeltaTime);

	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, TargetZoom, DeltaTime, 6.f);
	Stereo->SetFocusDistance(Arm->TargetArmLength);

	PendingPan = FVector2D::ZeroVector;
	PendingRotate = 0.f;
}
