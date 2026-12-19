#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OffeneWeiteTractor.generated.h"

class UCameraComponent;
class UChildActorComponent;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class USceneComponent;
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
	UFUNCTION(BlueprintPure, Category="Seeder") bool IsSeederAttached() const { return bMachineAttached; }
	UFUNCTION(BlueprintPure, Category="Seeder") bool IsSeederActive() const { return bSeederActive; }
	UFUNCTION(BlueprintPure, Category="Machine") FVector GetMachineMapLocation() const { return MachineMapLocation; }
	float GetEntryDistance2D(const FVector& WorldLocation) const;
	void RequestExitVehicle() { ExitVehicle(); }
	void SetDriver(AOffeneWeitePlayerCharacter* NewDriver) { DriverCharacter = NewDriver; }
	void SetVehicleIndex(int32 Value);
	void SetDriverVisible(bool bVisible);
	void SetImplementVisible(bool bVisible);
	void SetSeederActive(bool bActive);
	void RestoreMachineState(bool bAttached, bool bLowered, bool bSeederActive, FVector Location);
	void SetReverseSelected(bool bValue) { bReverse = bValue; }
	void SetMachineMapLocation(FVector Location);
	void SetCameraSensitivity(float Value) { CameraSensitivity = FMath::Clamp(Value, .2f, 3.f); }
	int32 GetVehicleIndex() const { return VehicleIndex; }

protected:
	virtual void BeginPlay() override;

private:
	void SetThrottle(float Value) { Throttle = Value; }
	void SetSteering(float Value) { Steering = Value; }
	void ToggleEngine();
	void ToggleDirection();
	void ToggleMachine();
	void ToggleMachineHeight();
	void ToggleSeeder();
	void ExitVehicle();
	void SwitchVehicle();
	void ZoomCamera(float Value);
	void TurnCameraYaw(float Value);
	void TurnCameraPitch(float Value);
	UStaticMeshComponent* AddCube(const TCHAR* Name, FVector Location, FVector Scale);
	void SetPartColor(UStaticMeshComponent* Part, FLinearColor Color);
	UStaticMeshComponent* AddImplementPart(const TCHAR* Name, FVector Location, FVector Scale, FRotator Rotation, FLinearColor Color, bool bUseCylinder = false);
	void UpdateCultivationMarks(FVector ImplementLocation);
	void UpdateSeedingMarks(FVector ImplementLocation);
	void PlayCouplingClick();
	void UpdateSeederColor();
	void LoadImportedTractorVisual();
	void UpdateImportedTractorVisual(float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<UBoxComponent> Root;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Hood;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cab;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DriverBody;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DriverHead;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Machine;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HarrowRoller;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DetailParts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ImplementParts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HarrowParts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SeederParts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SeederHoppers;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RollerRibs;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> WheelAssemblies;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> FrontSteeringPivots;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ProceduralWheelParts;
	UPROPERTY()
	TObjectPtr<UChildActorComponent> ImportedTractorVisual;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> ImportedWheelPivots;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> ImportedSteeringPivots;
	UPROPERTY()
	TArray<FRotator> ImportedWheelBaseRotations;
	UPROPERTY()
	TArray<float> ImportedWheelSpinAngles;
	UPROPERTY()
	TArray<FVector> ImportedWheelBaseLocations;
	UPROPERTY()
	TArray<FVector> ImportedWheelBaseScales;
	UPROPERTY()
	TArray<FVector> ImportedWheelLocalCenters;
	UPROPERTY()
	TArray<FVector> ImportedWheelLocalAxles;
	UPROPERTY()
	TArray<FRotator> ImportedSteeringBaseRotations;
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
	float CurrentSteeringAngle = 0.f;
	float CameraSensitivity = 1.f;
	int32 VehicleIndex = 0;
	float NoThrottleSeconds = 0.f;
	FVector LastImplementWorldLocation = FVector::ZeroVector;
	FVector LastSeedKernelWorldLocation = FVector::ZeroVector;
	bool bHasLastImplementLocation = false;
	bool bHasLastSeedKernelLocation = false;
	float SeedKernelSpacingRemainder = 0.f;
	float EngineStartTime = 0.f;
	float EngineHours = 0.f;
	float SaveHoursTime = 0.f;
	bool bEngineRunning = false;
	bool bReverse = false;
	bool bMachineAttached = false;
	bool bMachineLowered = false;
	bool bSeederActive = false;
	FVector MachineMapLocation = FVector(1200.f, 900.f, 0.f);
};
