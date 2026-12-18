#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "OffeneWeiteHUD.generated.h"

UCLASS()
class OFFENEWEITE_API AOffeneWeiteHUD : public AHUD
{
	GENERATED_BODY()
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

private:
	void HandleMenuClick();
	void HandleMenuToggle();
	void HandleMapToggle();
	void HandleTimeSlower();
	void HandleTimeFaster();
	void HandleEnterVehicle();
	void ZoomFieldMap(float Direction);
	void HandleCapturedKey(FKey Key);
	void DrawMainMenu();
	void DrawKeyBindingsMenu();
	bool bKeyBindingsOpen = false;
	bool bBindingsSecondPage = false;
	bool bMapOpen = false;
	float MapMetersVisible = 4000.f;
	bool bWaitingForBinding = false;
	int32 PendingBindingIndex = INDEX_NONE;
};
