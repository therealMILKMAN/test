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

private:
	void RecenterAround(const FVector& WorldLocation);
	void ConvertCell(int32 WorldCellX, int32 WorldCellY);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrassCells;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SoilCells;

	TArray<int32> GrassInstanceForCell;
	TArray<TPair<FVector, FVector>> PendingCultivationSegments;
	TSet<FIntPoint> CultivatedWorldCells;
	TSet<FIntPoint> VisibleSoilCells;
	int32 NextCellIndex = 0;
	static constexpr int32 CellsPerSide = 400;
	static constexpr float CellSizeCm = 100.f;
	int32 GridMinCellX = -CellsPerSide / 2;
	int32 GridMinCellY = -CellsPerSide / 2;
};
