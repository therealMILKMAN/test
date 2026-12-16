#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteHUD.h"
#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteSaveGame.h"
#include "OffeneWeiteTractor.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AOffeneWeiteGameMode::AOffeneWeiteGameMode()
{
	DefaultPawnClass = AOffeneWeitePlayerCharacter::StaticClass();
	HUDClass = AOffeneWeiteHUD::StaticClass();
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
		PC->bShowMouseCursor = bShowMenu;
		if (bShowMenu) PC->SetInputMode(FInputModeGameAndUI());
		else PC->SetInputMode(FInputModeGameOnly());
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
			Player->SetActorLocation(SaveData->PlayerLocation, false, nullptr, ETeleportType::TeleportPhysics);
			Player->StartWorld();
			bWorldStarted = true;
		}
	}
	if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
	{
		if (AOffeneWeiteTractor* Tractor = Player->GetTractor())
		{
			Tractor->SetActorLocation(SaveData->TractorLocation, false, nullptr, ETeleportType::TeleportPhysics);
			Tractor->SetReverseSelected(SaveData->bReverseSelected);
			Tractor->SetMachineMapLocation(SaveData->MachineLocation);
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
	if (bWorldStarted)
	{
		if (AOffeneWeitePlayerCharacter* Player = GetPlayerCharacter())
		{
			SaveData->PlayerLocation = Player->GetActorLocation();
			if (AOffeneWeiteTractor* Tractor = Player->GetTractor())
			{
				SaveData->TractorLocation = Tractor->GetActorLocation();
				SaveData->MachineLocation = Tractor->GetMachineMapLocation();
				SaveData->bReverseSelected = Tractor->IsReverseSelected();
			}
			SaveData->bHasGameSave = true;
			bHasSavedGame = true;
		}
	}
	UGameplayStatics::SaveGameToSlot(SaveData, TEXT("OffeneWeite"), 0);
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
		Settings->ApplySettings(false);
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
		bHasSavedGame = SaveData->bHasGameSave;
	}
}
