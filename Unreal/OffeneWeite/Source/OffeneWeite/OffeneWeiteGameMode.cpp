#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteHUD.h"
#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteSaveGame.h"
#include "OffeneWeiteSoilField.h"
#include "OffeneWeiteTractor.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

AOffeneWeiteGameMode::AOffeneWeiteGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AOffeneWeitePlayerCharacter::StaticClass();
	HUDClass = AOffeneWeiteHUD::StaticClass();
}

void AOffeneWeiteGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bWorldStarted) return;
	static constexpr float SecondsPerDay = 24.f * 60.f * 60.f;
	static constexpr float TimeMultipliers[] = { 0.f, 1.f, 4.f, 16.f, 64.f, 256.f };
	TimeOfDaySeconds += DeltaSeconds * TimeMultipliers[FMath::Clamp(TimeSpeedIndex, 0, UE_ARRAY_COUNT(TimeMultipliers) - 1)];
	while (TimeOfDaySeconds >= SecondsPerDay)
	{
		TimeOfDaySeconds -= SecondsPerDay;
		AdvanceCalendarDate();
	}
	SoilAutosaveSeconds += DeltaSeconds;
	AOffeneWeiteSoilField* SoilField = AOffeneWeiteSoilField::Find(GetWorld());
	if (SoilField && SoilField->HasUnsavedSoil() && SoilAutosaveSeconds >= 5.f)
	{
		SoilAutosaveSeconds = 0.f;
		SaveCurrentGame();
	}
	else if (SoilAutosaveSeconds >= 30.f)
	{
		SoilAutosaveSeconds = 0.f;
		SaveCurrentGame();
	}
}

float AOffeneWeiteGameMode::GetTimeSpeedMultiplier() const
{
	static constexpr float TimeMultipliers[] = { 0.f, 1.f, 4.f, 16.f, 64.f, 256.f };
	return TimeMultipliers[FMath::Clamp(TimeSpeedIndex, 0, UE_ARRAY_COUNT(TimeMultipliers) - 1)];
}

void AOffeneWeiteGameMode::AdjustTimeSpeed(int32 Direction)
{
	TimeSpeedIndex = FMath::Clamp(TimeSpeedIndex + FMath::Sign(Direction), 0, 5);
	SaveCurrentGame();
}

void AOffeneWeiteGameMode::ResetCalendar()
{
	CalendarYear = 2025;
	CalendarMonth = 1;
	CalendarDay = 1;
	TimeOfDaySeconds = 12.f * 60.f * 60.f;
	TimeSpeedIndex = 1;
}

void AOffeneWeiteGameMode::AdvanceCalendarDate()
{
	if (CalendarDay == 1) CalendarDay = 10;
	else if (CalendarDay == 10) CalendarDay = 20;
	else
	{
		CalendarDay = 1;
		if (++CalendarMonth > 12)
		{
			CalendarMonth = 1;
			++CalendarYear;
		}
	}
}

void AOffeneWeiteGameMode::BeginPlay()
{
	Super::BeginPlay();
	ReadSaveSlot();
	SetMenuInput(true);
	ApplyAudioVolume();
	ApplyWindowMode();
}

AOffeneWeitePlayerCharacter* AOffeneWeiteGameMode::GetPlayerCharacter() const
{
	if (!GetWorld()) return nullptr;
	for (TActorIterator<AOffeneWeitePlayerCharacter> It(GetWorld()); It; ++It) return *It;
	return nullptr;
}

void AOffeneWeiteGameMode::SetMenuInput(bool bShowMenu)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = bShowMenu;
		PC->SetIgnoreMoveInput(bShowMenu);
		PC->SetIgnoreLookInput(bShowMenu);
	}
}

void AOffeneWeiteGameMode::StartNewGame()
{
	if (bWorldStarted) { ContinueGame(); return; }
	if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->StartWorld();
		ResetCalendar();
		if (AOffeneWeiteSoilField* SoilField = AOffeneWeiteSoilField::Find(GetWorld()))
			SoilField->ClearCultivatedSoil();
		if (SaveData) SaveData->CultivatedSoilData.Reset();
		bWorldStarted = true;
		bMainMenuOpen = false;
		SetMenuInput(false);
	}
}

void AOffeneWeiteGameMode::LoadSavedGame()
{
	if (!bHasSavedGame || !SaveData) return;
	if (!bWorldStarted)
	{
		if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
		{
			Player->StartWorld();
			bWorldStarted = true;
		}
	}
	if (SaveData->bHasCalendarSave)
	{
		CalendarYear = FMath::Max(1, SaveData->CalendarYear);
		CalendarMonth = FMath::Clamp(SaveData->CalendarMonth, 1, 12);
		CalendarDay = SaveData->CalendarDay == 1 || SaveData->CalendarDay == 10 || SaveData->CalendarDay == 20 ? SaveData->CalendarDay : 1;
		TimeOfDaySeconds = FMath::Clamp(SaveData->TimeOfDaySeconds, 0, 86399);
		TimeSpeedIndex = FMath::Clamp(SaveData->TimeSpeedIndex, 0, 5);
	}
	if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
	{
		Player->SetActorLocation(SaveData->PlayerLocation, false, nullptr, ETeleportType::TeleportPhysics);
		Player->SetCameraSensitivity(SaveData->CameraSensitivity);
		if (AOffeneWeiteSoilField* SoilField = AOffeneWeiteSoilField::Find(GetWorld()))
			SoilField->ImportCultivatedSoil(SaveData->CultivatedSoilData);
		const TArray<TObjectPtr<AOffeneWeiteTractor>>& Tractors = Player->GetTractors();
		for (int32 Index = 0; Index < Tractors.Num(); ++Index)
		{
			AOffeneWeiteTractor* Tractor = Tractors[Index];
			if (!Tractor) continue;
			const FVector Location = SaveData->TractorLocations.IsValidIndex(Index)
				? SaveData->TractorLocations[Index]
				: Index == 0 ? SaveData->TractorLocation : Tractor->GetActorLocation();
			Tractor->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
			Tractor->SetCameraSensitivity(SaveData->CameraSensitivity);
			const FVector MachineLocation = SaveData->MachineLocations.IsValidIndex(Index)
				? SaveData->MachineLocations[Index]
				: Index == 0 ? SaveData->MachineLocation : Tractor->GetMachineMapLocation();
			if (SaveData->TractorDirections.IsValidIndex(Index)) Tractor->SetReverseSelected(SaveData->TractorDirections[Index] != 0);
			else if (Index == 0) Tractor->SetReverseSelected(SaveData->bReverseSelected);
			const bool bAttached = SaveData->MachineAttachedStates.IsValidIndex(Index) && SaveData->MachineAttachedStates[Index] != 0;
			const bool bLowered = SaveData->MachineLoweredStates.IsValidIndex(Index) && SaveData->MachineLoweredStates[Index] != 0;
			const bool bSeederActive = SaveData->SeederActiveStates.IsValidIndex(Index) && SaveData->SeederActiveStates[Index] != 0;
			Tractor->RestoreMachineState(bAttached, bLowered, bSeederActive, MachineLocation);
		}
		Player->SetActiveTractorIndex(SaveData->ActiveTractorIndex);
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (SaveData->bWasDriving)
			{
				if (AOffeneWeiteTractor* Tractor = Player->GetTractor())
				{
					Tractor->SetDriver(Player);
					Tractor->SetDriverVisible(true);
					PC->Possess(Tractor);
					Player->SetDrivingState(true);
				}
			}
			else
			{
				PC->Possess(Player);
				Player->SetDrivingState(false);
			}
		}
	}
	bMainMenuOpen = false;
	SetMenuInput(false);
}

void AOffeneWeiteGameMode::SaveCurrentGame()
{
	if (SaveData == nullptr) SaveData = Cast<UOffeneWeiteSaveGame>(UGameplayStatics::CreateSaveGameObject(UOffeneWeiteSaveGame::StaticClass()));
	if (!SaveData) return;
	SaveData->MasterVolume = MasterVolume;
	SaveData->bBorderlessFullscreen = bBorderlessFullscreen;
	SaveData->CameraSensitivity = CameraSensitivity;
	SaveData->CalendarYear = CalendarYear;
	SaveData->CalendarMonth = CalendarMonth;
	SaveData->CalendarDay = CalendarDay;
	SaveData->TimeOfDaySeconds = FMath::FloorToInt(TimeOfDaySeconds);
	SaveData->TimeSpeedIndex = TimeSpeedIndex;
	SaveData->bHasCalendarSave = true;
	AOffeneWeiteSoilField* SoilField = bWorldStarted ? AOffeneWeiteSoilField::Find(GetWorld()) : nullptr;
	bool bSoilExportSucceeded = true;
	if (bWorldStarted)
	{
		if (SoilField) bSoilExportSucceeded = SoilField->ExportCultivatedSoil(SaveData->CultivatedSoilData);
		if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
		{
			SaveData->PlayerLocation = Player->GetActorLocation();
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			SaveData->bWasDriving = PC && Cast<AOffeneWeiteTractor>(PC->GetPawn());
			SaveData->ActiveTractorIndex = Player->GetActiveTractorIndex();
		SaveData->TractorLocations.Reset();
		SaveData->MachineLocations.Reset();
		SaveData->TractorDirections.Reset();
		SaveData->MachineAttachedStates.Reset();
		SaveData->MachineLoweredStates.Reset();
		SaveData->SeederActiveStates.Reset();
			for (AOffeneWeiteTractor* Tractor : Player->GetTractors())
			{
				if (!Tractor) continue;
			SaveData->TractorLocations.Add(Tractor->GetActorLocation());
			SaveData->MachineLocations.Add(Tractor->GetMachineMapLocation());
			SaveData->TractorDirections.Add(Tractor->IsReverseSelected() ? 1 : 0);
			SaveData->MachineAttachedStates.Add(Tractor->IsMachineAttached() ? 1 : 0);
			SaveData->MachineLoweredStates.Add(Tractor->IsMachineLowered() ? 1 : 0);
			SaveData->SeederActiveStates.Add(Tractor->IsSeederActive() ? 1 : 0);
				if (Tractor->GetVehicleIndex() == 0)
				{
				SaveData->TractorLocation = Tractor->GetActorLocation();
				SaveData->MachineLocation = Tractor->GetMachineMapLocation();
				SaveData->bReverseSelected = Tractor->IsReverseSelected();
				}
			}
			SaveData->bHasGameSave = true;
			bHasSavedGame = true;
		}
	}
	if (bSoilExportSucceeded && UGameplayStatics::SaveGameToSlot(SaveData, TEXT("OffeneWeite"), 0) && SoilField)
		SoilField->MarkSoilSaved();
}

void AOffeneWeiteGameMode::ContinueGame()
{
	if (!bWorldStarted) return;
	bMainMenuOpen = false;
	SetMenuInput(false);
}

void AOffeneWeiteGameMode::ToggleMenu()
{
	if (!bWorldStarted) return;
	bMainMenuOpen = !bMainMenuOpen;
	SetMenuInput(bMainMenuOpen);
}

void AOffeneWeiteGameMode::AdjustMasterVolume(float Delta)
{
	MasterVolume = FMath::Clamp(MasterVolume + Delta, 0.f, 1.f);
	ApplyAudioVolume();
	SaveCurrentGame();
}

void AOffeneWeiteGameMode::SetMasterVolume(float Value)
{
	MasterVolume = FMath::Clamp(Value, 0.f, 1.f);
	ApplyAudioVolume();
	SaveCurrentGame();
}

void AOffeneWeiteGameMode::SetCameraSensitivity(float Value)
{
	CameraSensitivity = FMath::Clamp(Value, .2f, 3.f);
	if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter()) Player->SetCameraSensitivity(CameraSensitivity);
	SaveCurrentGame();
}

void AOffeneWeiteGameMode::ToggleWindowMode()
{
	bBorderlessFullscreen = !bBorderlessFullscreen;
	ApplyWindowMode();
	SaveCurrentGame();
}

void AOffeneWeiteGameMode::ApplyAudioVolume()
{
	if (GetWorld())
	{
		FAudioDeviceHandle Handle = GetWorld()->GetAudioDevice();
		if (Handle.IsValid())
			if (FAudioDevice* Device = Handle.GetAudioDevice()) Device->SetTransientPrimaryVolume(MasterVolume);
	}
}

void AOffeneWeiteGameMode::ApplyWindowMode()
{
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* Settings = GEngine->GetGameUserSettings();
		Settings->SetFullscreenMode(bBorderlessFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		Settings->SetScreenResolution(Settings->GetScreenResolution());
		Settings->ApplySettings(true);
		Settings->SaveSettings();
	}
}

void AOffeneWeiteGameMode::ReadSaveSlot()
{
	if (UGameplayStatics::DoesSaveGameExist(TEXT("OffeneWeite"), 0))
		SaveData = Cast<UOffeneWeiteSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("OffeneWeite"), 0));
	if (SaveData)
	{
		MasterVolume = SaveData->MasterVolume;
		bBorderlessFullscreen = SaveData->bBorderlessFullscreen;
		CameraSensitivity = FMath::Clamp(SaveData->CameraSensitivity, .2f, 3.f);
		if (SaveData->bHasCalendarSave)
		{
			CalendarYear = FMath::Max(1, SaveData->CalendarYear);
			CalendarMonth = FMath::Clamp(SaveData->CalendarMonth, 1, 12);
			CalendarDay = SaveData->CalendarDay == 1 || SaveData->CalendarDay == 10 || SaveData->CalendarDay == 20 ? SaveData->CalendarDay : 1;
			TimeOfDaySeconds = FMath::Clamp(SaveData->TimeOfDaySeconds, 0, 86399);
			TimeSpeedIndex = FMath::Clamp(SaveData->TimeSpeedIndex, 0, 5);
		}
		bHasSavedGame = SaveData->bHasGameSave;
	}
}

void AOffeneWeiteGameMode::QuitGame()
{
	SaveCurrentGame();
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
}
