#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Game/MoMPlayerController.h"
#include "MoMGameModes.generated.h"

/** Same controller, but opens the main menu on start. */
UCLASS()
class MOMKING_API AMoMMenuPlayerController : public AMoMPlayerController
{
	GENERATED_BODY()
public:
	AMoMMenuPlayerController() { bShowMainMenu = true; }
};

/** Main menu level: video background + UMG main menu. */
UCLASS()
class MOMKING_API AMoMMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMoMMenuGameMode();
};

/** Battle level: 3D strategy camera with normal / anaglyph view. */
UCLASS()
class MOMKING_API AMoMGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMoMGameMode();
};
