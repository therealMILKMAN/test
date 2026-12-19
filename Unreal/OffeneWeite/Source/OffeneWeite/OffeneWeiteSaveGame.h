#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "OffeneWeiteSaveGame.generated.h"

UCLASS()
class OFFENEWEITE_API UOffeneWeiteSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() FVector PlayerLocation = FVector::ZeroVector;
	UPROPERTY() FVector TractorLocation = FVector::ZeroVector;
	UPROPERTY() FVector MachineLocation = FVector::ZeroVector;
	UPROPERTY() TArray<FVector> TractorLocations;
	UPROPERTY() TArray<FVector> MachineLocations;
	UPROPERTY() TArray<uint8> TractorDirections;
	UPROPERTY() TArray<uint8> MachineAttachedStates;
	UPROPERTY() TArray<uint8> MachineLoweredStates;
	UPROPERTY() TArray<uint8> SeederActiveStates;
	UPROPERTY() TArray<uint8> CultivatedSoilData;
	UPROPERTY() int32 CalendarYear = 2025;
	UPROPERTY() int32 CalendarMonth = 1;
	UPROPERTY() int32 CalendarDay = 1;
	UPROPERTY() int32 TimeOfDaySeconds = 43200;
	UPROPERTY() int32 TimeSpeedIndex = 1;
	UPROPERTY() bool bHasCalendarSave = false;
	UPROPERTY() int32 CropSimulationDay = 0;
	UPROPERTY() bool bHasCropSimulationDay = false;
	UPROPERTY() int32 ActiveTractorIndex = 0;
	UPROPERTY() float CameraSensitivity = 1.f;
	UPROPERTY() bool bWasDriving = false;
	UPROPERTY() float MasterVolume = 0.8f;
	UPROPERTY() bool bBorderlessFullscreen = true;
	UPROPERTY() bool bReverseSelected = false;
	UPROPERTY() bool bHasGameSave = false;
};
