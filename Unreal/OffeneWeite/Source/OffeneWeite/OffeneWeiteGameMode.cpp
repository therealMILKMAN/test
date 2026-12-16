#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteHUD.h"
#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteTractor.h"

AOffeneWeiteGameMode::AOffeneWeiteGameMode()
{
	DefaultPawnClass = AOffeneWeitePlayerCharacter::StaticClass();
	HUDClass = AOffeneWeiteHUD::StaticClass();
}
