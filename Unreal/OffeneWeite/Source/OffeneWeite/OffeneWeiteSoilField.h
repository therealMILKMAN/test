#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Containers/Set.h"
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
	bool IsMapCellCultivated(int32 WorldMapCellX, int32 WorldMapCellY) const;
	bool ExportCultivatedSoil(TArray<uint8>& OutData) const;
	bool ImportCultivatedSoil(const TArray<uint8>& InData);
	void ClearCultivatedSoil();
	bool HasUnsavedSoil() const { return bUnsavedSoil; }
	void MarkSoilSaved() { bUnsavedSoil = false; }

private:
	void RecenterAround(const FVector& WorldLocation);
	void ConvertFineCell(int32 WorldCellX, int32 WorldCellY);
	void ConvertDisplayCell(int32 WorldCellX, int32 WorldCellY);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrassCells;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SoilCells;

	TArray<int32> GrassInstanceForCell;
	TArray<TPair<FVector, FVector>> PendingCultivationSegments;
	TMap<FIntPoint, TArray<uint8>> CultivatedTiles;
	TSet<FIntPoint> CultivatedDisplayCells;
	TSet<FIntPoint> CultivatedMapCells;
	int32 NextCellIndex = 0;
	bool bUnsavedSoil = false;
	static constexpr int32 CellsPerSide = 400;
	static constexpr int32 SoilTileCells = 400;
	static constexpr int32 SoilTileBytes = SoilTileCells * SoilTileCells / 8;
	static constexpr float SoilRasterCellCm = 2.5f;
	static constexpr float DisplayCellCm = 50.f;
	static constexpr float MapCellCm = 2500.f;
	int32 GridMinCellX = -CellsPerSide / 2;
	int32 GridMinCellY = -CellsPerSide / 2;
};
