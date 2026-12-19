#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OffeneWeitePlayerCharacter.generated.h"

class AOffeneWeiteTractor;
class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class OFFENEWEITE_API AOffeneWeitePlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AOffeneWeitePlayerCharacter();
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	AOffeneWeiteTractor* GetTractor() const { return Tractor; }
	void SetTractor(AOffeneWeiteTractor* NewTractor) { Tractor = NewTractor; }
	const TArray<TObjectPtr<AOffeneWeiteTractor>>& GetTractors() const { return Tractors; }
	int32 GetActiveTractorIndex() const { return ActiveTractorIndex; }
	void SetActiveTractorIndex(int32 Index);
	void SetCameraSensitivity(float Value);
	float GetCameraSensitivity() const { return CameraSensitivity; }
	void SwitchVehicle(AOffeneWeiteTractor* CurrentTractor);
	void EnterTractor();
	void SetDrivingState(bool bDriving);
	void StartWorld();

protected:
	virtual void BeginPlay() override;

private:
	void MoveForward(float Value);
	void MoveRight(float Value);
	void TurnYaw(float Value);
	void TurnPitch(float Value);
	void ZoomCamera(float Value);
	void StartJump();
	void StartSprinting();
	void StopSprinting();
	void SetSprinting(bool bSprinting);
	void SwitchVehicleFromFoot();
	void AddBasicLightAndGround();

	UPROPERTY()
	TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY()
	TObjectPtr<AOffeneWeiteTractor> Tractor;
	UPROPERTY() TArray<TObjectPtr<AOffeneWeiteTractor>> Tractors;
	bool bWorldInitialized = false;
	bool bSprinting = false;
	int32 ActiveTractorIndex = 0;
	float CameraSensitivity = 1.f;
};
