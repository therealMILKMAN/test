#include "OffeneWeiteSoilField.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/ArchiveLoadCompressedProxy.h"
#include "Serialization/ArchiveSaveCompressedProxy.h"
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
		const FVector Center((WorldCellX + .5f) * DisplayCellCm, (WorldCellY + .5f) * DisplayCellCm, -7.5f);
		const FIntPoint WorldCell(WorldCellX, WorldCellY);
		if (CultivatedDisplayCells.Contains(WorldCell))
		{
			SoilCells->AddInstance(FTransform(FRotator::ZeroRotator, Center, FVector(.5f, .5f, 1.f)));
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
	const int32 WorldCellX = FMath::FloorToInt(WorldLocation.X / DisplayCellCm);
	const int32 WorldCellY = FMath::FloorToInt(WorldLocation.Y / DisplayCellCm);
	constexpr int32 HalfWindow = CellsPerSide / 2;
	const int32 NewGridMinCellX = FMath::FloorToInt(static_cast<float>(WorldCellX) / HalfWindow) * HalfWindow - HalfWindow;
	const int32 NewGridMinCellY = FMath::FloorToInt(static_cast<float>(WorldCellY) / HalfWindow) * HalfWindow - HalfWindow;
	if (GridMinCellX == NewGridMinCellX && GridMinCellY == NewGridMinCellY) return;
	GridMinCellX = NewGridMinCellX;
	GridMinCellY = NewGridMinCellY;
	GrassCells->ClearInstances();
	SoilCells->ClearInstances();
	GrassInstanceForCell.Init(INDEX_NONE, CellsPerSide * CellsPerSide);
	NextCellIndex = 0;
	SetActorTickEnabled(true);
}

void AOffeneWeiteSoilField::ConvertFineCell(int32 WorldCellX, int32 WorldCellY)
{
	const int32 TileX = FMath::FloorToInt(static_cast<float>(WorldCellX) / SoilTileCells);
	const int32 TileY = FMath::FloorToInt(static_cast<float>(WorldCellY) / SoilTileCells);
	const int32 LocalX = WorldCellX - TileX * SoilTileCells;
	const int32 LocalY = WorldCellY - TileY * SoilTileCells;
	const int32 BitIndex = LocalY * SoilTileCells + LocalX;
	TArray<uint8>& Tile = CultivatedTiles.FindOrAdd(FIntPoint(TileX, TileY));
	if (Tile.IsEmpty()) Tile.Init(0, SoilTileBytes);
	const uint8 BitMask = static_cast<uint8>(1u << (BitIndex & 7));
	if ((Tile[BitIndex >> 3] & BitMask) != 0) return;
	Tile[BitIndex >> 3] |= BitMask;
	bUnsavedSoil = true;

	const float CellCenterX = (WorldCellX + .5f) * SoilRasterCellCm;
	const float CellCenterY = (WorldCellY + .5f) * SoilRasterCellCm;
	const int32 DisplayCellX = FMath::FloorToInt(CellCenterX / DisplayCellCm);
	const int32 DisplayCellY = FMath::FloorToInt(CellCenterY / DisplayCellCm);
	const FIntPoint DisplayCell(DisplayCellX, DisplayCellY);
	const bool bNewDisplayCell = !CultivatedDisplayCells.Contains(DisplayCell);
	CultivatedDisplayCells.Add(DisplayCell);
	CultivatedMapCells.Add(FIntPoint(FMath::FloorToInt(CellCenterX / MapCellCm), FMath::FloorToInt(CellCenterY / MapCellCm)));
	if (bNewDisplayCell) ConvertDisplayCell(DisplayCellX, DisplayCellY);
}

void AOffeneWeiteSoilField::ConvertDisplayCell(int32 WorldCellX, int32 WorldCellY)
{
	const int32 CellX = WorldCellX - GridMinCellX;
	const int32 CellY = WorldCellY - GridMinCellY;
	if (CellX < 0 || CellX >= CellsPerSide || CellY < 0 || CellY >= CellsPerSide) return;
	const int32 CellIndex = CellY * CellsPerSide + CellX;
	const int32 InstanceIndex = GrassInstanceForCell[CellIndex];
	if (InstanceIndex == INDEX_NONE)
	{
		if (NextCellIndex == CellsPerSide * CellsPerSide)
		{
			const FVector Center((WorldCellX + .5f) * DisplayCellCm, (WorldCellY + .5f) * DisplayCellCm, -7.5f);
			SoilCells->AddInstance(FTransform(FRotator::ZeroRotator, Center, FVector(.5f, .5f, 1.f)));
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
}

AOffeneWeiteSoilField* AOffeneWeiteSoilField::Find(UWorld* World)
{
	if (!World) return nullptr;
	for (TActorIterator<AOffeneWeiteSoilField> It(World); It; ++It) return *It;
	return nullptr;
}

bool AOffeneWeiteSoilField::IsCultivatedAtWorldPosition(const FVector& WorldPosition) const
{
	const int32 FineX = FMath::FloorToInt(WorldPosition.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(WorldPosition.Y / SoilRasterCellCm);
	const int32 TileX = FMath::FloorToInt(static_cast<float>(FineX) / SoilTileCells);
	const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
	const TArray<uint8>* Tile = CultivatedTiles.Find(FIntPoint(TileX, TileY));
	if (!Tile) return false;
	const int32 LocalX = FineX - TileX * SoilTileCells;
	const int32 LocalY = FineY - TileY * SoilTileCells;
	const int32 BitIndex = LocalY * SoilTileCells + LocalX;
	return (Tile->IsValidIndex(BitIndex >> 3) && ((*Tile)[BitIndex >> 3] & (1u << (BitIndex & 7))) != 0);
}

bool AOffeneWeiteSoilField::IsMapCellCultivated(int32 WorldMapCellX, int32 WorldMapCellY) const
{
	return CultivatedMapCells.Contains(FIntPoint(WorldMapCellX, WorldMapCellY));
}

bool AOffeneWeiteSoilField::ExportCultivatedSoil(TArray<uint8>& OutData) const
{
	OutData.Reset();
	if (CultivatedTiles.IsEmpty()) return true;
	TMap<FIntPoint, TArray<uint8>> TilesToSave = CultivatedTiles;
	TArray<uint8> CompressedData;
	FArchiveSaveCompressedProxy Compressor(CompressedData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 1;
	Compressor << FormatVersion;
	Compressor << TilesToSave;
	Compressor.Flush();
	if (Compressor.GetError()) return false;
	OutData = MoveTemp(CompressedData);
	return true;
}

bool AOffeneWeiteSoilField::ImportCultivatedSoil(const TArray<uint8>& InData)
{
	bUnsavedSoil = false;
	CultivatedTiles.Reset();
	CultivatedDisplayCells.Reset();
	CultivatedMapCells.Reset();
	if (GrassCells) GrassCells->ClearInstances();
	if (SoilCells) SoilCells->ClearInstances();
	GrassInstanceForCell.Init(INDEX_NONE, CellsPerSide * CellsPerSide);
	NextCellIndex = 0;
	SetActorTickEnabled(true);
	if (InData.IsEmpty()) return true;

	FArchiveLoadCompressedProxy Decompressor(InData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 0;
	Decompressor << FormatVersion;
	if (FormatVersion != 1) return false;
	Decompressor << CultivatedTiles;
	if (Decompressor.GetError())
	{
		CultivatedTiles.Reset();
		return false;
	}
	for (const TPair<FIntPoint, TArray<uint8>>& TilePair : CultivatedTiles)
	{
		if (TilePair.Value.Num() != SoilTileBytes)
		{
			CultivatedTiles.Reset();
			CultivatedDisplayCells.Reset();
			CultivatedMapCells.Reset();
			return false;
		}
		for (int32 ByteIndex = 0; ByteIndex < SoilTileBytes; ++ByteIndex)
		{
			const uint8 Byte = TilePair.Value[ByteIndex];
			if (Byte == 0) continue;
			for (int32 Bit = 0; Bit < 8; ++Bit)
			{
				if ((Byte & (1u << Bit)) == 0) continue;
				const int32 LocalFineIndex = ByteIndex * 8 + Bit;
				const int32 FineX = TilePair.Key.X * SoilTileCells + LocalFineIndex % SoilTileCells;
				const int32 FineY = TilePair.Key.Y * SoilTileCells + LocalFineIndex / SoilTileCells;
				const float WorldX = (FineX + .5f) * SoilRasterCellCm;
				const float WorldY = (FineY + .5f) * SoilRasterCellCm;
				CultivatedDisplayCells.Add(FIntPoint(FMath::FloorToInt(WorldX / DisplayCellCm), FMath::FloorToInt(WorldY / DisplayCellCm)));
				CultivatedMapCells.Add(FIntPoint(FMath::FloorToInt(WorldX / MapCellCm), FMath::FloorToInt(WorldY / MapCellCm)));
			}
		}
	}
	return true;
}

void AOffeneWeiteSoilField::ClearCultivatedSoil()
{
	ImportCultivatedSoil(TArray<uint8>());
	bUnsavedSoil = true;
}

void AOffeneWeiteSoilField::Cultivate(UWorld* World, const FVector& Start, const FVector& End, float Width)
{
	AOffeneWeiteSoilField* Field = Find(World);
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
	const float RasterWidth = Width + SoilRasterCellCm;
	const int32 SampleCount = FMath::Max(1, FMath::CeilToInt(Distance / SoilRasterCellCm));
	const int32 AcrossCount = FMath::Max(1, FMath::CeilToInt(RasterWidth / SoilRasterCellCm));
	for (int32 AlongIndex = 0; AlongIndex <= SampleCount; ++AlongIndex)
	{
		const float AlongAlpha = static_cast<float>(AlongIndex) / SampleCount;
		const FVector2D AlongPoint = Start2D + Travel * AlongAlpha;
		for (int32 AcrossIndex = 0; AcrossIndex <= AcrossCount; ++AcrossIndex)
		{
			const float AcrossOffset = -RasterWidth * .5f + RasterWidth * AcrossIndex / AcrossCount;
			const FVector2D Sample = AlongPoint + FVector2D(-Travel.Y, Travel.X).GetSafeNormal() * AcrossOffset;
			const int32 WorldCellX = FMath::FloorToInt(Sample.X / SoilRasterCellCm);
			const int32 WorldCellY = FMath::FloorToInt(Sample.Y / SoilRasterCellCm);
			Field->ConvertFineCell(WorldCellX, WorldCellY);
		}
	}
}
