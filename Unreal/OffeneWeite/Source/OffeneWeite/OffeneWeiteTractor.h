#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OffeneWeiteTractor.generated.h"

class UCameraComponent;
class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class AOffeneWeitePlayerCharacter;

UCLASS()
class OFFENEWEITE_API AOffeneWeiteTractor : public APawn
{
	GENERATED_BODY()

public:
	AOffeneWeiteTractor();
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category="Tractor") float GetSpeedKmh() const;
	UFUNCTION(BlueprintPure, Category="Tractor") int32 GetEngineRpm() const;
	UFUNCTION(BlueprintPure, Category="Tractor") bool IsEngineRunning() const { return bEngineRunning; }
	UFUNCTION(BlueprintPure, Category="Tractor") bool IsReverseSelected() const { return bReverse; }
	UFUNCTION(BlueprintPure, Category="Machine") bool IsMachineAttached() const { return bMachineAttached; }
	UFUNCTION(BlueprintPure, Category="Machine") bool IsMachineLowered() const { return bMachineLowered; }
	UFUNCTION(BlueprintPure, Category="Machine") FVector GetMachineMapLocation() const { return MachineMapLocation; }
	void SetDriver(AOffeneWeitePlayerCharacter* NewDriver) { DriverCharacter = NewDriver; }
	void SetReverseSelected(bool bValue) { bReverse = bValue; }
	void SetMachineMapLocation(FVector Location) { MachineMapLocation = Location; if (Machine && !bMachineAttached) Machine->SetWorldLocation(Location); }

protected:
	virtual void BeginPlay() override;

private:
	void SetThrottle(float Value) { Throttle = Value; }
	void SetSteering(float Value) { Steering = Value; }
	void ToggleEngine();
	void ToggleDirection();
	void ToggleMachine();
	void ToggleMachineHeight();
	void ExitVehicle();
	UStaticMeshComponent* AddCube(const TCHAR* Name, FVector Location, FVector Scale);

	UPROPERTY()
	TObjectPtr<UBoxComponent> Root;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Hood;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cab;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Machine;
	UPROPERTY()
	TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<AOffeneWeitePlayerCharacter> DriverCharacter;

	float SpeedCmPerSecond = 0.f;
	float EngineRpm = 0.f;
	float Throttle = 0.f;
	float Steering = 0.f;
	float NoThrottleSeconds = 0.f;
	float EngineStartTime = 0.f;
	float EngineHours = 0.f;
	float SaveHoursTime = 0.f;
	bool bEngineRunning = false;
	bool bReverse = false;
	bool bMachineAttached = false;
	bool bMachineLowered = false;
	FVector MachineMapLocation = FVector(1200.f, 900.f, 0.f);
};
