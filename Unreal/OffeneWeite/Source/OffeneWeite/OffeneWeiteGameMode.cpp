#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteHUD.h"
#include "OffeneWeiteTractor.h"

AOffeneWeiteGameMode::AOffeneWeiteGameMode()
{
	DefaultPawnClass = AOffeneWeiteTractor::StaticClass();
	HUDClass = AOffeneWeiteHUD::StaticClass();
}
