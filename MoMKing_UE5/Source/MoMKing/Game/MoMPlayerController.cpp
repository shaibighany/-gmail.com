#include "Game/MoMPlayerController.h"
#include "Game/MoMCameraPawn.h"
#include "Input/MoMInputActions.h"
#include "Settings/MoMGameUserSettings.h"
#include "Audio/MoMAudioSubsystem.h"
#include "UI/MoMCursorSubsystem.h"
#include "UI/MoMMainMenuWidget.h"
#include "UI/MoMSettingsWidget.h"
#include "MoMKing.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UnrealClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Blueprint/UserWidget.h"

AMoMPlayerController::AMoMPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AMoMPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) { return; }

	RebuildMappings();
	UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	if (S) { S->ApplyMoMSettings(); }     // resolution, brightness, stereo, cursor

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMoMCursorSubsystem* Cursor = GI->GetSubsystem<UMoMCursorSubsystem>()) { Cursor->ApplyCursorSet(); }
		if (UMoMAudioSubsystem* Audio = GI->GetSubsystem<UMoMAudioSubsystem>()) { Audio->StartMusic(); }
	}

	if (bShowMainMenu)
	{
		MainMenu = CreateWidget<UMoMMainMenuWidget>(this, UMoMMainMenuWidget::StaticClass());
		MainMenu->AddToViewport(0);
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

void AMoMPlayerController::CreateActions()
{
	if (Context) { return; }
	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_MoM_Runtime"));

	for (const MoMInput::FActionInfo& Info : MoMInput::GetRemappableActions())
	{
		UInputAction* A = NewObject<UInputAction>(this, Info.Name);
		A->ValueType = EInputActionValueType::Boolean;
		Actions.Add(Info.Name, A);
	}
	StickAction = NewObject<UInputAction>(this, TEXT("IA_Stick"));
	StickAction->ValueType = EInputActionValueType::Axis2D;
	LookAction = NewObject<UInputAction>(this, TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis1D;
}

void AMoMPlayerController::RebuildMappings()
{
	CreateActions();
	Context->UnmapAll();

	const UMoMGameUserSettings* S = UMoMGameUserSettings::Get();
	const TArray<FMoMKeyBinding> Bindings = S ? S->KeyBindings : MoMInput::GetDefaultBindings();
	for (const FMoMKeyBinding& B : Bindings)
	{
		// Both layouts stay active at the same time, so plugging in a controller just works.
		if (!B.Key.IsValid()) { continue; }
		if (TObjectPtr<UInputAction>* A = Actions.Find(B.Action)) { Context->MapKey(*A, B.Key); }
	}

	// Fixed analog: left stick = pan (2D), right stick X = orbit
	Context->MapKey(StickAction, EKeys::Gamepad_Left2D);
	Context->MapKey(LookAction, EKeys::Gamepad_RightX);

	if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Sub->RemoveMappingContext(Context);
		Sub->AddMappingContext(Context, 0);
	}
}

void AMoMPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	CreateActions();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC)
	{
		UE_LOG(LogMoM, Error, TEXT("Enhanced Input is not the default input component. Check Config/DefaultInput.ini."));
		return;
	}
	for (auto& Pair : Actions)
	{
		EIC->BindAction(Pair.Value, ETriggerEvent::Triggered, this, &AMoMPlayerController::OnDigital);
		EIC->BindAction(Pair.Value, ETriggerEvent::Started, this, &AMoMPlayerController::OnDigital);
	}
	EIC->BindAction(StickAction, ETriggerEvent::Triggered, this, &AMoMPlayerController::OnStick);
	EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMoMPlayerController::OnLook);

	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get())
	{
		if (!S->OnMoMSettingsApplied.IsBoundToObject(this))
		{
			S->OnMoMSettingsApplied.AddUObject(this, &AMoMPlayerController::RebuildMappings);
		}
	}
	RebuildMappings();
}

void AMoMPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UMoMGameUserSettings* S = UMoMGameUserSettings::Get()) { S->OnMoMSettingsApplied.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void AMoMPlayerController::OnDigital(const FInputActionInstance& Instance)
{
	const FName Name = Instance.GetSourceAction() ? Instance.GetSourceAction()->GetFName() : NAME_None;
	const bool bStarted = Instance.GetTriggerEvent() == ETriggerEvent::Started;
	AMoMCameraPawn* Cam = Cast<AMoMCameraPawn>(GetPawn());

	// Held actions (every frame)
	if (!bStarted)
	{
		if (!Cam) { return; }
		if (Name == MoMInput::MoveUp)         { Cam->AddPan(FVector2D(0, 1)); }
		else if (Name == MoMInput::MoveDown)  { Cam->AddPan(FVector2D(0, -1)); }
		else if (Name == MoMInput::MoveLeft)  { Cam->AddPan(FVector2D(-1, 0)); }
		else if (Name == MoMInput::MoveRight) { Cam->AddPan(FVector2D(1, 0)); }
		else if (Name == MoMInput::RotateLeft)  { Cam->AddRotate(-1.f); }
		else if (Name == MoMInput::RotateRight) { Cam->AddRotate(1.f); }
		return;
	}

	// Pressed once
	if (Name == MoMInput::ZoomIn && Cam)        { Cam->Zoom(1.f); }
	else if (Name == MoMInput::ZoomOut && Cam)  { Cam->Zoom(-1.f); }
	else if (Name == MoMInput::Settings)        { SettingsWidget && SettingsWidget->IsInViewport() ? CloseSettings() : OpenSettings(); }
	else if (Name == MoMInput::Back && SettingsWidget && SettingsWidget->IsInViewport()) { CloseSettings(); }
	else if (Name == MoMInput::Screenshot)      { TakeScreenshot(); }

	OnMoMAction.Broadcast(Name);   // gameplay hooks (grab, command, end turn, ...)
}

void AMoMPlayerController::OnStick(const FInputActionValue& Value)
{
	if (AMoMCameraPawn* Cam = Cast<AMoMCameraPawn>(GetPawn())) { Cam->AddPan(Value.Get<FVector2D>()); }
}

void AMoMPlayerController::OnLook(const FInputActionValue& Value)
{
	if (AMoMCameraPawn* Cam = Cast<AMoMCameraPawn>(GetPawn())) { Cam->AddRotate(Value.Get<float>()); }
}

void AMoMPlayerController::OpenSettings()
{
	if (!SettingsWidget) { SettingsWidget = CreateWidget<UMoMSettingsWidget>(this, UMoMSettingsWidget::StaticClass()); }
	if (!SettingsWidget->IsInViewport()) { SettingsWidget->AddToViewport(10); }
	if (UMoMAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<UMoMAudioSubsystem>()) { Audio->PlayUI(EMoMUISound::Open); }
}

void AMoMPlayerController::CloseSettings()
{
	if (SettingsWidget) { SettingsWidget->RemoveFromParent(); }
	if (UMoMAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<UMoMAudioSubsystem>()) { Audio->PlayUI(EMoMUISound::Close); }
}

void AMoMPlayerController::TakeScreenshot()
{
	// Saved to <Project>/Saved/Screenshots/<Platform>/ . UI is included; use HighResShot 2 in the console for a 2x shot without UI.
	FScreenshotRequest::RequestScreenshot(/*bShowUI*/ true);
	if (UMoMAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<UMoMAudioSubsystem>()) { Audio->PlayUI(EMoMUISound::Tick); }
}
