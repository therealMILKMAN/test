#include "OffeneWeiteTractor.h"
#include "OffeneWeitePlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

AOffeneWeiteTractor::AOffeneWeiteTractor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBody"));
	SetRootComponent(Root);
	Root->InitBoxExtent(FVector(140.f, 105.f, 125.f));
	Root->SetCollisionProfileName(TEXT("Pawn"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Hood = AddCube(TEXT("Hood"), FVector(55.f, 0.f, 105.f), FVector(1.3f, .95f, .48f));
	Cab = AddCube(TEXT("Cab"), FVector(-45.f, 0.f, 190.f), FVector(.75f, .85f, 1.15f));
	Machine = AddCube(TEXT("DiscHarrow"), FVector(-270.f, 0.f, 48.f), FVector(.22f, 1.3f, .3f));
	Machine->SetVisibility(false);
	if (CylinderMesh.Succeeded())
	{
		const FVector WheelLocations[] = { FVector(95.f, -105.f, -80.f), FVector(95.f, 105.f, -80.f), FVector(-105.f, -80.f, -83.f), FVector(-105.f, 80.f, -83.f) };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(WheelLocations); ++Index)
		{
			UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), Index));
			Wheel->SetupAttachment(Root);
			Wheel->SetStaticMesh(CylinderMesh.Object);
			Wheel->SetRelativeLocation(WheelLocations[Index]);
			Wheel->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
			Wheel->SetRelativeScale3D(FVector(.42f, .38f, .42f));
			Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(Root);
	CameraBoom->TargetArmLength = 700.f;
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	CameraBoom->SetRelativeRotation(FRotator(-18.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	Camera->bUsePawnControlRotation = false;
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = -1.f;
}

UStaticMeshComponent* AOffeneWeiteTractor::AddCube(const TCHAR* Name, FVector Location, FVector Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Mesh.Succeeded()) Part->SetStaticMesh(Mesh.Object);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Part;
}

void AOffeneWeiteTractor::BeginPlay()
{
	Super::BeginPlay();
	FHitResult GroundHit;
	const FVector TraceStart = GetActorLocation() + FVector(0.f, 0.f, 100000.f);
	const FVector TraceEnd = GetActorLocation() - FVector(0.f, 0.f, 100000.f);
	if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility))
		SetActorLocation(GroundHit.ImpactPoint + FVector(0.f, 0.f, 117.f));
	else if (GetActorLocation().Z < 120.f)
		SetActorLocation(FVector(GetActorLocation().X, GetActorLocation().Y, 117.f));
	Machine->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	MachineMapLocation = GetActorLocation() + GetActorForwardVector() * -270.f + FVector(0.f, 0.f, -87.f);
	Machine->SetWorldLocation(MachineMapLocation);
	Machine->SetVisibility(true);
}

void AOffeneWeiteTractor::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis(TEXT("Throttle"), this, &AOffeneWeiteTractor::SetThrottle);
	PlayerInputComponent->BindAxis(TEXT("Steering"), this, &AOffeneWeiteTractor::SetSteering);
	PlayerInputComponent->BindAction(TEXT("Engine"), IE_Pressed, this, &AOffeneWeiteTractor::ToggleEngine);
	PlayerInputComponent->BindAction(TEXT("Direction"), IE_Pressed, this, &AOffeneWeiteTractor::ToggleDirection);
	PlayerInputComponent->BindAction(TEXT("ExitVehicle"), IE_Pressed, this, &AOffeneWeiteTractor::ExitVehicle);
	PlayerInputComponent->BindAction(TEXT("Machine"), IE_Pressed, this, &AOffeneWeiteTractor::ToggleMachine);
	PlayerInputComponent->BindAction(TEXT("MachineHeight"), IE_Pressed, this, &AOffeneWeiteTractor::ToggleMachineHeight);
	PlayerInputComponent->BindAction(TEXT("SwitchVehicle"), IE_Pressed, this, &AOffeneWeiteTractor::SwitchVehicle);
	PlayerInputComponent->BindAxis(TEXT("LookYaw"), this, &AOffeneWeiteTractor::TurnCameraYaw);
	PlayerInputComponent->BindAxis(TEXT("LookPitch"), this, &AOffeneWeiteTractor::TurnCameraPitch);
	PlayerInputComponent->BindAxis(TEXT("CameraZoom"), this, &AOffeneWeiteTractor::ZoomCamera);
}

void AOffeneWeiteTractor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float SafeDelta = FMath::Min(DeltaSeconds, .05f);
	if (bEngineRunning)
	{
		EngineHours += SafeDelta / 3600.f;
		SaveHoursTime += SafeDelta;
		if (SaveHoursTime >= 60.f) SaveHoursTime = 0.f;
		if (FMath::Abs(Throttle) <= .01f) NoThrottleSeconds += SafeDelta;
		else NoThrottleSeconds = 0.f;
		if (Throttle > .01f)
		{
			const float GearSign = bReverse ? -1.f : 1.f;
			if (FMath::Abs(SpeedCmPerSecond) > 20.f && FMath::Sign(SpeedCmPerSecond) != GearSign)
				SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, 0.f, SafeDelta, 4.f);
			else
				SpeedCmPerSecond = FMath::Clamp(SpeedCmPerSecond + GearSign * 330.f * SafeDelta, -2778.f, 2778.f);
		}
		else if (Throttle < -.01f) SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, 0.f, SafeDelta, 4.f);
		else if (NoThrottleSeconds >= .65f)
		{
			const float StoppedSpeed = FMath::Max(0.f, FMath::Abs(SpeedCmPerSecond) - 3000.f * SafeDelta);
			SpeedCmPerSecond = FMath::Sign(SpeedCmPerSecond) * StoppedSpeed;
		}
		else SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, 0.f, SafeDelta, .55f);
		AddActorLocalRotation(FRotator(0.f, Steering * FMath::Clamp(FMath::Abs(SpeedCmPerSecond) / 800.f, 0.f, 1.f) * 48.f * SafeDelta, 0.f));
		AddActorWorldOffset(GetActorForwardVector() * SpeedCmPerSecond * SafeDelta, false);
		EngineStartTime += SafeDelta;
	}
	else SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, 0.f, SafeDelta, 2.5f);
	const float TargetRpm = !bEngineRunning ? 0.f
		: EngineStartTime < 1.2f ? 1000.f
		: Throttle > .05f || GetSpeedKmh() > .5f ? 1800.f
		: 800.f;
	EngineRpm = FMath::FInterpTo(EngineRpm, TargetRpm, SafeDelta, 3.5f);
	if (Machine && bMachineAttached) Machine->SetRelativeLocation(FVector(-270.f, 0.f, bMachineLowered ? -102.f : -77.f));
}

void AOffeneWeiteTractor::ToggleEngine()
{
	if (bEngineRunning && FMath::Abs(SpeedCmPerSecond) > 25.f) return;
	bEngineRunning = !bEngineRunning;
	if (bEngineRunning) EngineStartTime = 0.f;
	else SpeedCmPerSecond = 0.f;
}

void AOffeneWeiteTractor::ToggleDirection() { bReverse = !bReverse; }
void AOffeneWeiteTractor::TurnCameraYaw(float Value) { AddControllerYawInput(Value * CameraSensitivity); }
void AOffeneWeiteTractor::TurnCameraPitch(float Value) { AddControllerPitchInput(Value * CameraSensitivity); }
void AOffeneWeiteTractor::ZoomCamera(float Value)
{
	if (FMath::Abs(Value) > KINDA_SMALL_NUMBER)
		CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - Value * 140.f * CameraSensitivity, 350.f, 1400.f);
}
void AOffeneWeiteTractor::SwitchVehicle()
{
	if (DriverCharacter) DriverCharacter->SwitchVehicle(this);
}
void AOffeneWeiteTractor::ExitVehicle()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController && DriverCharacter)
	{
		Throttle = 0.f;
		Steering = 0.f;
		NoThrottleSeconds = 0.f;
		const FVector ExitLocation = GetActorLocation() + GetActorRightVector() * 230.f + FVector(0.f, 0.f, 110.f);
		DriverCharacter->SetActorLocation(ExitLocation, false, nullptr, ETeleportType::TeleportPhysics);
		DriverCharacter->SetActorHiddenInGame(false);
		DriverCharacter->SetActorEnableCollision(true);
		DriverCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		PlayerController->Possess(DriverCharacter);
		DriverCharacter->SetTractor(this);
	}
}
void AOffeneWeiteTractor::ToggleMachine()
{
	if (bMachineAttached)
	{
		bMachineAttached = false;
		bMachineLowered = false;
		Machine->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		MachineMapLocation = Machine->GetComponentLocation();
		return;
	}
	if (FVector::Dist2D(GetActorLocation(), MachineMapLocation) > 580.f) return;
	bMachineAttached = true;
	Machine->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
	Machine->SetRelativeLocation(FVector(-270.f, 0.f, bMachineLowered ? -102.f : -77.f));
}
void AOffeneWeiteTractor::ToggleMachineHeight() { if (bMachineAttached) bMachineLowered = !bMachineLowered; }
float AOffeneWeiteTractor::GetSpeedKmh() const { return FMath::Abs(SpeedCmPerSecond) * .036f; }
int32 AOffeneWeiteTractor::GetEngineRpm() const
{
	return FMath::RoundToInt(EngineRpm / 10.f) * 10;
}
