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

namespace
{
int32 SoilGregorianSerialDay(int32 Year, int32 Month, int32 Day)
{
	const int64 PreviousYear = Year - 1;
	int64 Serial = PreviousYear * 365 + PreviousYear / 4 - PreviousYear / 100 + PreviousYear / 400;
	static constexpr int32 DaysBeforeMonth[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
	Serial += DaysBeforeMonth[FMath::Clamp(Month - 1, 0, 11)];
	const bool bLeapYear = (Year % 4 == 0 && Year % 100 != 0) || Year % 400 == 0;
	if (bLeapYear && Month > 2) ++Serial;
	return static_cast<int32>(Serial + Day - 1);
}

int32 SimulatedCropStepsThroughDate(int32 CalendarSerialDay)
{
	if (CalendarSerialDay < 0) return 0;
	int32 LowYear = 1;
	int32 HighYear = CalendarSerialDay / 365 + 2;
	while (LowYear < HighYear)
	{
		const int32 MidYear = LowYear + (HighYear - LowYear + 1) / 2;
		if (SoilGregorianSerialDay(MidYear, 1, 1) <= CalendarSerialDay) LowYear = MidYear;
		else HighYear = MidYear - 1;
	}
	const int32 Year = LowYear;
	int32 DayOfYear = CalendarSerialDay - SoilGregorianSerialDay(Year, 1, 1);
	static constexpr int32 MonthLengths[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	const bool bLeapYear = (Year % 4 == 0 && Year % 100 != 0) || Year % 400 == 0;
	int32 Month = 1;
	for (; Month < 12; ++Month)
	{
		const int32 DaysInMonth = MonthLengths[Month - 1] + (bLeapYear && Month == 2 ? 1 : 0);
		if (DayOfYear < DaysInMonth) break;
		DayOfYear -= DaysInMonth;
	}
	const int32 Day = DayOfYear + 1;
	const int64 CompletedMonths = static_cast<int64>(Year - 1) * 12 + Month - 1;
	const int64 Steps = CompletedMonths * 3 + 1 + (Day >= 10 ? 1 : 0) + (Day >= 20 ? 1 : 0);
	return static_cast<int32>(FMath::Min<int64>(Steps, MAX_int32));
}

int32 SimulatedCropAgeBetweenDates(int32 PlantingSerialDay, int32 CurrentSerialDay)
{
	return FMath::Max(0, SimulatedCropStepsThroughDate(CurrentSerialDay) - SimulatedCropStepsThroughDate(PlantingSerialDay));
}
}

AOffeneWeiteSoilField::AOffeneWeiteSoilField()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SeedMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CropCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SoilCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FineCultivatedSoil"));
	SoilCells->SetupAttachment(Root);
	SeedCells = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FineSeedKernels"));
	SeedCells->SetupAttachment(Root);
	CornStalks = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GrowingCornStalks"));
	CornStalks->SetupAttachment(Root);
	CornLeaves = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GrowingCornLeaves"));
	CornLeaves->SetupAttachment(Root);
	CornCobs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GrowingCornCobs"));
	CornCobs->SetupAttachment(Root);
	CornTassels = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GrowingCornTassels"));
	CornTassels->SetupAttachment(Root);
	if (PlaneMesh.Succeeded()) SoilCells->SetStaticMesh(PlaneMesh.Object);
	if (SeedMesh.Succeeded()) SeedCells->SetStaticMesh(SeedMesh.Object);
	if (CropCube.Succeeded())
	{
		CornStalks->SetStaticMesh(CropCube.Object);
		CornLeaves->SetStaticMesh(CropCube.Object);
		CornCobs->SetStaticMesh(CropCube.Object);
		CornTassels->SetStaticMesh(CropCube.Object);
	}
	for (UInstancedStaticMeshComponent* Component : {SoilCells.Get(), SeedCells.Get(), CornStalks.Get(), CornLeaves.Get(), CornCobs.Get(), CornTassels.Get()})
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
		const auto SetCropMaterial = [BaseMaterial](UInstancedStaticMeshComponent* Component, FLinearColor Color)
		{
			if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Component))
			{
				Material->SetVectorParameterValue(TEXT("Color"), Color);
				Component->SetMaterial(0, Material);
			}
		};
		SetCropMaterial(CornStalks, FLinearColor(.035f, .42f, .12f, 1.f));
		SetCropMaterial(CornLeaves, FLinearColor(.18f, .68f, .045f, 1.f));
		SetCropMaterial(CornCobs, FLinearColor(.92f, .68f, .08f, 1.f));
		SetCropMaterial(CornTassels, FLinearColor(1.f, .84f, .035f, 1.f));
	}
}

void AOffeneWeiteSoilField::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	VisualRefreshSeconds += DeltaSeconds;
	if (VisualRefreshSeconds < .1f) return;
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
				if (Component == SeedCells.Get())
				{
					const int32* PlantDay = SeedPlantingDays.Find(FIntPoint(FineX, FineY));
					if (PlantDay && CurrentCropDay - *PlantDay < 1) continue;
				}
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
	CornStalks->ClearInstances();
	CornLeaves->ClearInstances();
	CornCobs->ClearInstances();
	CornTassels->ClearInstances();
	VisibleSeedCells.Reset();
	AddSoilRuns(Center);
	AddTileInstances(SeedTiles, Center, SeedCells, VisibleSeedCells, -7.0f, .01f);
	AddCropInstances(Center);
	bSoilVisualsDirty = false;
}

void AOffeneWeiteSoilField::AddCropInstances(const FVector& Center)
{
	constexpr int32 MaxInstancesPerBatch = 8192;
	TArray<FTransform> StalkBatch, LeafBatch, CobBatch, TasselBatch;
	auto Flush = [MaxInstancesPerBatch](UInstancedStaticMeshComponent* Component, TArray<FTransform>& Batch)
	{
		if (Batch.Num() >= MaxInstancesPerBatch)
		{
			Component->AddInstances(Batch, true, false, false);
			Batch.Reset();
		}
	};
	const float RadiusSquared = ViewRadiusCm * ViewRadiusCm;
	for (const TPair<FIntPoint, int32>& Plant : SeedPlantingDays)
	{
		const int32 AgeDays = FMath::Clamp(CurrentCropDay - Plant.Value, 0, 15);
		if (AgeDays == 0) continue;
		const float WorldX = (Plant.Key.X + .5f) * SoilRasterCellCm;
		const float WorldY = (Plant.Key.Y + .5f) * SoilRasterCellCm;
		const float DeltaX = WorldX - Center.X;
		const float DeltaY = WorldY - Center.Y;
		if (DeltaX * DeltaX + DeltaY * DeltaY > RadiusSquared) continue;

		const float HeightCm = AgeDays * 15.f;
		const float WidthCm = AgeDays * .33f;
		constexpr float GroundZ = -7.45f;
		StalkBatch.Emplace(FRotator::ZeroRotator, FVector(WorldX, WorldY, GroundZ + HeightCm * .5f),
			FVector(WidthCm / 100.f, WidthCm / 100.f, HeightCm / 100.f));

		if (AgeDays >= 5)
		{
			uint32 LeafSeed = HashCombine(GetTypeHash(Plant.Key.X), GetTypeHash(Plant.Key.Y));
			LeafSeed = HashCombine(LeafSeed, 0xC04A11u);
			const int32 LeafCount = 2 + static_cast<int32>(LeafSeed % 3u);
			FRandomStream LeafRandom(static_cast<int32>(LeafSeed));
			const float LeafBaseYaw = LeafRandom.FRandRange(0.f, 360.f);
			for (int32 LeafIndex = 0; LeafIndex < LeafCount; ++LeafIndex)
			{
				const float LeafYaw = LeafIndex == 0
					? LeafBaseYaw
					: LeafIndex == 1
						? LeafBaseYaw + 180.f
						: LeafRandom.FRandRange(0.f, 360.f);
				const float LeafHeight = FMath::Clamp(.34f + LeafIndex * .11f, .34f, .70f);
				const FVector LeafDirection = FRotator(0.f, LeafYaw, 0.f).RotateVector(FVector(1.f, 0.f, 0.f));
				const FVector LeafLocation(WorldX + LeafDirection.X * 13.f, WorldY + LeafDirection.Y * 13.f, GroundZ + HeightCm * LeafHeight);
				LeafBatch.Emplace(FRotator(0.f, LeafYaw, LeafRandom.FRandRange(-8.f, 8.f)), LeafLocation, FVector(.32f, .08f, .018f));
			}
		}
		if (AgeDays >= 10)
		{
			const float EarYaw = (Plant.Key.Y & 1) ? 90.f : -90.f;
			const FVector EarDirection = FRotator(0.f, EarYaw, 0.f).RotateVector(FVector(1.f, 0.f, 0.f));
			CobBatch.Emplace(FRotator(0.f, EarYaw, 0.f), FVector(WorldX + EarDirection.X * 5.f, WorldY + EarDirection.Y * 5.f, GroundZ + HeightCm * .50f), FVector(.14f, .045f, .045f));
			TasselBatch.Emplace(FRotator::ZeroRotator, FVector(WorldX, WorldY, GroundZ + HeightCm + 5.f), FVector(.05f, .05f, .10f));
		}
		Flush(CornStalks, StalkBatch);
		Flush(CornLeaves, LeafBatch);
		Flush(CornCobs, CobBatch);
		Flush(CornTassels, TasselBatch);
	}
	if (!StalkBatch.IsEmpty()) CornStalks->AddInstances(StalkBatch, true, false, false);
	if (!LeafBatch.IsEmpty()) CornLeaves->AddInstances(LeafBatch, true, false, false);
	if (!CobBatch.IsEmpty()) CornCobs->AddInstances(CobBatch, true, false, false);
	if (!TasselBatch.IsEmpty()) CornTassels->AddInstances(TasselBatch, true, false, false);
}

void AOffeneWeiteSoilField::AddSoilRuns(const FVector& Center)
{
	constexpr int32 RunsPerBatch = 8192;
	TArray<FTransform> Batch;
	Batch.Reserve(RunsPerBatch);
	TMap<FIntPoint, FSoilRun> ActiveRuns;
	auto FlushBatch = [&]()
	{
		if (!Batch.IsEmpty())
		{
			SoilCells->AddInstances(Batch, true, false, false);
			Batch.Reset();
		}
	};
	auto EmitRectangle = [&Batch, &FlushBatch](const FSoilRun& Run)
	{
		const float WidthCm = (Run.End - Run.Start) * SoilRasterCellCm;
		const float LengthCm = (Run.EndRow - Run.FirstRow) * SoilRasterCellCm;
		const float CenterX = (Run.Start + Run.End) * .5f * SoilRasterCellCm;
		const float CenterY = (Run.FirstRow + Run.EndRow) * .5f * SoilRasterCellCm;
		Batch.Emplace(FRotator::ZeroRotator, FVector(CenterX, CenterY, -7.6f), FVector((WidthCm + 1.f) / 100.f, (LengthCm + 1.f) / 100.f, 1.f));
		if (Batch.Num() >= RunsPerBatch) FlushBatch();
	};
	const int32 MinFineY = FMath::FloorToInt((Center.Y - ViewRadiusCm) / SoilRasterCellCm);
	const int32 MaxFineY = FMath::CeilToInt((Center.Y + ViewRadiusCm) / SoilRasterCellCm);
	const float TileSizeCm = SoilTileCells * SoilRasterCellCm;
	TSet<int32> CandidateTileRows;
	for (const TPair<FIntPoint, TArray<uint8>>& TilePair : CultivatedTiles)
	{
		if (TilePair.Value.Num() != SoilTileBytes) continue;
		const float TileMinX = TilePair.Key.X * TileSizeCm;
		const float TileMinY = TilePair.Key.Y * TileSizeCm;
		const float ClosestX = FMath::Clamp(Center.X, TileMinX, TileMinX + TileSizeCm);
		const float ClosestY = FMath::Clamp(Center.Y, TileMinY, TileMinY + TileSizeCm);
		const float DeltaX = ClosestX - Center.X;
		const float DeltaY = ClosestY - Center.Y;
		if (DeltaX * DeltaX + DeltaY * DeltaY > ViewRadiusCm * ViewRadiusCm) continue;
		CandidateTileRows.Add(TilePair.Key.Y);
	}
	TArray<int32> FineRows;
	FineRows.Reserve(CandidateTileRows.Num() * SoilTileCells);
	for (int32 TileY : CandidateTileRows)
	{
		const int32 FirstFineY = FMath::Max(MinFineY, TileY * SoilTileCells);
		const int32 LastFineY = FMath::Min(MaxFineY, (TileY + 1) * SoilTileCells - 1);
		for (int32 FineY = FirstFineY; FineY <= LastFineY; ++FineY) FineRows.Add(FineY);
	}
	FineRows.Sort();
	for (int32 FineY : FineRows)
	{
		const float WorldY = (FineY + .5f) * SoilRasterCellCm;
		const float DeltaY = WorldY - Center.Y;
		const float RemainingRadiusSquared = ViewRadiusCm * ViewRadiusCm - DeltaY * DeltaY;
		TMap<FIntPoint, FSoilRun> RowRuns;
		if (RemainingRadiusSquared > 0.f)
		{
			const float HalfWidth = FMath::Sqrt(RemainingRadiusSquared);
			const int32 MinFineX = FMath::FloorToInt((Center.X - HalfWidth) / SoilRasterCellCm);
			const int32 MaxFineX = FMath::CeilToInt((Center.X + HalfWidth) / SoilRasterCellCm);
			const int32 MinTileX = FMath::FloorToInt(static_cast<float>(MinFineX) / SoilTileCells);
			const int32 MaxTileX = FMath::FloorToInt(static_cast<float>(MaxFineX) / SoilTileCells);
			const int32 TileY = FMath::FloorToInt(static_cast<float>(FineY) / SoilTileCells);
			const int32 LocalY = FineY - TileY * SoilTileCells;
			int32 RunStart = INDEX_NONE;
			int32 RunEnd = INDEX_NONE;
			auto FinishRun = [&]()
			{
				if (RunStart == INDEX_NONE) return;
				const FIntPoint Key(RunStart, RunEnd);
				FSoilRun Run;
				const bool bHadActiveRun = ActiveRuns.RemoveAndCopyValue(Key, Run);
				if (!bHadActiveRun)
				{
					Run = FSoilRun{ RunStart, RunEnd, FineY, FineY };
				}
				else if (Run.EndRow != FineY)
				{
					EmitRectangle(Run);
					Run = FSoilRun{ RunStart, RunEnd, FineY, FineY };
				}
				Run.EndRow = FineY + 1;
				RowRuns.Add(Key, Run);
				RunStart = INDEX_NONE;
				RunEnd = INDEX_NONE;
			};
			for (int32 TileX = MinTileX; TileX <= MaxTileX; ++TileX)
			{
				const TArray<uint8>* Tile = CultivatedTiles.Find(FIntPoint(TileX, TileY));
				const int32 TileFineMinX = TileX * SoilTileCells;
				const int32 LocalMinX = FMath::Max(0, MinFineX - TileFineMinX);
				const int32 LocalMaxX = FMath::Min(SoilTileCells - 1, MaxFineX - TileFineMinX);
				if (!Tile || Tile->Num() != SoilTileBytes)
				{
					FinishRun();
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
						FinishRun();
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
						else FinishRun();
					}
				}
			}
			FinishRun();
		}
		for (const TPair<FIntPoint, FSoilRun>& ActiveRun : ActiveRuns)
			if (!RowRuns.Contains(ActiveRun.Key)) EmitRectangle(ActiveRun.Value);
		ActiveRuns = MoveTemp(RowRuns);
	}
	for (const TPair<FIntPoint, FSoilRun>& ActiveRun : ActiveRuns) EmitRectangle(ActiveRun.Value);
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

void AOffeneWeiteSoilField::StampRasterSegment(TMap<FIntPoint, TArray<uint8>>& Tiles, const FVector& Start, const FVector& End, float WidthCm)
{
	const FVector2D Start2D(Start.X, Start.Y);
	const FVector2D Travel(End.X - Start.X, End.Y - Start.Y);
	const float LengthSquared = Travel.SizeSquared();
	const float RasterRadius = WidthCm * .5f + SoilRasterCellCm * .70710678f;
	const int32 MinFineX = FMath::FloorToInt((FMath::Min(Start.X, End.X) - RasterRadius) / SoilRasterCellCm);
	const int32 MaxFineX = FMath::CeilToInt((FMath::Max(Start.X, End.X) + RasterRadius) / SoilRasterCellCm);
	const int32 MinFineY = FMath::FloorToInt((FMath::Min(Start.Y, End.Y) - RasterRadius) / SoilRasterCellCm);
	const int32 MaxFineY = FMath::CeilToInt((FMath::Max(Start.Y, End.Y) + RasterRadius) / SoilRasterCellCm);
	const float RadiusSquared = RasterRadius * RasterRadius;
	for (int32 FineY = MinFineY; FineY <= MaxFineY; ++FineY)
	{
		const float WorldY = (FineY + .5f) * SoilRasterCellCm;
		for (int32 FineX = MinFineX; FineX <= MaxFineX; ++FineX)
		{
			const FVector2D Sample((FineX + .5f) * SoilRasterCellCm, WorldY);
			const FVector2D FromStart = Sample - Start2D;
			const float Along = LengthSquared > KINDA_SMALL_NUMBER
				? FMath::Clamp(FVector2D::DotProduct(FromStart, Travel) / LengthSquared, 0.f, 1.f)
				: 0.f;
			if ((Sample - (Start2D + Travel * Along)).SizeSquared() > RadiusSquared) continue;
			if (SetRasterCell(Tiles, FineX, FineY) && &Tiles == &CultivatedTiles)
				AddVisibleSoilCell(FineX, FineY);
		}
	}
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

bool AOffeneWeiteSoilField::IsMapCellSeeded(int32 WorldMapCellX, int32 WorldMapCellY) const
{
	return SeededMapCells.Contains(FIntPoint(WorldMapCellX, WorldMapCellY));
}

bool AOffeneWeiteSoilField::RecordSeedAtWorldPosition(const FVector& WorldPosition, int32 PlantingCropDay)
{
	const int32 FineX = FMath::FloorToInt(WorldPosition.X / SoilRasterCellCm);
	const int32 FineY = FMath::FloorToInt(WorldPosition.Y / SoilRasterCellCm);
	if (!SetRasterCell(SeedTiles, FineX, FineY)) return false;
	SeedPlantingDays.Add(FIntPoint(FineX, FineY), PlantingCropDay);
	SeededMapCells.Add(FIntPoint(FMath::FloorToInt(WorldPosition.X / 100.f), FMath::FloorToInt(WorldPosition.Y / 100.f)));
	AddVisibleSeedCell(FineX, FineY);
	return true;
}

void AOffeneWeiteSoilField::SetCropSimulationDay(int32 CropDay)
{
	if (CurrentCropDay == CropDay) return;
	CurrentCropDay = CropDay;
	bSoilVisualsDirty = true;
}

void AOffeneWeiteSoilField::AdjustCropGrowthSteps(int32 Direction)
{
	if (Direction == 0) return;
	const int32 Step = FMath::Sign(Direction);
	for (TPair<FIntPoint, int32>& Plant : SeedPlantingDays)
	{
		const int32 AgeDays = FMath::Clamp(CurrentCropDay - Plant.Value, 0, 15);
		if (Step > 0 && AgeDays < 15) --Plant.Value;
		else if (Step < 0 && AgeDays > 0) ++Plant.Value;
	}
	bSoilVisualsDirty = true;
}

void AOffeneWeiteSoilField::RecordSeedFurrowSegment(const FVector& Start, const FVector& End, float WidthCm)
{
	StampRasterSegment(CultivatedTiles, Start, End, WidthCm);
}

void AOffeneWeiteSoilField::Cultivate(UWorld* World, const FVector& Start, const FVector& End, float Width)
{
	AOffeneWeiteSoilField* Field = Find(World);
	if (!Field) return;
	Field->StampRasterSegment(Field->CultivatedTiles, Start, End, Width);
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
	if (CultivatedTiles.IsEmpty() && SeedTiles.IsEmpty() && SeedPlantingDays.IsEmpty()) return true;
	TMap<FIntPoint, TArray<uint8>> SoilCopy = CultivatedTiles;
	TMap<FIntPoint, TArray<uint8>> SeedCopy = SeedTiles;
	TMap<FIntPoint, int32> PlantingDaysCopy = SeedPlantingDays;
	TArray<FIntPoint> SeededMapCellsCopy = SeededMapCells.Array();
	TArray<uint8> CompressedData;
	FArchiveSaveCompressedProxy Compressor(CompressedData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 7;
	Compressor << FormatVersion;
	Compressor << SoilCopy;
	Compressor << SeedCopy;
	Compressor << PlantingDaysCopy;
	Compressor << SeededMapCellsCopy;
	Compressor.Flush();
	if (Compressor.GetError()) return false;
	OutData = MoveTemp(CompressedData);
	return true;
}

bool AOffeneWeiteSoilField::ImportCultivatedSoil(const TArray<uint8>& InData, int32 ImportCropDay, int32 ImportCalendarSerialDay)
{
	bUnsavedSoil = false;
	CurrentCropDay = ImportCropDay;
	CultivatedTiles.Reset();
	SeedTiles.Reset();
	SeedPlantingDays.Reset();
	CultivatedMapCells.Reset();
	SeededMapCells.Reset();
	VisibleSeedCells.Reset();
	if (SoilCells) SoilCells->ClearInstances();
	if (SeedCells) SeedCells->ClearInstances();
	if (CornStalks) CornStalks->ClearInstances();
	if (CornLeaves) CornLeaves->ClearInstances();
	if (CornCobs) CornCobs->ClearInstances();
	if (CornTassels) CornTassels->ClearInstances();
	if (InData.IsEmpty()) return true;
	FArchiveLoadCompressedProxy Decompressor(InData, NAME_Zlib, COMPRESS_BiasMemory);
	int32 FormatVersion = 0;
	Decompressor << FormatVersion;
	if (FormatVersion < 1 || FormatVersion > 7) return false;
	Decompressor << CultivatedTiles;
	if (FormatVersion >= 2) Decompressor << SeedTiles;
	if (FormatVersion >= 3) Decompressor << SeedPlantingDays;
	TArray<FIntPoint> ImportedSeededMapCells;
	if (FormatVersion >= 5) Decompressor << ImportedSeededMapCells;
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
	if (FormatVersion < 3)
	{
		for (const TPair<FIntPoint, TArray<uint8>>& TilePair : SeedTiles)
		{
			for (int32 ByteIndex = 0; ByteIndex < TilePair.Value.Num(); ++ByteIndex)
			{
				const uint8 Byte = TilePair.Value[ByteIndex];
				for (int32 Bit = 0; Bit < 8; ++Bit)
				{
					if ((Byte & (1u << Bit)) == 0) continue;
					const int32 FineIndex = ByteIndex * 8 + Bit;
					const int32 FineX = TilePair.Key.X * SoilTileCells + FineIndex % SoilTileCells;
					const int32 FineY = TilePair.Key.Y * SoilTileCells + FineIndex / SoilTileCells;
					SeedPlantingDays.Add(FIntPoint(FineX, FineY), CurrentCropDay);
				}
			}
		}
	}
	else if (FormatVersion == 3 || FormatVersion == 4)
	{
		for (TPair<FIntPoint, int32>& Plant : SeedPlantingDays)
		{
			const int32 ElapsedDays = Plant.Value > 10000
				? SimulatedCropAgeBetweenDates(Plant.Value, ImportCalendarSerialDay)
				: ImportCropDay - Plant.Value;
			const int32 CalendarAge = FMath::Clamp(ElapsedDays, 0, 15);
			Plant.Value = FMath::Max(0, ImportCropDay - CalendarAge);
		}
	}
	else if (FormatVersion == 5)
	{
		for (TPair<FIntPoint, int32>& Plant : SeedPlantingDays)
		{
			const int32 CropAge = FMath::Clamp(ImportCropDay - Plant.Value, 0, 15);
			Plant.Value = FMath::Max(0, ImportCropDay - CropAge);
		}
	}
	else if (FormatVersion == 6)
	{
		for (TPair<FIntPoint, int32>& Plant : SeedPlantingDays)
		{
			const int32 CropAge = FMath::Clamp(SimulatedCropAgeBetweenDates(Plant.Value, ImportCalendarSerialDay), 0, 15);
			Plant.Value = FMath::Max(0, ImportCropDay - CropAge);
		}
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
	if (FormatVersion >= 5)
	{
		SeededMapCells.Reserve(ImportedSeededMapCells.Num());
		for (const FIntPoint& Cell : ImportedSeededMapCells) SeededMapCells.Add(Cell);
	}
	else
	{
		for (const TPair<FIntPoint, TArray<uint8>>& TilePair : SeedTiles)
		{
			for (int32 ByteIndex = 0; ByteIndex < TilePair.Value.Num(); ++ByteIndex)
			{
				const uint8 Byte = TilePair.Value[ByteIndex];
				if (Byte == 0) continue;
				for (int32 Bit = 0; Bit < 8; ++Bit)
				{
					if ((Byte & (1u << Bit)) == 0) continue;
					const int32 FineIndex = ByteIndex * 8 + Bit;
					const int32 FineX = TilePair.Key.X * SoilTileCells + FineIndex % SoilTileCells;
					const int32 FineY = TilePair.Key.Y * SoilTileCells + FineIndex / SoilTileCells;
					SeededMapCells.Add(FIntPoint(FMath::FloorToInt((FineX + .5f) * SoilRasterCellCm / 100.f), FMath::FloorToInt((FineY + .5f) * SoilRasterCellCm / 100.f)));
				}
			}
		}
	}
	bool bPlantingDataValid = true;
	for (const TPair<FIntPoint, int32>& PlantedSeed : SeedPlantingDays)
	{
		const FVector Position((PlantedSeed.Key.X + .5f) * SoilRasterCellCm, (PlantedSeed.Key.Y + .5f) * SoilRasterCellCm, 0.f);
		if (!IsSeededAtWorldPosition(Position))
		{
			bPlantingDataValid = false;
			break;
		}
	}
	if (!bPlantingDataValid) { SeedPlantingDays.Reset(); return false; }
	return true;
}

void AOffeneWeiteSoilField::ClearCultivatedSoil()
{
	CultivatedTiles.Reset();
	SeedTiles.Reset();
	SeedPlantingDays.Reset();
	CultivatedMapCells.Reset();
	SeededMapCells.Reset();
	VisibleSeedCells.Reset();
	SoilCells->ClearInstances();
	SeedCells->ClearInstances();
	CornStalks->ClearInstances();
	CornLeaves->ClearInstances();
	CornCobs->ClearInstances();
	CornTassels->ClearInstances();
	bSoilVisualsDirty = false;
	bUnsavedSoil = true;
}
