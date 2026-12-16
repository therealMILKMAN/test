#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteTractor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Scene.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

AOffeneWeitePlayerCharacter::AOffeneWeitePlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 92.f);
	GetCharacterMovement()->MaxWalkSpeed = 440.f;
	GetCharacterMovement()->JumpZVelocity = 450.f;
	GetCharacterMovement()->AirControl = .3f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlayerBody"));
	Body->SetupAttachment(GetCapsuleComponent());
	if (CubeMesh.Succeeded()) Body->SetStaticMesh(CubeMesh.Object);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -5.f));
	Body->SetRelativeScale3D(FVector(.36f, .24f, .62f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlayerHead"));
	Head->SetupAttachment(GetCapsuleComponent());
	if (SphereMesh.Succeeded()) Head->SetStaticMesh(SphereMesh.Object);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 66.f));
	Head->SetRelativeScale3D(FVector(.22f));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->TargetArmLength = 520.f;
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 42.f));
	CameraBoom->SetRelativeRotation(FRotator(-12.f, 0.f, 0.f));
	CameraBoom->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	Camera->bUsePawnControlRotation = false;
	Camera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Camera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = -1.f;
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void AOffeneWeitePlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	SetActorHiddenInGame(true);
	GetCharacterMovement()->DisableMovement();
}

void AOffeneWeitePlayerCharacter::StartWorld()
{
	if (bWorldInitialized) return;
	bWorldInitialized = true;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	AddBasicLightAndGround();
	FHitResult GroundHit;
	const FVector TraceStart = GetActorLocation() + FVector(0.f, 0.f, 5000.f);
	const FVector TraceEnd = GetActorLocation() - FVector(0.f, 0.f, 5000.f);
	if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility))
		SetActorLocation(GroundHit.ImpactPoint + FVector(0.f, 0.f, 94.f), false, nullptr, ETeleportType::TeleportPhysics);
	const FVector SpawnLocation = GetActorLocation() + FVector(900.f, 0.f, 0.f);
	Tractor = GetWorld()->SpawnActor<AOffeneWeiteTractor>(SpawnLocation, FRotator::ZeroRotator);
	if (Tractor) Tractor->SetDriver(this);
}

void AOffeneWeitePlayerCharacter::AddBasicLightAndGround()
{
	GetWorld()->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(-5000.f, -5000.f, 8000.f), FRotator(-45.f, -35.f, 0.f)))
	{
		Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sun->GetLightComponent()->SetIntensity(100000.f);
	}
	AStaticMeshActor* Ground = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -8.f), FRotator::ZeroRotator);
	if (Ground)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (Plane)
		{
			Ground->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Ground->GetStaticMeshComponent()->SetStaticMesh(Plane);
			Ground->SetActorScale3D(FVector(4610.f, 4560.f, 1.f));
		}
	}
	if (ASkyLight* Ambient = GetWorld()->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator))
	{
		Ambient->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Ambient->GetLightComponent()->SetIntensity(.8f);
		Ambient->GetLightComponent()->RecaptureSky();
	}
}

void AOffeneWeitePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis(TEXT("WalkForward"), this, &AOffeneWeitePlayerCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("WalkRight"), this, &AOffeneWeitePlayerCharacter::MoveRight);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AOffeneWeitePlayerCharacter::StartJump);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AOffeneWeitePlayerCharacter::StartSprinting);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AOffeneWeitePlayerCharacter::StopSprinting);
	PlayerInputComponent->BindAction(TEXT("EnterVehicle"), IE_Pressed, this, &AOffeneWeitePlayerCharacter::EnterTractor);
	PlayerInputComponent->BindAxis(TEXT("LookYaw"), this, &AOffeneWeitePlayerCharacter::TurnYaw);
	PlayerInputComponent->BindAxis(TEXT("LookPitch"), this, &AOffeneWeitePlayerCharacter::TurnPitch);
}

void AOffeneWeitePlayerCharacter::MoveForward(float Value)
{
	if (Controller && FMath::Abs(Value) > .01f)
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
	}
}

void AOffeneWeitePlayerCharacter::MoveRight(float Value)
{
	if (Controller && FMath::Abs(Value) > .01f)
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
	}
}

void AOffeneWeitePlayerCharacter::StartJump() { Jump(); }
void AOffeneWeitePlayerCharacter::StartSprinting() { SetSprinting(true); }
void AOffeneWeitePlayerCharacter::StopSprinting() { SetSprinting(false); }
void AOffeneWeitePlayerCharacter::SetSprinting(bool bShouldSprint)
{
	bSprinting = bShouldSprint;
	GetCharacterMovement()->MaxWalkSpeed = bSprinting ? 760.f : 440.f;
}
void AOffeneWeitePlayerCharacter::TurnYaw(float Value) { AddControllerYawInput(Value); }
void AOffeneWeitePlayerCharacter::TurnPitch(float Value) { AddControllerPitchInput(Value); }

void AOffeneWeitePlayerCharacter::EnterTractor()
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController || !Tractor || FVector::Dist2D(GetActorLocation(), Tractor->GetActorLocation()) > 450.f) return;
	Tractor->SetDriver(this);
	PlayerController->Possess(Tractor);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
}
