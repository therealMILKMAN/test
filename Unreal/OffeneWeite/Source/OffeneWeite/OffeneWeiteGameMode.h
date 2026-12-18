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
	virtual void Tick(float DeltaSeconds) override;
	bool IsMainMenuOpen() const { return bMainMenuOpen; }
	bool HasSavedGame() const { return bHasSavedGame; }
	bool IsWorldStarted() const { return bWorldStarted; }
	float GetMasterVolume() const { return MasterVolume; }
	float GetCameraSensitivity() const { return CameraSensitivity; }
	bool IsBorderlessFullscreen() const { return bBorderlessFullscreen; }
	int32 GetCalendarYear() const { return CalendarYear; }
	int32 GetCalendarMonth() const { return CalendarMonth; }
	int32 GetCalendarDay() const { return CalendarDay; }
	int32 GetCalendarSerialDay() const;
	int32 GetCropSimulationDay() const { return CropSimulationDay; }
	int32 GetTimeOfDaySeconds() const { return TimeOfDaySeconds; }
	int32 GetTimeSpeedIndex() const { return TimeSpeedIndex; }
	float GetTimeSpeedMultiplier() const;
	void AdjustTimeSpeed(int32 Direction);
	void AdjustCropSimulationDay(int32 Direction);
	void StartNewGame();
	void LoadSavedGame();
	void SaveCurrentGame();
	void ContinueGame();
	void ToggleMenu();
	void AdjustMasterVolume(float Delta);
	void SetMasterVolume(float Value);
	void SetCameraSensitivity(float Value);
	void ToggleWindowMode();
	void QuitGame();

private:
	void SetMenuInput(bool bShowMenu);
	void ApplyAudioVolume();
	void ApplyWindowMode();
	AOffeneWeitePlayerCharacter* GetPlayerCharacter() const;
	void ReadSaveSlot();
	void AdvanceCalendarDate();
	void ResetCalendar();
	UPROPERTY() TObjectPtr<UOffeneWeiteSaveGame> SaveData;
	bool bMainMenuOpen = true;
	bool bWorldStarted = false;
	bool bHasSavedGame = false;
	float MasterVolume = 0.8f;
	float CameraSensitivity = 1.f;
	bool bBorderlessFullscreen = true;
	float SoilAutosaveSeconds = 0.f;
	int32 CalendarYear = 2025;
	int32 CalendarMonth = 1;
	int32 CalendarDay = 1;
	int32 CropSimulationDay = 0;
	int32 TimeSpeedIndex = 1;
	float TimeOfDaySeconds = 43200.f;
};
