#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteTractor.h"
#include "OffeneWeiteSoilField.h"
#include "Camera/CameraComponent.h"
#include "Engine/Scene.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AOffeneWeitePlayerCharacter::AOffeneWeitePlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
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
	Camera->PostProcessSettings.AutoExposureBias = -2.5f;
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void AOffeneWeitePlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (GetMesh() && GetMesh()->GetSkeletalMeshAsset())
	{
		if (Body) Body->SetVisibility(false, true);
		if (Head) Head->SetVisibility(false, true);
	}
	if (UMaterialInterface* BasicMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (Body)
			if (UMaterialInstanceDynamic* BodyMaterial = UMaterialInstanceDynamic::Create(BasicMaterial, Body))
			{
				BodyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(.06f, .16f, .28f, 1.f));
				Body->SetMaterial(0, BodyMaterial);
			}
		if (Head)
			if (UMaterialInstanceDynamic* HeadMaterial = UMaterialInstanceDynamic::Create(BasicMaterial, Head))
			{
				HeadMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(.64f, .43f, .28f, 1.f));
				Head->SetMaterial(0, HeadMaterial);
			}
	}
	SetActorHiddenInGame(true);
	GetCharacterMovement()->DisableMovement();
}

void AOffeneWeitePlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bWorldInitialized || IsHidden()) return;
	const FVector Position = GetActorLocation();
	const FVector BoundedPosition(FMath::Clamp(Position.X, -199500.f, 199500.f), FMath::Clamp(Position.Y, -199500.f, 199500.f), Position.Z);
	if (!Position.Equals(BoundedPosition, .1f))
	{
		SetActorLocation(BoundedPosition, false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->StopMovementImmediately();
	}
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
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector SpawnLocation = GetActorLocation() + FVector(Index == 0 ? 900.f : -900.f, 0.f, 0.f);
		if (AOffeneWeiteTractor* NewTractor = GetWorld()->SpawnActor<AOffeneWeiteTractor>(SpawnLocation, FRotator::ZeroRotator))
		{
			NewTractor->SetVehicleIndex(Index);
			NewTractor->SetCameraSensitivity(CameraSensitivity);
			NewTractor->SetDriver(this);
			Tractors.Add(NewTractor);
		}
	}
	SetActiveTractorIndex(0);
}

void AOffeneWeitePlayerCharacter::AddBasicLightAndGround()
{
	bool bHasSkyAtmosphere = false;
	for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It; ++It) { bHasSkyAtmosphere = true; break; }
	if (!bHasSkyAtmosphere) GetWorld()->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator);
	bool bHasDirectionalLight = false;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) { bHasDirectionalLight = true; break; }
	if (!bHasDirectionalLight)
	{
		if (ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(-5000.f, -5000.f, 8000.f), FRotator(-45.f, -35.f, 0.f)))
		{
			Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
			Sun->GetLightComponent()->SetIntensity(8000.f);
		}
	}
	AStaticMeshActor* Ground = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -8.f), FRotator::ZeroRotator);
	if (Ground)
	{
		Ground->Tags.AddUnique(TEXT("Soil_Grass"));
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (Plane)
		{
			UStaticMeshComponent* GroundMesh = Ground->GetStaticMeshComponent();
			GroundMesh->SetMobility(EComponentMobility::Movable);
			GroundMesh->SetStaticMesh(Plane);
			Ground->SetActorScale3D(FVector(4000.f, 4000.f, 1.f));
			UMaterialInterface* GrassBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			if (GrassBase)
			{
				UMaterialInstanceDynamic* Grass = UMaterialInstanceDynamic::Create(GrassBase, GroundMesh);
				if (Grass) Grass->SetVectorParameterValue(TEXT("Color"), FLinearColor(.018f, .055f, .009f, 1.f));
				GroundMesh->SetMaterial(0, Grass ? static_cast<UMaterialInterface*>(Grass) : GrassBase);
			}
		}
	}
	GetWorld()->SpawnActor<AOffeneWeiteSoilField>(FVector::ZeroVector, FRotator::ZeroRotator);
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* GrassBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CubeMesh)
	{
		const auto AddWorldEdge = [this, CubeMesh, GrassBase](FVector Location, FVector Scale)
		{
			AStaticMeshActor* Edge = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
			if (!Edge) return;
			UStaticMeshComponent* Mesh = Edge->GetStaticMeshComponent();
			Mesh->SetMobility(EComponentMobility::Movable);
			Mesh->SetStaticMesh(CubeMesh);
			Mesh->SetCollisionProfileName(TEXT("BlockAll"));
			Edge->SetActorScale3D(Scale);
			if (GrassBase)
			{
				UMaterialInstanceDynamic* BorderMaterial = UMaterialInstanceDynamic::Create(GrassBase, Mesh);
				if (BorderMaterial) BorderMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(.010f, .027f, .004f, 1.f));
				Mesh->SetMaterial(0, BorderMaterial ? static_cast<UMaterialInterface*>(BorderMaterial) : GrassBase);
			}
		};
		AddWorldEdge(FVector(0.f, 199900.f, 2.f), FVector(4000.f, .12f, .20f));
		AddWorldEdge(FVector(0.f, -199900.f, 2.f), FVector(4000.f, .12f, .20f));
		AddWorldEdge(FVector(199900.f, 0.f, 2.f), FVector(.12f, 4000.f, .20f));
		AddWorldEdge(FVector(-199900.f, 0.f, 2.f), FVector(.12f, 4000.f, .20f));
	}
	bool bHasSkyLight = false;
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It) { bHasSkyLight = true; break; }
	if (!bHasSkyLight)
	{
		if (ASkyLight* Ambient = GetWorld()->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator))
		{
			Ambient->GetLightComponent()->SetMobility(EComponentMobility::Movable);
			Ambient->GetLightComponent()->SetIntensity(.18f);
			Ambient->GetLightComponent()->RecaptureSky();
		}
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
	PlayerInputComponent->BindAction(TEXT("SwitchVehicle"), IE_Pressed, this, &AOffeneWeitePlayerCharacter::SwitchVehicleFromFoot);
	PlayerInputComponent->BindAxis(TEXT("LookYaw"), this, &AOffeneWeitePlayerCharacter::TurnYaw);
	PlayerInputComponent->BindAxis(TEXT("LookPitch"), this, &AOffeneWeitePlayerCharacter::TurnPitch);
	PlayerInputComponent->BindAxis(TEXT("CameraZoom"), this, &AOffeneWeitePlayerCharacter::ZoomCamera);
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
void AOffeneWeitePlayerCharacter::TurnYaw(float Value) { AddControllerYawInput(Value * CameraSensitivity); }
void AOffeneWeitePlayerCharacter::TurnPitch(float Value) { AddControllerPitchInput(Value * CameraSensitivity); }
void AOffeneWeitePlayerCharacter::ZoomCamera(float Value)
{
	if (FMath::Abs(Value) > KINDA_SMALL_NUMBER)
		CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - Value * 110.f * CameraSensitivity, 220.f, 900.f);
}

void AOffeneWeitePlayerCharacter::SetCameraSensitivity(float Value)
{
	CameraSensitivity = FMath::Clamp(Value, .2f, 3.f);
	for (AOffeneWeiteTractor* Vehicle : Tractors) if (Vehicle) Vehicle->SetCameraSensitivity(CameraSensitivity);
}

void AOffeneWeitePlayerCharacter::SetActiveTractorIndex(int32 Index)
{
	if (Tractors.IsEmpty()) return;
	ActiveTractorIndex = (Index % Tractors.Num() + Tractors.Num()) % Tractors.Num();
	Tractor = Tractors[ActiveTractorIndex];
}

void AOffeneWeitePlayerCharacter::SwitchVehicle(AOffeneWeiteTractor* CurrentTractor)
{
	if (Tractors.Num() < 2 || !CurrentTractor) return;
	APlayerController* PC = Cast<APlayerController>(CurrentTractor->GetController());
	if (!PC) return;
	CurrentTractor->SetDriverVisible(false);
	SetActiveTractorIndex(CurrentTractor->GetVehicleIndex() + 1);
	if (Tractor)
	{
		Tractor->SetDriver(this);
		Tractor->SetDriverVisible(true);
		PC->Possess(Tractor);
	}
}

void AOffeneWeitePlayerCharacter::SwitchVehicleFromFoot()
{
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || Tractors.Num() < 2) return;
	SetActiveTractorIndex(ActiveTractorIndex + 1);
	if (Tractor)
	{
		Tractor->SetDriver(this);
		Tractor->SetDriverVisible(true);
		PC->Possess(Tractor);
		SetDrivingState(true);
	}
}

void AOffeneWeitePlayerCharacter::EnterTractor()
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController) PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController) return;
	if (Cast<AOffeneWeiteTractor>(PlayerController->GetPawn())) return;
	AOffeneWeiteTractor* Closest = nullptr;
	constexpr float EntryDistanceCm = 450.f;
	float ClosestDistance = EntryDistanceCm;
	for (TActorIterator<AOffeneWeiteTractor> It(GetWorld()); It; ++It)
	{
		AOffeneWeiteTractor* Vehicle = *It;
		if (!Vehicle) continue;
		const float Distance = Vehicle->GetEntryDistance2D(GetActorLocation());
		if (Distance <= ClosestDistance) { Closest = Vehicle; ClosestDistance = Distance; }
	}
	if (!Closest) return;
	if (!Tractors.Contains(Closest)) Tractors.Add(Closest);
	Tractor = Closest;
	ActiveTractorIndex = Tractors.IndexOfByKey(Closest);
	Tractor->SetDriver(this);
	Tractor->SetDriverVisible(true);
	SetDrivingState(true);
	PlayerController->Possess(Tractor);
	PlayerController->bShowMouseCursor = false;
}

void AOffeneWeitePlayerCharacter::SetDrivingState(bool bDriving)
{
	SetActorHiddenInGame(bDriving);
	SetActorEnableCollision(!bDriving);
	if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->bShowMouseCursor = !bDriving;
	if (bDriving) GetCharacterMovement()->DisableMovement();
	else GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
