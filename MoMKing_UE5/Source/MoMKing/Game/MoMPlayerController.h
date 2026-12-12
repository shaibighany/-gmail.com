#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "MoMPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UMoMMainMenuWidget;
class UMoMSettingsWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoMAction, FName, Action);

/**
 * Builds every input action at runtime from the saved key bindings (no input assets needed),
 * so the remap screen in settings works for keyboard/mouse and Xbox/PlayStation controllers.
 * Gameplay code (or Blueprints) listens to OnMoMAction.
 */
UCLASS()
class MOMKING_API AMoMPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMoMPlayerController();

	/** true in the main-menu level: shows the main menu on start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoM") bool bShowMainMenu = false;

	UPROPERTY(BlueprintAssignable, Category = "MoM|Input") FOnMoMAction OnMoMAction;

	UFUNCTION(BlueprintCallable, Category = "MoM|UI") void OpenSettings();
	UFUNCTION(BlueprintCallable, Category = "MoM|UI") void CloseSettings();
	UFUNCTION(BlueprintCallable, Category = "MoM") void TakeScreenshot();

	/** Rebuilds key mappings after the player changed them. */
	void RebuildMappings();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void CreateActions();
	void OnDigital(const FInputActionInstance& Instance);
	void OnStick(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);

	UPROPERTY(Transient) TMap<FName, TObjectPtr<UInputAction>> Actions;
	UPROPERTY(Transient) TObjectPtr<UInputAction> StickAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Context;

	UPROPERTY(Transient) TObjectPtr<UMoMMainMenuWidget> MainMenu;
	UPROPERTY(Transient) TObjectPtr<UMoMSettingsWidget> SettingsWidget;
};
