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
	UPROPERTY() float MasterVolume = 0.8f;
	UPROPERTY() bool bBorderlessFullscreen = true;
	UPROPERTY() bool bReverseSelected = false;
	UPROPERTY() bool bHasGameSave = false;
};
