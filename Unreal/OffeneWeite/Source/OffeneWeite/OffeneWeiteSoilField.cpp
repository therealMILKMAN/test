#include "OffeneWeiteSoilField.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AOffeneWeiteSoilField::AOffeneWeiteSoilField()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	GrassCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GrassGroundCells"));
	GrassCells->SetupAttachment(Root);
	SoilCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("CultivatedGroundCells"));
	SoilCells->SetupAttachment(Root);
	if (PlaneMesh.Succeeded())
	{
		GrassCells->SetStaticMesh(PlaneMesh.Object);
		SoilCells->SetStaticMesh(PlaneMesh.Object);
	}
	for (UInstancedStaticMeshComponent* Cells : {GrassCells.Get(), SoilCells.Get()})
	{
		Cells->SetMobility(EComponentMobility::Movable);
		Cells->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cells->SetCastShadow(false);
	}
	GrassCells->ComponentTags.AddUnique(FName(TEXT("Soil_Grass")));
	SoilCells->ComponentTags.AddUnique(FName(TEXT("Soil_Cultivated")));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMaterial)
	{
		if (UMaterialInstanceDynamic* Grass = UMaterialInstanceDynamic::Create(BaseMaterial, GrassCells))
		{
			Grass->SetVectorParameterValue(TEXT("Color"), FLinearColor(.018f, .055f, .009f, 1.f));
			GrassCells->SetMaterial(0, Grass);
		}
		if (UMaterialInstanceDynamic* Soil = UMaterialInstanceDynamic::Create(BaseMaterial, SoilCells))
		{
			Soil->SetVectorParameterValue(TEXT("Color"), FLinearColor(.28f, .105f, .035f, 1.f));
			SoilCells->SetMaterial(0, Soil);
		}
	}
	GrassInstanceForCell.Init(INDEX_NONE, CellsPerSide * CellsPerSide);
}

void AOffeneWeiteSoilField::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	constexpr int32 CellsPerFrame = 4096;
	const int32 CellCount = CellsPerSide * CellsPerSide;
	const int32 EndCell = FMath::Min(NextCellIndex + CellsPerFrame, CellCount);
	TArray<FTransform> InstanceTransforms;
	TArray<int32> BatchCellIndices;
	InstanceTransforms.Reserve(EndCell - NextCellIndex);
	BatchCellIndices.Reserve(EndCell - NextCellIndex);
	for (; NextCellIndex < EndCell; ++NextCellIndex)
	{
		const int32 CellX = NextCellIndex % CellsPerSide;
		const int32 CellY = NextCellIndex / CellsPerSide;
		const int32 WorldCellX = GridMinCellX + CellX;
		const int32 WorldCellY = GridMinCellY + CellY;
		const FVector Center((WorldCellX + .5f) * CellSizeCm, (WorldCellY + .5f) * CellSizeCm, -7.5f);
		const FIntPoint WorldCell(WorldCellX, WorldCellY);
		if (CultivatedWorldCells.Contains(WorldCell))
		{
			if (!VisibleSoilCells.Contains(WorldCell))
			{
				SoilCells->AddInstance(FTransform(FRotator::ZeroRotator, Center, FVector(.5f, .5f, 1.f)));
				VisibleSoilCells.Add(WorldCell);
			}
			continue;
		}
		InstanceTransforms.Emplace(FRotator::ZeroRotator, Center, FVector(.5f, .5f, 1.f));
		BatchCellIndices.Add(NextCellIndex);
	}
	const TArray<int32> InstanceIndices = GrassCells->AddInstances(InstanceTransforms, true, false, false);
	for (int32 Index = 0; Index < InstanceIndices.Num() && Index < BatchCellIndices.Num(); ++Index)
		GrassInstanceForCell[BatchCellIndices[Index]] = InstanceIndices[Index];
	if (NextCellIndex == CellCount)
	{
		SetActorTickEnabled(false);
		const TArray<TPair<FVector, FVector>> Segments = MoveTemp(PendingCultivationSegments);
		for (const TPair<FVector, FVector>& Segment : Segments)
			Cultivate(GetWorld(), Segment.Key, Segment.Value, 300.f);
	}
}

void AOffeneWeiteSoilField::RecenterAround(const FVector& WorldLocation)
{
	const int32 WorldCellX = FMath::FloorToInt(WorldLocation.X / CellSizeCm);
	const int32 WorldCellY = FMath::FloorToInt(WorldLocation.Y / CellSizeCm);
	constexpr int32 HalfWindow = CellsPerSide / 2;
	const int32 NewGridMinCellX = FMath::FloorToInt(static_cast<float>(WorldCellX) / HalfWindow) * HalfWindow - HalfWindow;
	const int32 NewGridMinCellY = FMath::FloorToInt(static_cast<float>(WorldCellY) / HalfWindow) * HalfWindow - HalfWindow;
	if (GridMinCellX == NewGridMinCellX && GridMinCellY == NewGridMinCellY) return;
	GridMinCellX = NewGridMinCellX;
	GridMinCellY = NewGridMinCellY;
	GrassCells->ClearInstances();
	GrassInstanceForCell.Init(INDEX_NONE, CellsPerSide * CellsPerSide);
	NextCellIndex = 0;
	SetActorTickEnabled(true);
}

void AOffeneWeiteSoilField::ConvertCell(int32 WorldCellX, int32 WorldCellY)
{
	CultivatedWorldCells.Add(FIntPoint(WorldCellX, WorldCellY));
	const int32 CellX = WorldCellX - GridMinCellX;
	const int32 CellY = WorldCellY - GridMinCellY;
	if (CellX < 0 || CellX >= CellsPerSide || CellY < 0 || CellY >= CellsPerSide) return;
	const int32 CellIndex = CellY * CellsPerSide + CellX;
	const int32 InstanceIndex = GrassInstanceForCell[CellIndex];
	const FIntPoint WorldCell(WorldCellX, WorldCellY);
	if (InstanceIndex == INDEX_NONE)
	{
		if (NextCellIndex == CellsPerSide * CellsPerSide && !VisibleSoilCells.Contains(WorldCell))
		{
			const FVector Center((WorldCellX + .5f) * CellSizeCm, (WorldCellY + .5f) * CellSizeCm, -7.5f);
			SoilCells->AddInstance(FTransform(FRotator::ZeroRotator, Center, FVector(.5f, .5f, 1.f)));
			VisibleSoilCells.Add(WorldCell);
		}
		return;
	}
	FTransform CellTransform;
	if (!GrassCells->GetInstanceTransform(InstanceIndex, CellTransform)) return;
	FTransform HiddenTransform = CellTransform;
	HiddenTransform.SetScale3D(FVector(.001f));
	if (!GrassCells->UpdateInstanceTransform(InstanceIndex, HiddenTransform, false, true, true)) return;
	GrassInstanceForCell[CellIndex] = INDEX_NONE;
	SoilCells->AddInstance(CellTransform);
	VisibleSoilCells.Add(WorldCell);
}

void AOffeneWeiteSoilField::Cultivate(UWorld* World, const FVector& Start, const FVector& End, float Width)
{
	if (!World) return;
	AOffeneWeiteSoilField* Field = nullptr;
	for (TActorIterator<AOffeneWeiteSoilField> It(World); It; ++It)
	{
		Field = *It;
		break;
	}
	if (!Field) return;
	Field->RecenterAround(End);
	if (Field->NextCellIndex < CellsPerSide * CellsPerSide)
	{
		Field->PendingCultivationSegments.Emplace(Start, End);
		return;
	}

	const FVector2D Start2D(Start.X, Start.Y);
	const FVector2D Travel(End.X - Start.X, End.Y - Start.Y);
	const float Distance = Travel.Size();
	const float RasterWidth = Width + CellSizeCm * .5f;
	const int32 SampleCount = FMath::Max(1, FMath::CeilToInt(Distance / (CellSizeCm * .5f)));
	const int32 AcrossCount = FMath::Max(1, FMath::CeilToInt(RasterWidth / (CellSizeCm * .5f)));
	for (int32 AlongIndex = 0; AlongIndex <= SampleCount; ++AlongIndex)
	{
		const float AlongAlpha = static_cast<float>(AlongIndex) / SampleCount;
		const FVector2D AlongPoint = Start2D + Travel * AlongAlpha;
		for (int32 AcrossIndex = 0; AcrossIndex <= AcrossCount; ++AcrossIndex)
		{
			const float AcrossOffset = -RasterWidth * .5f + RasterWidth * AcrossIndex / AcrossCount;
			const FVector2D Sample = AlongPoint + FVector2D(-Travel.Y, Travel.X).GetSafeNormal() * AcrossOffset;
			const int32 WorldCellX = FMath::FloorToInt(Sample.X / CellSizeCm);
			const int32 WorldCellY = FMath::FloorToInt(Sample.Y / CellSizeCm);
			Field->ConvertCell(WorldCellX, WorldCellY);
		}
	}
}
