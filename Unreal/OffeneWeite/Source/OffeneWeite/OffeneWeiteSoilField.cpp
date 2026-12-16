#include "OffeneWeiteSoilField.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SeedMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SoilCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FineCultivatedSoil"));
	SoilCells->SetupAttachment(Root);
	SeedCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FineSeedKernels"));
	SeedCells->SetupAttachment(Root);
	if (PlaneMesh.Succeeded()) SoilCells->SetStaticMesh(PlaneMesh.Object);
	if (SeedMesh.Succeeded()) SeedCells->SetStaticMesh(SeedMesh.Object);
	for (UInstancedStaticMeshComponent* Component : {SoilCells.Get(), SeedCells.Get()})
	{
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
	}
	SoilCells->ComponentTags.AddUnique(FName(TEXT("Soil_Cultivated")));
	SeedCells->ComponentTags.AddUnique(FName(TEXT("Soil_Seeded")));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMaterial)
	{
		if (UMaterialInstanceDynamic* Soil = UMaterialInstanceDynamic::Create(BaseMaterial, SoilCells))
		{
			Soil->SetVectorParameterValue(TEXT("Color"), FLinearColor(.28f, .105f, .035f, 1.f));
			SoilCells->SetMaterial(0, Soil);
		}
		if (UMaterialInstanceDynamic* Seed = UMaterialInstanceDynamic::Create(BaseMaterial, SeedCells))
		{
			Seed->SetVectorParameterValue(TEXT("Color"), FLinearColor(.85f, .012f, .006f, 1.f));
			SeedCells->SetMaterial(0, Seed);
		}
	}
}

void AOffeneWeiteSoilField::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	VisualRefreshSeconds += DeltaSeconds;
	if (VisualRefreshSeconds < .25f) return;
	VisualRefreshSeconds = 0.f;
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* PlayerPawn = Controller ? Controller->GetPawn() : nullptr;
	if (!PlayerPawn) return;
	const FVector Center = PlayerPawn->GetActorLocation();
	const FIntPoint NewAnchor(
		FMath::FloorToInt(Center.X / ViewAnchorSpacingCm),
		FMath::FloorToInt(Center.Y / ViewAnchorSpacingCm));
	if (!bHasViewAnchor || NewAnchor != ViewAnchor || bSoilVisualsDirty)
	{
		ViewAnchor = NewAnchor;
		bHasViewAnchor = true;
		RefreshVisibleGround(Center);
	}
}

void AOffeneWeiteSoilField::AddTileInstances(
	const TMap<FIntPoint, TArray<uint8>>& Tiles,
	const FVector& Center,
	UInstancedStaticMeshComponent* Component,
	TSet<FIntPoint>& VisibleCells,
	float ZOffset,
	float MeshScale)
{
	if (!Component) return;
	constexpr int32 CellsPerBatch = 8192;
	TArray<FTransform> Batch;
	Batch.Reserve(CellsPerBatch);
	const int32 MinFineX = FMath::FloorToInt((Center.X - ViewRadiusCm) / SoilRasterCellCm);
	const int32 MaxFineX = FMath::CeilToInt((Center.X + ViewRadiusCm) / SoilRasterCellCm);
	const int32 MinFineY = FMath::FloorToInt((Center.Y - ViewRadiusCm) / SoilRasterCellCm);
	const int32 MaxFineY = FMath::CeilToInt((Center.Y + ViewRadiusCm) / SoilRasterCellCm);
	const int32 MinTileX = FMath::FloorToInt(static_cast<float>(MinFineX) / SoilTileCells);
	const int32 MaxTileX = FMath::FloorToInt(static_cast<float>(MaxFineX) / SoilTileCells);
	const int32 MinTileY = FMath::FloorToInt(static_cast<float>(MinFineY) / SoilTileCells);
	const int32 MaxTileY = FMath::FloorToInt(static_cast<float>(MaxFineY) / SoilTileCells);
	const float RadiusSquared = ViewRadiusCm * ViewRadiusCm;
	auto FlushBatch = [&]()
	{
		if (!Batch.IsEmpty())
		{
			Component->AddInstances(Batch, true, false, false);
			Batch.Reset();
		}
	};
	for (int32 TileY = MinTileY; TileY <= MaxTileY; ++TileY)
	for (int32 TileX = MinTileX; TileX <= MaxTileX; ++TileX)
	{
		const TArray<uint8>* Tile = Tiles.Find(FIntPoint(TileX, TileY));
		if (!Tile || Tile->Num() != SoilTileBytes) continue;
		for (int32 ByteIndex = 0; ByteIndex < SoilTileBytes; ++ByteIndex)
		{
			const uint8 Byte = (*Tile)[ByteIndex];
			if (Byte == 0) continue;
			for (int32 Bit = 0; Bit < 8; ++Bit)
			{
				if ((Byte & (1u << Bit)) == 0) continue;
				const int32 LocalIndex = ByteIndex * 8 + Bit;
				const int32 FineX = TileX * SoilTileCells + LocalIndex % SoilTileCells;
				const int32 FineY = TileY * SoilTileCells + LocalIndex / SoilTileCells;
				const float WorldX = (FineX + .5f) * SoilRasterCellCm;
				const float WorldY = (FineY + .5f) * SoilRasterCellCm;
				const float DeltaX = WorldX - Center.X;
				const float DeltaY = WorldY - Center.Y;
				if (DeltaX * DeltaX + DeltaY * DeltaY > RadiusSquared) continue;
				VisibleCells.Add(FIntPoint(FineX, FineY));
			Batch.Emplace(FRotator::ZeroRotator, FVector(WorldX, WorldY, ZOffset), FVector(MeshScale));
				if (Batch.Num() >= CellsPerBatch) FlushBatch();
			}
		}
	}
	FlushBatch();
}

void AOffeneWeiteSoilField::RefreshVisibleGround(const FVector& Center)
{
	ViewCenter = Center;
	SoilCells->ClearInstances();
	SeedCells->ClearInstances();
	VisibleSeedCells.Reset();
	AddSoilRuns(Center);
	AddTileInstances(SeedTiles, Center, SeedCells, VisibleSeedCells, -7.0f, .01f);
	bSoilVisualsDirty = false;
}

void AOffeneWeiteSoilField::AddSoilRuns(const FVector& Center)
{
	constexpr int32 RunsPerBatch = 8192;
	TArray<FTransform> Batch;
	Batch.Reserve(RunsPerBatch);
	auto FlushBatch = [&]()
	{
		if (!Batch.IsEmpty())
		{
			SoilCells->AddInstances(Batch, true, false, false);
			Batch.Reset();
		}
	};
	const int32 MinFineY = FMath::FloorToInt((Center.Y - ViewRadiusCm) / SoilRasterCellCm);
	const int32 MaxFineY = FMath::CeilToInt((Center.Y + ViewRadiusCm) / SoilRasterCellCm);
	for (int32 FineY = MinFineY; FineY <= MaxFineY; ++FineY)
	{
		const float WorldY = (FineY + .5f) * SoilRasterCellCm;
		const float DeltaY = WorldY - Center.Y;
		const float RemainingRadiusSquared = ViewRadiusCm * ViewRadiusCm - DeltaY * DeltaY;
		if (RemainingRadiusSquared <= 0.f) continue;
		const float HalfWidth = FMath::Sqrt(RemainingRadiusSquared);
		const int32 MinFineX = FMath::FloorToInt((Center.X - HalfWidth) / SoilRasterCellCm);
		const int32 MaxFineX = FMath::CeilToInt((Center.X + HalfWidth) / SoilRasterCellCm);
		const int32 MinTileX = FMath::FloorToInt(static_cast<float>(MinFineX) / SoilTileCells);
		const int32 MaxTileX = FMath::FloorToInt(static_cast<float>(MaxFineX) / SoilTileCells);
		const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
		const int32 LocalY = FineY - TileY * SoilTileCells;
		int32 RunStart = INDEX_NONE;
		int32 RunEnd = INDEX_NONE;
		auto EmitRun = [&]()
		{
			if (RunStart == INDEX_NONE) return;
			const float LengthCm = (RunEnd - RunStart) * SoilRasterCellCm;
			const float CenterX = (RunStart + RunEnd) * .5f * SoilRasterCellCm;
			Batch.Emplace(FRotator::ZeroRotator, FVector(CenterX, WorldY, -7.6f), FVector(LengthCm / 100.f, SoilRasterCellCm / 100.f, 1.f));
			RunStart = INDEX_NONE;
			RunEnd = INDEX_NONE;
			if (Batch.Num() >= RunsPerBatch) FlushBatch();
		};
		for (int32 TileX = MinTileX; TileX <= MaxTileX; ++TileX)
		{
			const TArray<uint8>* Tile = CultivatedTiles.Find(FIntPoint(TileX, TileY));
			const int32 TileFineMinX = TileX * SoilTileCells;
			const int32 LocalMinX = FMath::Max(0, MinFineX - TileFineMinX);
			const int32 LocalMaxX = FMath::Min(SoilTileCells - 1, MaxFineX - TileFineMinX);
			if (!Tile || Tile->Num() != SoilTileBytes)
			{
				EmitRun();
				continue;
			}
			const int32 FirstByte = LocalMinX >> 3;
			const int32 LastByte = LocalMaxX >> 3;
			const int32 RowByteBase = LocalY * (SoilTileCells / 8);
			for (int32 ByteX = FirstByte; ByteX <= LastByte; ++ByteX)
			{
				const uint8 Byte = (*Tile)[RowByteBase + ByteX];
				if (Byte == 0)
				{
					EmitRun();
					continue;
				}
				for (int32 Bit = 0; Bit < 8; ++Bit)
				{
					const int32 LocalX = ByteX * 8 + Bit;
					const bool bCultivated = LocalX >= LocalMinX && LocalX <= LocalMaxX && (Byte & (1u << Bit)) != 0;
					const int32 FineX = TileFineMinX + LocalX;
					if (bCultivated)
					{
						if (RunStart == INDEX_NONE) RunStart = FineX;
						RunEnd = FineX + 1;
					}
					else EmitRun();
				}
			}
		}
		EmitRun();
	}
	FlushBatch();
}

void AOffeneWeiteSoilField::UpdateVisibleCell(const FVector& WorldPosition)
{
	if (!bHasViewAnchor) return;
	const float DeltaX = WorldPosition.X - ViewCenter.X;
	const float DeltaY = WorldPosition.Y - ViewCenter.Y;
	if (DeltaX * DeltaX + DeltaY * DeltaY > ViewRadiusCm * ViewRadiusCm) return;
	const int32 FineX = FMath::FloorToInt(WorldPosition.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(WorldPosition.Y / SoilRasterCellCm);
	const FIntPoint FineCell(FineX, FineY);
	if (SeedTiles.Contains(FIntPoint(FMath::FloorToInt(static_cast<float>(FineX) / SoilTileCells), FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells))) && !VisibleSeedCells.Contains(FineCell) && IsSeededAtWorldPosition(WorldPosition))
	{
		SeedCells->AddInstance(FTransform(FRotator::ZeroRotator, FVector(WorldPosition.X, WorldPosition.Y, -7.0f), FVector(.01f)));
		VisibleSeedCells.Add(FineCell);
	}
}

bool AOffeneWeiteSoilField::SetRasterCell(TMap<FIntPoint, TArray<uint8>>& Tiles, int32 FineX, int32 FineY)
{
	const int32 TileX = FMath::FloorToInt(static_cast<float>(FineX) / SoilTileCells);
	const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
	const int32 LocalX = FineX - TileX * SoilTileCells;
	const int32 LocalY = FineY - TileY * SoilTileCells;
	const int32 BitIndex = LocalY * SoilTileCells + LocalX;
	TArray<uint8>& Tile = Tiles.FindOrAdd(FIntPoint(TileX, TileY));
	if (Tile.IsEmpty()) Tile.Init(0, SoilTileBytes);
	const uint8 Mask = static_cast<uint8>(1u << (BitIndex & 7));
	if ((Tile[BitIndex >> 3] & Mask) != 0) return false;
	Tile[BitIndex >> 3] |= Mask;
	bUnsavedSoil = true;
	if (&Tiles == &CultivatedTiles)
		CultivatedMapCells.Add(FIntPoint(FMath::FloorToInt(static_cast<float>(FineX) / 1000.f), FMath::FloorToInt(static_cast<float>(FineY) / 1000.f)));
	return true;
}

void AOffeneWeiteSoilField::AddVisibleSoilCell(int32 FineX, int32 FineY)
{
	const FVector WorldPosition((FineX + .5f) * SoilRasterCellCm, (FineY + .5f) * SoilRasterCellCm, 0.f);
	const float DeltaX = WorldPosition.X - ViewCenter.X;
	const float DeltaY = WorldPosition.Y - ViewCenter.Y;
	if (bHasViewAnchor && DeltaX * DeltaX + DeltaY * DeltaY <= ViewRadiusCm * ViewRadiusCm)
		bSoilVisualsDirty = true;
}

void AOffeneWeiteSoilField::AddVisibleSeedCell(int32 FineX, int32 FineY)
{
	const FIntPoint Cell(FineX, FineY);
	if (VisibleSeedCells.Contains(Cell)) return;
	const FVector WorldPosition((FineX + .5f) * SoilRasterCellCm, (FineY + .5f) * SoilRasterCellCm, 0.f);
	UpdateVisibleCell(WorldPosition);
}

bool AOffeneWeiteSoilField::IsCultivatedAtWorldPosition(const FVector& Position) const
{
	const int32 FineX = FMath::FloorToInt(Position.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(Position.Y / SoilRasterCellCm);
	const int32 TileX = FMath::FloorToInt(static_cast<float>(FineX) / SoilTileCells);
	const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
	const TArray<uint8>* Tile = CultivatedTiles.Find(FIntPoint(TileX, TileY));
	if (!Tile || Tile->Num() != SoilTileBytes) return false;
	const int32 BitIndex = (FineY - TileY * SoilTileCells) * SoilTileCells + FineX - TileX * SoilTileCells;
	return ((*Tile)[BitIndex >> 3] & (1u << (BitIndex & 7))) != 0;
}

bool AOffeneWeiteSoilField::IsSeededAtWorldPosition(const FVector& Position) const
{
	const int32 FineX = FMath::FloorToInt(Position.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(Position.Y / SoilRasterCellCm);
	const int32 TileX = FMath::FloorToInt(static_cast<float>(FineX) / SoilTileCells);
	const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
	const TArray<uint8>* Tile = SeedTiles.Find(FIntPoint(TileX, TileY));
	if (!Tile || Tile->Num() != SoilTileBytes) return false;
	const int32 BitIndex = (FineY - TileY * SoilTileCells) * SoilTileCells + FineX - TileX * SoilTileCells;
	return ((*Tile)[BitIndex >> 3] & (1u << (BitIndex & 7))) != 0;
}

bool AOffeneWeiteSoilField::IsMapCellCultivated(int32 MapCellX, int32 MapCellY) const
{
	return CultivatedMapCells.Contains(FIntPoint(MapCellX, MapCellY));
}

bool AOffeneWeiteSoilField::RecordSeedAtWorldPosition(const FVector& WorldPosition)
{
	const int32 FineX = FMath::FloorToInt(WorldPosition.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(WorldPosition.Y / SoilRasterCellCm);
	if (!SetRasterCell(SeedTiles, FineX, FineY)) return false;
	AddVisibleSeedCell(FineX, FineY);
	return true;
}

void AOffeneWeiteSoilField::RecordSeedFurrowAtWorldPosition(const FVector& WorldPosition, const FVector& Across, float WidthCm)
{
	const float RasterWidth = WidthCm + SoilRasterCellCm;
	const int32 AcrossCount = FMath::Max(1, FMath::CeilToInt(RasterWidth / SoilRasterCellCm));
	for (int32 Index = 0; Index <= AcrossCount; ++Index)
	{
		const float Offset = -RasterWidth * .5f + RasterWidth * Index / AcrossCount;
		const FVector Sample = WorldPosition + Across * Offset;
		const int32 FineX = FMath::FloorToInt(Sample.X / SoilRasterCellCm);
		const int32 FineY = FMath::FloorToInt(Sample.Y / SoilRasterCellCm);
		if (SetRasterCell(CultivatedTiles, FineX, FineY)) AddVisibleSoilCell(FineX, FineY);
	}
}

void AOffeneWeiteSoilField::Cultivate(UWorld* World, const FVector& Start, const FVector& End, float Width)
{
	AOffeneWeiteSoilField* Field = Find(World);
	if (!Field) return;
	const FVector2D Start2D(Start.X, Start.Y);
	const FVector2D Travel(End.X - Start.X, End.Y - Start.Y);
	const float Distance = Travel.Size();
	if (Distance <= KINDA_SMALL_NUMBER) return;
	const float RasterWidth = Width + SoilRasterCellCm;
	const int32 AlongCount = FMath::Max(1, FMath::CeilToInt(Distance / SoilRasterCellCm));
	const int32 AcrossCount = FMath::Max(1, FMath::CeilToInt(RasterWidth / SoilRasterCellCm));
	for (int32 AlongIndex = 0; AlongIndex <= AlongCount; ++AlongIndex)
	{
		const FVector2D Point = Start2D + Travel * (static_cast<float>(AlongIndex) / AlongCount);
		for (int32 AcrossIndex = 0; AcrossIndex <= AcrossCount; ++AcrossIndex)
		{
			const float Across = -RasterWidth * .5f + RasterWidth * AcrossIndex / AcrossCount;
			const FVector2D Sample = Point + FVector2D(-Travel.Y, Travel.X).GetSafeNormal() * Across;
			const int32 FineX = FMath::FloorToInt(Sample.X / SoilRasterCellCm);
			const int32 FineY = FMath::FloorToInt(Sample.Y / SoilRasterCellCm);
			if (Field->SetRasterCell(Field->CultivatedTiles, FineX, FineY)) Field->AddVisibleSoilCell(FineX, FineY);
		}
	}
}

AOffeneWeiteSoilField* AOffeneWeiteSoilField::Find(UWorld* World)
{
	if (!World) return nullptr;
	for (TActorIterator<AOffeneWeiteSoilField> It(World); It; ++It) return *It;
	return nullptr;
}

bool AOffeneWeiteSoilField::ExportCultivatedSoil(TArray<uint8>& OutData) const
{
	OutData.Reset();
	if (CultivatedTiles.IsEmpty() && SeedTiles.IsEmpty()) return true;
	TMap<FIntPoint, TArray<uint8>> SoilCopy = CultivatedTiles;
	TMap<FIntPoint, TArray<uint8>> SeedCopy = SeedTiles;
	TArray<uint8> CompressedData;
	FArchiveSaveCompressedProxy Compressor(CompressedData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 2;
	Compressor << FormatVersion;
	Compressor << SoilCopy;
	Compressor << SeedCopy;
	Compressor.Flush();
	if (Compressor.GetError()) return false;
	OutData = MoveTemp(CompressedData);
	return true;
}

bool AOffeneWeiteSoilField::ImportCultivatedSoil(const TArray<uint8>& InData)
{
	bUnsavedSoil = false;
	CultivatedTiles.Reset();
	SeedTiles.Reset();
	CultivatedMapCells.Reset();
	VisibleSeedCells.Reset();
	if (SoilCells) SoilCells->ClearInstances();
	if (SeedCells) SeedCells->ClearInstances();
	if (InData.IsEmpty()) return true;
	FArchiveLoadCompressedProxy Decompressor(InData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 0;
	Decompressor << FormatVersion;
	if (FormatVersion != 1 && FormatVersion != 2) return false;
	Decompressor << CultivatedTiles;
	if (FormatVersion >= 2) Decompressor << SeedTiles;
	if (Decompressor.GetError())
	{
		CultivatedTiles.Reset();
		SeedTiles.Reset();
		return false;
	}
	auto ValidateTiles = [](const TMap<FIntPoint, TArray<uint8>>& Tiles)
	{
	for (const TPair<FIntPoint, TArray<uint8>>& Pair : Tiles)
			if (Pair.Value.Num() != SoilTileBytes) return false;
		return true;
	};
	if (!ValidateTiles(CultivatedTiles) || !ValidateTiles(SeedTiles))
	{
		CultivatedTiles.Reset();
		SeedTiles.Reset();
		return false;
	}
	bSoilVisualsDirty = true;
	ViewAnchor = FIntPoint(MAX_int32, MAX_int32);
	bHasViewAnchor = false;
	for (const TPair<FIntPoint, TArray<uint8>>& TilePair : CultivatedTiles)
	{
		for (int32 ByteIndex = 0; ByteIndex < SoilTileBytes; ++ByteIndex)
		{
			const uint8 Byte = TilePair.Value[ByteIndex];
			if (Byte == 0) continue;
			for (int32 Bit = 0; Bit < 8; ++Bit)
			{
				if ((Byte & (1u << Bit)) == 0) continue;
				const int32 FineIndex = ByteIndex * 8 + Bit;
				const int32 FineX = TilePair.Key.X * SoilTileCells + FineIndex % SoilTileCells;
				const int32 FineY = TilePair.Key.Y * SoilTileCells + FineIndex / SoilTileCells;
				CultivatedMapCells.Add(FIntPoint(FMath::FloorToInt(static_cast<float>(FineX) / 1000.f), FMath::FloorToInt(static_cast<float>(FineY) / 1000.f)));
			}
		}
	}
	return true;
}

void AOffeneWeiteSoilField::ClearCultivatedSoil()
{
	CultivatedTiles.Reset();
	SeedTiles.Reset();
	CultivatedMapCells.Reset();
	VisibleSeedCells.Reset();
	SoilCells->ClearInstances();
	SeedCells->ClearInstances();
	bSoilVisualsDirty = false;
	bUnsavedSoil = true;
}
