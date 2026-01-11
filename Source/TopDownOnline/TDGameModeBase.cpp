#include "TDGameModeBase.h"
#include "TDCharacter.h"
#include "TDPlayerController.h"

ATDGameModeBase::ATDGameModeBase()
{
	DefaultPawnClass = ATDCharacter::StaticClass();
	PlayerControllerClass = ATDPlayerController::StaticClass();
}
