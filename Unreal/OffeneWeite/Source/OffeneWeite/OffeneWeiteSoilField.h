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

private:
	void ConvertCell(int32 CellX, int32 CellY);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrassCells;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> SoilCells;

	TArray<int32> GrassInstanceForCell;
	TArray<TPair<FVector, FVector>> PendingCultivationSegments;
	int32 NextCellIndex = 0;
	static constexpr int32 CellsPerSide = 400;
	static constexpr float CellSizeCm = 100.f;
	static constexpr float FieldMinCm = -20000.f;
};
