#include "Game/MoMGameModes.h"
#include "Game/MoMPlayerController.h"
#include "Game/MoMCameraPawn.h"

AMoMMenuGameMode::AMoMMenuGameMode()
{
	PlayerControllerClass = AMoMMenuPlayerController::StaticClass();
	DefaultPawnClass = AMoMCameraPawn::StaticClass();   // lets a 3D scene sit behind the menu too
}

AMoMGameMode::AMoMGameMode()
{
	PlayerControllerClass = AMoMPlayerController::StaticClass();
	DefaultPawnClass = AMoMCameraPawn::StaticClass();
}
