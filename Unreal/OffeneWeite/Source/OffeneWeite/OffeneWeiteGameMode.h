#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OffeneWeiteGameMode.generated.h"

class AOffeneWeitePlayerCharacter;
class UOffeneWeiteSaveGame;

UCLASS()
class OFFENEWEITE_API AOffeneWeiteGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOffeneWeiteGameMode();
	virtual void BeginPlay() override;
	bool IsMainMenuOpen() const { return bMainMenuOpen; }
	bool HasSavedGame() const { return bHasSavedGame; }
	bool IsWorldStarted() const { return bWorldStarted; }
	float GetMasterVolume() const { return MasterVolume; }
	bool IsBorderlessFullscreen() const { return bBorderlessFullscreen; }
	void StartNewGame();
	void LoadSavedGame();
	void SaveCurrentGame();
	void ContinueGame();
	void ToggleMenu();
	void AdjustMasterVolume(float Delta);
	void SetMasterVolume(float Value);
	void ToggleWindowMode();

private:
	void SetMenuInput(bool bShowMenu);
	void ApplyAudioVolume();
	void ApplyWindowMode();
	AOffeneWeitePlayerCharacter* GetPlayerCharacter() const;
	void ReadSaveSlot();
	UPROPERTY() TObjectPtr<UOffeneWeiteSaveGame> SaveData;
	bool bMainMenuOpen = true;
	bool bWorldStarted = false;
	bool bHasSavedGame = false;
	float MasterVolume = 0.8f;
	bool bBorderlessFullscreen = true;
};
