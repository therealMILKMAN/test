#include "OffeneWeiteTractor.h"
#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteSoilField.h"
#include "OffeneWeiteGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/InputComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformProcess.h"
#include "UObject/ConstructorHelpers.h"

AOffeneWeiteTractor::AOffeneWeiteTractor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBody"));
	SetRootComponent(Root);
	Root->InitBoxExtent(FVector(140.f, 105.f, 125.f));
	Root->SetCollisionProfileName(TEXT("Pawn"));
	ImportedTractorVisual = CreateDefaultSubobject<UChildActorComponent>(TEXT("ImportedTractorVisual"));
	ImportedTractorVisual->SetupAttachment(Root);
	ImportedTractorVisual->SetRelativeTransform(FTransform::Identity);
	ImportedTractorVisual->SetVisibility(false, false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Hood = AddCube(TEXT("Hood"), FVector(55.f, 0.f, -10.f), FVector(1.3f, .95f, .48f));
	Cab = AddCube(TEXT("CabRearWindow"), FVector(-114.f, 0.f, 105.f), FVector(.035f, .64f, .46f));
	Machine = AddCube(TEXT("ImplementHitchFrame"), FVector(-270.f, 0.f, 8.f), FVector(.12f, 2.9f, .12f));
	Machine->SetVisibility(false);
	SetPartColor(Machine, FLinearColor(.60f, .018f, .012f, 1.f));
	SetPartColor(Hood, FLinearColor(.12f, .34f, .12f, 1.f));
	SetPartColor(Cab, FLinearColor(.08f, .28f, .52f, 1.f));
	const FLinearColor TractorGreen(.16f, .42f, .12f, 1.f);
	const FLinearColor WindowBlue(.07f, .17f, .20f, 1.f);
	const FLinearColor DarkMetal(.12f, .14f, .12f, 1.f);
	const FLinearColor LinkRed(.65f, .055f, .035f, 1.f);
	const FLinearColor Headlight(.92f, .78f, .37f, 1.f);
	const auto AddDetail = [this](const TCHAR* Name, FVector Location, FVector Scale, FLinearColor Color)
	{
		UStaticMeshComponent* Part = AddCube(Name, Location, Scale);
		DetailParts.Add(Part);
		SetPartColor(Part, Color);
		return Part;
	};
	AddDetail(TEXT("CabRoof"), FVector(-48.f, 0.f, 153.f), FVector(.88f, .91f, .12f), TractorGreen);
	AddDetail(TEXT("CabPlaceholderBlue"), FVector(-42.f, 0.f, 107.f), FVector(.70f, .68f, .48f), FLinearColor(.035f, .20f, .68f, 1.f));
	AddDetail(TEXT("CabWindshield"), FVector(31.f, 0.f, 105.f), FVector(.035f, .66f, .48f), WindowBlue);
	AddDetail(TEXT("CabLeftWindow"), FVector(-47.f, -69.f, 105.f), FVector(.57f, .025f, .46f), WindowBlue);
	AddDetail(TEXT("CabRightWindow"), FVector(-47.f, 69.f, 105.f), FVector(.57f, .025f, .46f), WindowBlue);
	AddDetail(TEXT("CabFrontPillarLeft"), FVector(27.f, -72.f, 105.f), FVector(.065f, .06f, .58f), TractorGreen);
	AddDetail(TEXT("CabFrontPillarRight"), FVector(27.f, 72.f, 105.f), FVector(.065f, .06f, .58f), TractorGreen);
	AddDetail(TEXT("CabRearPillarLeft"), FVector(-112.f, -72.f, 105.f), FVector(.06f, .06f, .58f), TractorGreen);
	AddDetail(TEXT("CabRearPillarRight"), FVector(-112.f, 72.f, 105.f), FVector(.06f, .06f, .58f), TractorGreen);
	AddDetail(TEXT("ThreePointLowerLeft"), FVector(-158.f, -78.f, -83.f), FVector(.40f, .07f, .07f), DarkMetal)->SetRelativeRotation(FRotator(40.f, 0.f, 0.f));
	AddDetail(TEXT("ThreePointLowerRight"), FVector(-158.f, 78.f, -83.f), FVector(.40f, .07f, .07f), DarkMetal)->SetRelativeRotation(FRotator(40.f, 0.f, 0.f));
	AddDetail(TEXT("ThreePointUpperLink"), FVector(-157.f, 0.f, -42.f), FVector(.40f, .055f, .055f), DarkMetal)->SetRelativeRotation(FRotator(40.f, 0.f, 0.f));
	AddDetail(TEXT("ThreePointTopPin"), FVector(-190.f, 0.f, -55.f), FVector(.10f, .19f, .10f), LinkRed);
	AddDetail(TEXT("ThreePointLeftPin"), FVector(-190.f, -92.f, -96.f), FVector(.10f, .09f, .10f), LinkRed);
	AddDetail(TEXT("ThreePointRightPin"), FVector(-190.f, 92.f, -96.f), FVector(.10f, .09f, .10f), LinkRed);
	AddDetail(TEXT("FrontGrille"), FVector(132.f, 0.f, -12.f), FVector(.035f, .38f, .28f), DarkMetal);
	AddDetail(TEXT("FrontBumper"), FVector(139.f, 0.f, -62.f), FVector(.15f, 1.05f, .12f), DarkMetal);
	AddDetail(TEXT("Exhaust"), FVector(82.f, -46.f, 55.f), FVector(.055f, .055f, .62f), DarkMetal);
	AddDetail(TEXT("HeadlightLeft"), FVector(132.f, -63.f, -5.f), FVector(.035f, .09f, .075f), Headlight);
	AddDetail(TEXT("HeadlightRight"), FVector(132.f, 63.f, -5.f), FVector(.035f, .09f, .075f), Headlight);
	AddDetail(TEXT("LeftStep"), FVector(-35.f, -121.f, -60.f), FVector(.58f, .16f, .07f), DarkMetal);
	AddDetail(TEXT("RightStep"), FVector(-35.f, 121.f, -60.f), FVector(.58f, .16f, .07f), DarkMetal);
	AddDetail(TEXT("LeftFenderFront"), FVector(78.f, -108.f, -20.f), FVector(.62f, .16f, .12f), TractorGreen);
	AddDetail(TEXT("RightFenderFront"), FVector(78.f, 108.f, -20.f), FVector(.62f, .16f, .12f), TractorGreen);
	AddDetail(TEXT("LeftFenderRear"), FVector(-103.f, -108.f, 24.f), FVector(.72f, .16f, .12f), TractorGreen);
	AddDetail(TEXT("RightFenderRear"), FVector(-103.f, 108.f, 24.f), FVector(.72f, .16f, .12f), TractorGreen);
	AddDetail(TEXT("LeftMirrorArm"), FVector(3.f, -77.f, 110.f), FVector(.045f, .045f, .38f), DarkMetal);
	AddDetail(TEXT("RightMirrorArm"), FVector(3.f, 77.f, 110.f), FVector(.045f, .045f, .38f), DarkMetal);
	AddDetail(TEXT("LeftMirror"), FVector(9.f, -88.f, 127.f), FVector(.16f, .045f, .12f), DarkMetal);
	AddDetail(TEXT("RightMirror"), FVector(9.f, 88.f, 127.f), FVector(.16f, .045f, .12f), DarkMetal);
	AddDetail(TEXT("CabBeacon"), FVector(-78.f, -40.f, 170.f), FVector(.09f, .09f, .10f), Headlight);
	for (int32 Slat = 0; Slat < 4; ++Slat)
		AddDetail(*FString::Printf(TEXT("GrilleSlat%d"), Slat), FVector(135.f, 0.f, -34.f + Slat * 12.f), FVector(.045f, .34f, .018f), TractorGreen);
	DriverBody = AddDetail(TEXT("DriverBody"), FVector(-40.f, 0.f, 66.f), FVector(.32f, .28f, .70f), FLinearColor(.12f, .18f, .24f, 1.f));
	DriverHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DriverHead"));
	DriverHead->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DriverHeadMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DriverHeadMesh.Succeeded()) DriverHead->SetStaticMesh(DriverHeadMesh.Object);
	DriverHead->SetRelativeLocation(FVector(-40.f, 0.f, 112.f));
	DriverHead->SetRelativeScale3D(FVector(.24f));
	DriverHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetPartColor(DriverHead, FLinearColor(.72f, .52f, .36f, 1.f));
	DriverHead->SetVisibility(false);
	DriverBody->SetVisibility(false);

	const FLinearColor ImplementRed(.60f, .018f, .012f, 1.f);
	const FLinearColor DiscMetal(.10f, .115f, .105f, 1.f);
	const FLinearColor RollerYellow(.75f, .45f, .008f, 1.f);
	const auto AddImplementBox = [this](const TCHAR* Name, FVector Location, FVector Scale, FRotator Rotation, FLinearColor Color)
	{
		return AddImplementPart(Name, Location, Scale, Rotation, Color);
	};
	AddImplementBox(TEXT("HarrowFrontBeam"), FVector(0.f, 0.f, 8.f), FVector(.24f, 3.0f, .20f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowRearBeam"), FVector(-105.f, 0.f, 5.f), FVector(.22f, 3.0f, .18f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowCenterRail"), FVector(-48.f, 0.f, 13.f), FVector(.95f, .12f, .10f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowCenterDrawbar"), FVector(65.f, 0.f, 18.f), FVector(.65f, .18f, .16f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowLeftBrace"), FVector(37.f, -75.f, 20.f), FVector(.72f, .13f, .13f), FRotator(0.f, 0.f, -48.f), ImplementRed);
	AddImplementBox(TEXT("HarrowRightBrace"), FVector(37.f, 75.f, 20.f), FVector(.72f, .13f, .13f), FRotator(0.f, 0.f, 48.f), ImplementRed);
	AddImplementBox(TEXT("HarrowRearCrossmember"), FVector(-175.f, 0.f, 14.f), FVector(.16f, 3.f, .16f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowTopLinkMount"), FVector(78.f, 0.f, 38.f), FVector(.20f, .30f, .20f), FRotator::ZeroRotator, DiscMetal);
	AddImplementBox(TEXT("HarrowLowerMountLeft"), FVector(78.f, -92.f, 4.f), FVector(.18f, .10f, .12f), FRotator::ZeroRotator, DiscMetal);
	AddImplementBox(TEXT("HarrowLowerMountRight"), FVector(78.f, 92.f, 4.f), FVector(.18f, .10f, .12f), FRotator::ZeroRotator, DiscMetal);
	AddImplementBox(TEXT("HarrowSideRailLeft"), FVector(-55.f, -145.f, 19.f), FVector(1.45f, .12f, .13f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("HarrowSideRailRight"), FVector(-55.f, 145.f, 19.f), FVector(1.45f, .12f, .13f), FRotator::ZeroRotator, ImplementRed);
	for (int32 Disc = 0; Disc < 7; ++Disc)
	{
		const float Side = -125.f + Disc * (250.f / 6.f);
		const float OffsetX = (Disc % 2 == 0) ? 18.f : -18.f;
		AddImplementPart(*FString::Printf(TEXT("FrontDisc%02d"), Disc), FVector(-18.f + OffsetX, Side, 30.f), FVector(.60f, .60f, .08f), FRotator(90.f, 0.f, 0.f), DiscMetal, true);
		AddImplementPart(*FString::Printf(TEXT("RearDisc%02d"), Disc), FVector(-112.f - OffsetX, Side, 30.f), FVector(.60f, .60f, .08f), FRotator(90.f, 0.f, 0.f), DiscMetal, true);
	}
	HarrowRoller = AddImplementPart(TEXT("YellowPackerRoller"), FVector(-220.f, 0.f, 18.f), FVector(.34f, .34f, 3.0f), FRotator(0.f, 0.f, 90.f), RollerYellow, true);
	for (int32 Ring = 0; Ring < 13; ++Ring)
		RollerRibs.Add(AddImplementPart(*FString::Printf(TEXT("RollerRib%02d"), Ring), FVector(-220.f, -140.f + Ring * (280.f / 12.f), 18.f), FVector(.36f, .36f, .045f), FRotator(0.f, 0.f, 90.f), RollerYellow, true));
	for (int32 Tooth = 0; Tooth < 12; ++Tooth)
		AddImplementPart(*FString::Printf(TEXT("HarrowTine%02d"), Tooth), FVector(-170.f, -137.5f + Tooth * 25.f, -14.f), FVector(.06f, .04f, .20f), FRotator(0.f, 0.f, -18.f), DiscMetal);
	const FLinearColor SeederRed(.60f, .018f, .012f, 1.f);
	for (int32 Row = 0; Row < 4; ++Row)
	{
		const float Side = -112.5f + Row * 75.f;
		SeederHoppers.Add(AddImplementPart(*FString::Printf(TEXT("SeederHopper%d"), Row + 1), FVector(25.f, Side, 67.f), FVector(.62f, .55f, .48f), FRotator::ZeroRotator, SeederRed));
		AddImplementBox(*FString::Printf(TEXT("SeederFunnel%d"), Row + 1), FVector(-22.f, Side, 35.f), FVector(.28f, .24f, .24f), FRotator::ZeroRotator, ImplementRed);
		AddImplementBox(*FString::Printf(TEXT("SeederBoot%d"), Row + 1), FVector(-78.f, Side, 5.f), FVector(.18f, .14f, .24f), FRotator::ZeroRotator, DiscMetal);
		AddImplementPart(*FString::Printf(TEXT("SeederCoulterWheel%d"), Row + 1), FVector(-93.f, Side, 8.f), FVector(.16f, .16f, .08f), FRotator(0.f, 0.f, 90.f), RollerYellow, true);
	}
	AddImplementBox(TEXT("SeederToolbar"), FVector(-85.f, 0.f, 20.f), FVector(.18f, 2.85f, .16f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("SeederFrontToolbar"), FVector(78.f, 0.f, 22.f), FVector(.18f, 2.85f, .16f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("SeederSideRailLeft"), FVector(-4.f, -140.f, 24.f), FVector(1.42f, .12f, .13f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("SeederSideRailRight"), FVector(-4.f, 140.f, 24.f), FVector(1.42f, .12f, .13f), FRotator::ZeroRotator, ImplementRed);
	AddImplementBox(TEXT("SeederTopLinkMount"), FVector(78.f, 0.f, 42.f), FVector(.20f, .30f, .20f), FRotator::ZeroRotator, DiscMetal);
	AddImplementBox(TEXT("SeederLowerMountLeft"), FVector(78.f, -92.f, 7.f), FVector(.18f, .10f, .12f), FRotator::ZeroRotator, DiscMetal);
	AddImplementBox(TEXT("SeederLowerMountRight"), FVector(78.f, 92.f, 7.f), FVector(.18f, .10f, .12f), FRotator::ZeroRotator, DiscMetal);
	SetImplementVisible(false);
	if (CylinderMesh.Succeeded())
	{
		const FVector WheelLocations[] = { FVector(95.f, -105.f, -78.f), FVector(95.f, 105.f, -78.f), FVector(-105.f, -105.f, -56.f), FVector(-105.f, 105.f, -56.f) };
	const FLinearColor TireBlack(.035f, .045f, .04f, 1.f);
	const FLinearColor RimRed(.65f, .055f, .035f, 1.f);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(WheelLocations); ++Index)
		{
			USceneComponent* WheelParent = Root;
			if (Index < 2)
			{
				USceneComponent* SteeringPivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("FrontSteeringPivot%d"), Index));
				SteeringPivot->SetupAttachment(Root);
				SteeringPivot->SetRelativeLocation(WheelLocations[Index]);
				FrontSteeringPivots.Add(SteeringPivot);
				WheelParent = SteeringPivot;
			}
			USceneComponent* WheelAssembly = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("WheelAssembly%d"), Index));
			WheelAssembly->SetupAttachment(WheelParent);
			WheelAssembly->SetRelativeLocation(Index < 2 ? FVector::ZeroVector : WheelLocations[Index]);
			USceneComponent* AxleFrame = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("WheelAxleFrame%d"), Index));
			AxleFrame->SetupAttachment(WheelAssembly);
			AxleFrame->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
			USceneComponent* WheelSpinPivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("WheelSpinPivot%d"), Index));
			WheelSpinPivot->SetupAttachment(AxleFrame);
			WheelAssemblies.Add(WheelSpinPivot);
			UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), Index));
			Wheel->SetupAttachment(WheelSpinPivot);
			Wheel->SetStaticMesh(CylinderMesh.Object);
			Wheel->SetRelativeScale3D(Index < 2 ? FVector(.95f, .95f, .38f) : FVector(1.38f, 1.38f, .48f));
			Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SetPartColor(Wheel, TireBlack);
			ProceduralWheelParts.Add(Wheel);
			UStaticMeshComponent* Hub = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("WheelHub%d"), Index));
			Hub->SetupAttachment(WheelSpinPivot);
			Hub->SetStaticMesh(CylinderMesh.Object);
			Hub->SetRelativeLocation(FVector(0.f, 0.f, WheelLocations[Index].Y < 0.f ? 22.f : -22.f));
			Hub->SetRelativeScale3D(Index < 2 ? FVector(.50f, .50f, .06f) : FVector(.72f, .72f, .06f));
			Hub->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SetPartColor(Hub, RimRed);
			ProceduralWheelParts.Add(Hub);
		const float TreadRadius = Index < 2 ? 42.f : 62.f;
		for (int32 Lug = 0; Lug < 16; ++Lug)
		{
			const float Angle = 2.f * PI * Lug / 16.f;
			UStaticMeshComponent* Tread = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("WheelTread%d_%02d"), Index, Lug));
			Tread->SetupAttachment(WheelSpinPivot);
			Tread->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Tread->SetRelativeLocation(FVector(FMath::Cos(Angle) * TreadRadius, FMath::Sin(Angle) * TreadRadius, 0.f));
			Tread->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(Angle), 0.f));
			Tread->SetRelativeScale3D(FVector(.12f, .075f, .30f));
			Tread->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SetPartColor(Tread, FLinearColor(.055f, .065f, .06f, 1.f));
			ProceduralWheelParts.Add(Tread);
		}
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
	Camera->PostProcessSettings.AutoExposureBias = -2.5f;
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

float AOffeneWeiteTractor::GetEntryDistance2D(const FVector& WorldLocation) const
{
	const FBox Bounds = GetComponentsBoundingBox(true, true);
	if (!Bounds.IsValid) return FVector::Dist2D(WorldLocation, GetActorLocation());
	const FVector Center = Bounds.GetCenter();
	const FVector Extent = Bounds.GetExtent();
	const float OutsideX = FMath::Max(FMath::Abs(WorldLocation.X - Center.X) - Extent.X, 0.f);
	const float OutsideY = FMath::Max(FMath::Abs(WorldLocation.Y - Center.Y) - Extent.Y, 0.f);
	return FMath::Sqrt(OutsideX * OutsideX + OutsideY * OutsideY);
}

void AOffeneWeiteTractor::SetPartColor(UStaticMeshComponent* Part, FLinearColor Color)
{
	if (!Part) return;
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial) BaseMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
	if (!BaseMaterial) return;
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Part);
	if (!Material) return;
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Part->SetMaterial(0, Material);
}

void AOffeneWeiteTractor::SetDriverVisible(bool bVisible)
{
	if (DriverBody) DriverBody->SetVisibility(bVisible);
	if (DriverHead) DriverHead->SetVisibility(bVisible);
}

void AOffeneWeiteTractor::SetMachineMapLocation(FVector Location)
{
	MachineMapLocation = Location;
	if (Machine && !bMachineAttached) Machine->SetWorldLocation(Location);
}

void AOffeneWeiteTractor::SetImplementVisible(bool bVisible)
{
	if (Machine) Machine->SetVisibility(bVisible);
	const bool bShowHarrow = bVisible && !bSeederActive;
	const bool bShowSeeder = bVisible && bSeederActive;
	for (UStaticMeshComponent* Part : HarrowParts) if (Part) Part->SetVisibility(bShowHarrow);
	for (UStaticMeshComponent* Part : SeederParts) if (Part) Part->SetVisibility(bShowSeeder);
}

void AOffeneWeiteTractor::SetVehicleIndex(int32 Value)
{
	VehicleIndex = Value;
	SetImplementVisible(true);
	SetSeederActive(false);
	LoadImportedTractorVisual();
}

UStaticMeshComponent* AOffeneWeiteTractor::AddImplementPart(const TCHAR* Name, FVector Location, FVector Scale, FRotator Rotation, FLinearColor Color, bool bUseCylinder)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Machine);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (bUseCylinder && CylinderMesh.Succeeded()) Part->SetStaticMesh(CylinderMesh.Object);
	else if (CubeMesh.Succeeded()) Part->SetStaticMesh(CubeMesh.Object);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetPartColor(Part, Color);
	ImplementParts.Add(Part);
	if (FCString::Strncmp(Name, TEXT("Seeder"), 6) == 0) SeederParts.Add(Part);
	else HarrowParts.Add(Part);
	return Part;
}

void AOffeneWeiteTractor::UpdateCultivationMarks(FVector ImplementLocation)
{
	if (bSeederActive || !bEngineRunning || !bMachineAttached || !bMachineLowered || FMath::Abs(SpeedCmPerSecond) < 30.f)
	{
		bHasLastImplementLocation = false;
		return;
	}
	if (!bHasLastImplementLocation)
	{
		LastImplementWorldLocation = ImplementLocation;
		bHasLastImplementLocation = true;
		return;
	}
	const float Distance = FVector::Dist2D(ImplementLocation, LastImplementWorldLocation);
	if (Distance < 35.f) return;
	AOffeneWeiteSoilField::Cultivate(GetWorld(), LastImplementWorldLocation, ImplementLocation, 300.f);
	LastImplementWorldLocation = ImplementLocation;
}

void AOffeneWeiteTractor::UpdateSeedingMarks(FVector SeederLocation)
{
	AOffeneWeiteSoilField* SoilField = AOffeneWeiteSoilField::Find(GetWorld());
	AOffeneWeiteGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr;
	if (!bSeederActive || !bEngineRunning || !bMachineAttached || !bMachineLowered || FMath::Abs(SpeedCmPerSecond) < 30.f)
	{
		bHasLastSeedKernelLocation = false;
		SeedKernelSpacingRemainder = 0.f;
		return;
	}
	if (!bHasLastSeedKernelLocation)
	{
		LastSeedKernelWorldLocation = SeederLocation;
		bHasLastSeedKernelLocation = true;
		return;
	}
	const FVector KernelTravel = SeederLocation - LastSeedKernelWorldLocation;
	const float KernelDistance = FVector::Dist2D(SeederLocation, LastSeedKernelWorldLocation);
	if (KernelDistance > KINDA_SMALL_NUMBER && SoilField)
	{
		const float KernelYaw = FMath::RadiansToDegrees(FMath::Atan2(KernelTravel.Y, KernelTravel.X));
		const FVector Across(-FMath::Sin(FMath::DegreesToRadians(KernelYaw)), FMath::Cos(FMath::DegreesToRadians(KernelYaw)), 0.f);
		const float FirstSeedDistance = 20.f - SeedKernelSpacingRemainder;
		for (float Along = FirstSeedDistance; Along <= KernelDistance; Along += 20.f)
		{
			const FVector TravelPoint = LastSeedKernelWorldLocation + KernelTravel * (Along / KernelDistance);
			const FVector FurrowStart = LastSeedKernelWorldLocation + KernelTravel * (FMath::Max(0.f, Along - 20.f) / KernelDistance);
			for (int32 Row = 0; Row < 4; ++Row)
			{
				const FVector RowOffset = Across * (-112.5f + Row * 75.f);
				SoilField->RecordSeedFurrowSegment(FurrowStart + RowOffset, TravelPoint + RowOffset, 30.f);
				const FVector KernelLocation = TravelPoint + RowOffset;
				SoilField->RecordSeedAtWorldPosition(KernelLocation, GameMode ? GameMode->GetCropSimulationDay() : 0);
			}
		}
		SeedKernelSpacingRemainder = FMath::Fmod(SeedKernelSpacingRemainder + KernelDistance, 20.f);
		LastSeedKernelWorldLocation = SeederLocation;
	}
}

void AOffeneWeiteTractor::UpdateSeederColor()
{
	const FLinearColor Color = bSeederActive ? FLinearColor(1.f, .28f, .005f, 1.f) : FLinearColor(.60f, .018f, .012f, 1.f);
	for (UStaticMeshComponent* Hopper : SeederHoppers) SetPartColor(Hopper, Color);
}

void AOffeneWeiteTractor::SetSeederActive(bool bActive)
{
	bSeederActive = bActive;
	UpdateSeederColor();
	SetImplementVisible(true);
	bHasLastSeedKernelLocation = false;
	SeedKernelSpacingRemainder = 0.f;
}

void AOffeneWeiteTractor::RestoreMachineState(bool bAttached, bool bLowered, bool bActive, FVector Location)
{
	MachineMapLocation = Location;
	if (bAttached)
	{
		bMachineAttached = true;
		Machine->AttachToComponent(Root, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Machine->SetRelativeLocation(FVector(-270.f, 0.f, bLowered ? -117.f : -77.f));
		Machine->SetRelativeRotation(FRotator::ZeroRotator);
		bMachineLowered = bLowered;
	}
	else
	{
		if (bMachineAttached) Machine->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		bMachineAttached = false;
		bMachineLowered = false;
		Machine->SetWorldLocation(MachineMapLocation);
	}
	SetImplementVisible(true);
	SetSeederActive(bActive);
	PlayCouplingClick();
}

void AOffeneWeiteTractor::PlayCouplingClick()
{
	USoundWaveProcedural* Click = NewObject<USoundWaveProcedural>(this);
	if (!Click) return;
	constexpr int32 SampleRate = 22050;
	constexpr int32 SampleCount = 1323;
	Click->SetSampleRate(SampleRate);
	Click->NumChannels = 1;
	Click->Duration = .06f;
	TArray<int16> Samples;
	Samples.SetNumUninitialized(SampleCount);
	for (int32 Index = 0; Index < SampleCount; ++Index)
	{
		const float Time = static_cast<float>(Index) / SampleRate;
		const float Envelope = FMath::Exp(-Time * 75.f);
		Samples[Index] = static_cast<int16>(FMath::Sin(2.f * PI * (1450.f - Time * 6500.f) * Time) * Envelope * 10500.f);
	}
	Click->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	UGameplayStatics::PlaySound2D(this, Click, .32f);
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
	SetImplementVisible(true);
}

void AOffeneWeiteTractor::LoadImportedTractorVisual()
{
	if (!ImportedTractorVisual) return;
	if (VehicleIndex != 0)
	{
		ImportedTractorVisual->SetVisibility(false, true);
		return;
	}
	static const TCHAR* SceneBlueprintPath = TEXT("/Game/CozyFarmTraktor/BP_CozyFarmRig.BP_CozyFarmRig_C");
	UClass* SceneClass = StaticLoadClass(AActor::StaticClass(), nullptr, SceneBlueprintPath);
	if (!SceneClass) return;

	ImportedTractorVisual->SetChildActorClass(SceneClass);
	ImportedTractorVisual->SetRelativeTransform(FTransform::Identity);
	AActor* SceneRoot = ImportedTractorVisual->GetChildActor();
	if (!SceneRoot) return;
	ImportedTractorVisual->SetVisibility(true, true);

	ImportedWheelPivots.Reset();
	ImportedSteeringPivots.Reset();
	ImportedWheelBaseRotations.Reset();
	ImportedWheelSpinAngles.Reset();
	ImportedWheelBaseLocations.Reset();
	ImportedWheelBaseScales.Reset();
	ImportedWheelLocalCenters.Reset();
	ImportedWheelLocalAxles.Reset();
	ImportedSteeringBaseRotations.Reset();
	struct FVisualActorEntry
	{
		AActor* Actor = nullptr;
		bool bInsideTrailer = false;
	};
	TArray<FVisualActorEntry> ActorsToScan;
	ActorsToScan.Add({ SceneRoot, false });
	for (int32 Index = 0; Index < ActorsToScan.Num(); ++Index)
	{
		AActor* SceneActor = ActorsToScan[Index].Actor;
		if (!SceneActor) continue;
		const FString ActorName = SceneActor->GetName();
		const bool bTrailerActor = ActorsToScan[Index].bInsideTrailer || ActorName.Contains(TEXT("Trailer"));
		SceneActor->SetActorHiddenInGame(bTrailerActor);
		if (ActorName.Contains(TEXT("Steer_F")) && SceneActor->GetRootComponent()) ImportedSteeringPivots.AddUnique(SceneActor->GetRootComponent());
		if (bWheelActor && ActorName.Contains(TEXT("_F")) && SceneActor->GetRootComponent())
			ImportedSteeringPivots.AddUnique(SceneActor->GetRootComponent());

		TInlineComponentArray<UChildActorComponent*> ChildActors(SceneActor);
		for (UChildActorComponent* Child : ChildActors)
			if (Child && Child->GetChildActor())
				ActorsToScan.Add({ Child->GetChildActor(), bTrailerActor || Child->GetName().Contains(TEXT("Trailer")) });

		TInlineComponentArray<UStaticMeshComponent*> Meshes(SceneActor);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh) continue;
			const FString Name = Mesh->GetName();
			const UStaticMesh* StaticMesh = Mesh->GetStaticMesh();
			const FString MeshAssetName = StaticMesh ? StaticMesh->GetName() : FString();
			if (Name.Contains(TEXT("Trailer")))
			{
				Mesh->SetHiddenInGame(true, true);
				Mesh->SetVisibility(false, true);
				continue;
			}
			Mesh->SetHiddenInGame(false, true);
			Mesh->SetVisibility(true, true);
			const bool bWheelMesh = Name.Contains(TEXT("Wheel_")) || MeshAssetName.Contains(TEXT("Wheel_"));
			const bool bFrontWheel = Name.Contains(TEXT("_F")) || MeshAssetName.Contains(TEXT("_F"));
			if (bWheelMesh)
				ImportedWheelPivots.AddUnique(Mesh);
			if (bWheelMesh && bFrontWheel)
				ImportedSteeringPivots.AddUnique(Mesh);
		}

		TInlineComponentArray<USceneComponent*> Components(SceneActor);
		for (USceneComponent* Component : Components)
		{
			if (!Component) continue;
			const bool bTrailerComponent = bTrailerActor || Component->GetName().Contains(TEXT("Trailer"));
			Component->SetHiddenInGame(bTrailerComponent, false);
			Component->SetVisibility(!bTrailerComponent, false);
			if (Component->GetName().Contains(TEXT("Steer_F"))) ImportedSteeringPivots.AddUnique(Component);
		}
	}
	for (USceneComponent* Wheel : ImportedWheelPivots)
	{
		ImportedWheelBaseRotations.Add(Wheel ? Wheel->GetRelativeRotation() : FRotator::ZeroRotator);
		ImportedWheelSpinAngles.Add(0.f);
		ImportedWheelBaseLocations.Add(Wheel ? Wheel->GetRelativeLocation() : FVector::ZeroVector);
		ImportedWheelBaseScales.Add(Wheel ? Wheel->GetRelativeScale3D() : FVector::OneVector);
		FVector LocalCenter = FVector::ZeroVector;
		FVector LocalAxle = FVector::RightVector;
		if (const UStaticMeshComponent* WheelMesh = Cast<UStaticMeshComponent>(Wheel))
		{
			if (const UStaticMesh* StaticMesh = WheelMesh->GetStaticMesh())
			{
				const FBoxSphereBounds Bounds = StaticMesh->GetBounds();
				LocalCenter = Bounds.Origin;
				const FVector Extent = Bounds.BoxExtent;
				if (Extent.X <= Extent.Y && Extent.X <= Extent.Z) LocalAxle = FVector::ForwardVector;
				else if (Extent.Y <= Extent.Z) LocalAxle = FVector::RightVector;
				else LocalAxle = FVector::UpVector;
			}
		}
		ImportedWheelLocalCenters.Add(LocalCenter);
		ImportedWheelLocalAxles.Add(LocalAxle);
	}
	for (USceneComponent* Pivot : ImportedSteeringPivots)
		ImportedSteeringBaseRotations.Add(Pivot ? Pivot->GetRelativeRotation() : FRotator::ZeroRotator);

	if (Hood) Hood->SetVisibility(false, true);
	if (Cab) Cab->SetVisibility(false, true);
	for (UStaticMeshComponent* Part : DetailParts) if (Part) Part->SetVisibility(false, true);
	for (UStaticMeshComponent* Part : ProceduralWheelParts) if (Part) Part->SetVisibility(false, true);
}

void AOffeneWeiteTractor::UpdateImportedTractorVisual(float DeltaSeconds)
{
	if (!ImportedTractorVisual || !ImportedTractorVisual->GetChildActor()) return;
	const float SafeDelta = FMath::Min(DeltaSeconds, .05f);
	for (int32 Index = 0; Index < ImportedSteeringPivots.Num(); ++Index)
	{
		USceneComponent* Pivot = ImportedSteeringPivots[Index];
		if (!Pivot || ImportedWheelPivots.Contains(Pivot)) continue;
		const FRotator BaseRotation = ImportedSteeringBaseRotations.IsValidIndex(Index)
			? ImportedSteeringBaseRotations[Index] : Pivot->GetRelativeRotation();
		Pivot->SetRelativeRotation(BaseRotation.Quaternion()
			* FQuat(FVector::UpVector, FMath::DegreesToRadians(CurrentSteeringAngle)));
	}
	for (int32 Index = 0; Index < ImportedWheelPivots.Num(); ++Index)
	{
		USceneComponent* Wheel = ImportedWheelPivots[Index];
		if (!Wheel) continue;
		const FString Name = Wheel->GetName();
		const UStaticMeshComponent* WheelMesh = Cast<UStaticMeshComponent>(Wheel);
		const FString MeshAssetName = WheelMesh && WheelMesh->GetStaticMesh() ? WheelMesh->GetStaticMesh()->GetName() : FString();
		const bool bFrontWheel = Name.Contains(TEXT("_F")) || MeshAssetName.Contains(TEXT("_F"));
		const float Radius = Name.Contains(TEXT("Trailer")) ? 32.f : bFrontWheel ? 42.f : 65.f;
		ImportedWheelSpinAngles[Index] -= FMath::RadiansToDegrees(SpeedCmPerSecond * SafeDelta / Radius);
		const FRotator BaseRotation = ImportedWheelBaseRotations.IsValidIndex(Index)
			? ImportedWheelBaseRotations[Index] : Wheel->GetRelativeRotation();
		const FVector BaseLocation = ImportedWheelBaseLocations.IsValidIndex(Index)
			? ImportedWheelBaseLocations[Index] : Wheel->GetRelativeLocation();
		const FVector BaseScale = ImportedWheelBaseScales.IsValidIndex(Index)
			? ImportedWheelBaseScales[Index] : Wheel->GetRelativeScale3D();
		const FVector LocalCenter = ImportedWheelLocalCenters.IsValidIndex(Index)
			? ImportedWheelLocalCenters[Index] : FVector::ZeroVector;
		const FVector LocalAxle = ImportedWheelLocalAxles.IsValidIndex(Index)
			? ImportedWheelLocalAxles[Index] : FVector::RightVector;
		const FQuat SteeringRotation = FQuat(FVector::UpVector,
			FMath::DegreesToRadians(bFrontWheel ? CurrentSteeringAngle : 0.f));
		const FQuat SpinRotation = FQuat(LocalAxle,
			FMath::DegreesToRadians(ImportedWheelSpinAngles[Index]));
		const FQuat FinalRotation = SteeringRotation * BaseRotation.Quaternion() * SpinRotation;
		const FVector ScaledCenter = BaseScale * LocalCenter;
		const FVector CenterInParent = BaseLocation + BaseRotation.RotateVector(ScaledCenter);
		Wheel->SetRelativeRotation(FinalRotation);
		Wheel->SetRelativeLocation(CenterInParent - FinalRotation.RotateVector(ScaledCenter));
	}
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
	PlayerInputComponent->BindAction(TEXT("SeederToggle"), IE_Pressed, this, &AOffeneWeiteTractor::ToggleSeeder);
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
		const float SteeringDirection = SpeedCmPerSecond < -1.f ? -1.f : 1.f;
		const float MaxSteeringAngle = 26.f;
		const float SteeringStrength = FMath::Tan(FMath::DegreesToRadians(CurrentSteeringAngle))
			/ FMath::Tan(FMath::DegreesToRadians(MaxSteeringAngle));
		AddActorLocalRotation(FRotator(0.f, SteeringStrength * SteeringDirection
			* FMath::Clamp(FMath::Abs(SpeedCmPerSecond) / 800.f, 0.f, 1.f) * 48.f * SafeDelta, 0.f));
		AddActorWorldOffset(GetActorForwardVector() * SpeedCmPerSecond * SafeDelta, false);
		const FVector Position = GetActorLocation();
		const FVector BoundedPosition(FMath::Clamp(Position.X, -199500.f, 199500.f), FMath::Clamp(Position.Y, -199500.f, 199500.f), Position.Z);
		if (!Position.Equals(BoundedPosition, .1f))
		{
			SetActorLocation(BoundedPosition, false, nullptr, ETeleportType::TeleportPhysics);
			SpeedCmPerSecond = 0.f;
		}
		EngineStartTime += SafeDelta;
	}
	else SpeedCmPerSecond = FMath::FInterpTo(SpeedCmPerSecond, 0.f, SafeDelta, 2.5f);
	const float TargetRpm = !bEngineRunning ? 0.f
		: EngineStartTime < 1.2f ? 1000.f
		: Throttle > .05f || GetSpeedKmh() > .5f ? 1800.f
		: 800.f;
	EngineRpm = FMath::FInterpTo(EngineRpm, TargetRpm, SafeDelta, 3.5f);
	for (int32 WheelIndex = 0; WheelIndex < WheelAssemblies.Num(); ++WheelIndex)
	{
		const float Radius = WheelIndex < 2 ? 47.f : 69.f;
		const float SpinDegrees = FMath::RadiansToDegrees(SpeedCmPerSecond * SafeDelta / Radius);
		if (WheelAssemblies[WheelIndex]) WheelAssemblies[WheelIndex]->AddLocalRotation(FRotator(0.f, SpinDegrees, 0.f));
	}
	CurrentSteeringAngle = FMath::FInterpConstantTo(CurrentSteeringAngle, Steering * 26.f, SafeDelta, 45.f);
	const float FrontSteeringAngle = CurrentSteeringAngle;
	for (USceneComponent* SteeringPivot : FrontSteeringPivots)
		if (SteeringPivot) SteeringPivot->SetRelativeRotation(FRotator(0.f, FrontSteeringAngle, 0.f));
	UpdateImportedTractorVisual(SafeDelta);
	if (Machine && bMachineAttached) Machine->SetRelativeLocation(FVector(-270.f, 0.f, bMachineLowered ? -117.f : -77.f));
	if (HarrowRoller && bMachineAttached && FMath::Abs(SpeedCmPerSecond) > 1.f)
	{
		const float RollDegrees = SpeedCmPerSecond / 24.f * SafeDelta * (180.f / PI);
		HarrowRoller->AddLocalRotation(FRotator(RollDegrees, 0.f, 0.f));
		for (UStaticMeshComponent* Rib : RollerRibs)
			if (Rib) Rib->AddLocalRotation(FRotator(RollDegrees, 0.f, 0.f));
	}
	if (Machine && bMachineAttached && bMachineLowered)
	{
		const FVector SeederLocation = Machine->GetComponentTransform().TransformPosition(FVector(-110.f, 0.f, 0.f));
		if (bSeederActive)
		{
			bHasLastImplementLocation = false;
			UpdateSeedingMarks(SeederLocation);
		}
		else
		{
			bHasLastSeedKernelLocation = false;
			UpdateCultivationMarks(Machine->GetComponentTransform().TransformPosition(FVector(-220.f, 0.f, 0.f)));
		}
	}
	else { bHasLastImplementLocation = false; bHasLastSeedKernelLocation = false; }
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
		SetDriverVisible(false);
		const FVector ExitLocation = GetActorLocation() + GetActorRightVector() * 230.f + FVector(0.f, 0.f, 110.f);
		DriverCharacter->SetActorLocation(ExitLocation, false, nullptr, ETeleportType::TeleportPhysics);
		DriverCharacter->SetDrivingState(false);
		PlayerController->Possess(DriverCharacter);
		DriverCharacter->SetDrivingState(false);
		DriverCharacter->SetTractor(this);
	}
}
void AOffeneWeiteTractor::ToggleMachine()
{
	if (bMachineAttached)
	{
		bMachineAttached = false;
		bMachineLowered = false;
		bHasLastImplementLocation = false;
		bHasLastSeedKernelLocation = false;
		Machine->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		MachineMapLocation = Machine->GetComponentLocation();
		SetImplementVisible(true);
		PlayCouplingClick();
		return;
	}
	if (FVector::Dist2D(GetActorLocation(), MachineMapLocation) > 580.f) return;
	bMachineAttached = true;
	Machine->AttachToComponent(Root, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Machine->SetRelativeLocation(FVector(-270.f, 0.f, bMachineLowered ? -117.f : -77.f));
	Machine->SetRelativeRotation(FRotator::ZeroRotator);
	SetImplementVisible(true);
	PlayCouplingClick();
}
void AOffeneWeiteTractor::ToggleMachineHeight() { if (bMachineAttached) { bMachineLowered = !bMachineLowered; bHasLastImplementLocation = false; bHasLastSeedKernelLocation = false; SeedKernelSpacingRemainder = 0.f; PlayCouplingClick(); } }
void AOffeneWeiteTractor::ToggleSeeder() { if (bMachineAttached) SetSeederActive(!bSeederActive); }
float AOffeneWeiteTractor::GetSpeedKmh() const { return FMath::Abs(SpeedCmPerSecond) * .036f; }
int32 AOffeneWeiteTractor::GetEngineRpm() const
{
	return FMath::RoundToInt(EngineRpm / 10.f) * 10;
}
