#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OffeneWeiteSoilField.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;

UCLASS()
class OFFENEWEITE_API AOffeneWeiteSoilField : public AActor
{
	GENERATED_BODY()

public:
	AOffeneWeiteSoilField();
	virtual void Tick(float DeltaSeconds) override;

	static void Cultivate(UWorld* World, const FVector& Start, const FVector& End, float Width);
	static AOffeneWeiteSoilField* Find(UWorld* World);
	bool IsCultivatedAtWorldPosition(const FVector& WorldPosition) const;
	bool IsMapCellCultivated(int32 MapCellX, int32 MapCellY) const;
	const TSet<FIntPoint>& GetSeededMapCells() const { return SeededMapCells; }
	bool IsMapCellSeeded(int32 WorldMapCellX, int32 WorldMapCellY) const;
	bool RecordSeedAtWorldPosition(const FVector& WorldPosition, int32 PlantingCropDay);
	void RecordSeedFurrowSegment(const FVector& Start, const FVector& End, float WidthCm);
	bool IsSeededAtWorldPosition(const FVector& WorldPosition) const;
	void SetCropSimulationDay(int32 CropDay);
	void AdjustCropGrowthSteps(int32 Direction);
	bool ExportCultivatedSoil(TArray<uint8>& OutData) const;
	bool ImportCultivatedSoil(const TArray<uint8>& InData, int32 ImportCropDay = 0, int32 ImportCalendarSerialDay = 0);
	void ClearCultivatedSoil();
	bool HasUnsavedSoil() const { return bUnsavedSoil; }
	void MarkSoilSaved() { bUnsavedSoil = false; }

private:
	struct FSoilRun
	{
		int32 Start = 0;
		int32 End = 0;
		int32 FirstRow = 0;
		int32 EndRow = 0;
	};
	bool SetRasterCell(TMap<FIntPoint, TArray<uint8>>& Tiles, int32 FineX, int32 FineY);
	void StampRasterSegment(TMap<FIntPoint, TArray<uint8>>& Tiles, const FVector& Start, const FVector& End, float WidthCm);
	void AddVisibleSoilCell(int32 FineX, int32 FineY);
	void AddVisibleSeedCell(int32 FineX, int32 FineY);
	void RefreshVisibleGround(const FVector& Center);
	void AddSoilRuns(const FVector& Center);
	void AddTileInstances(const TMap<FIntPoint, TArray<uint8>>& Tiles, const FVector& Center, UInstancedStaticMeshComponent* Component, TSet<FIntPoint>& VisibleCells, float ZOffset, float MeshScale);
	void AddCropInstances(const FVector& Center);
	void UpdateVisibleCell(const FVector& WorldPosition);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SoilCells;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SeedCells;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CornStalks;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CornLeaves;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CornCobs;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CornTassels;

	TMap<FIntPoint, TArray<uint8>> CultivatedTiles;
	TMap<FIntPoint, TArray<uint8>> SeedTiles;
	TMap<FIntPoint, int32> SeedPlantingDays;
	TSet<FIntPoint> CultivatedMapCells;
	TSet<FIntPoint> SeededMapCells;
	TSet<FIntPoint> VisibleSeedCells;
	bool bSoilVisualsDirty = true;
	FVector ViewCenter = FVector::ZeroVector;
	FIntPoint ViewAnchor = FIntPoint(MAX_int32, MAX_int32);
	float VisualRefreshSeconds = 0.f;
	bool bHasViewAnchor = false;
	bool bUnsavedSoil = false;
	int32 CurrentCropDay = 0;
	static constexpr int32 SoilTileCells = 400;
	static constexpr int32 SoilTileBytes = SoilTileCells * SoilTileCells / 8;
	static constexpr float SoilRasterCellCm = 2.5f;
	static constexpr float ViewRadiusCm = 9700.f;
	static constexpr float ViewAnchorSpacingCm = 1000.f;
};
