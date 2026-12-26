#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HouseKitchen.generated.h"

class AWaterGate;
class UProceduralMeshComponent;
struct FWaterShape;

/** Isi dapur untuk teka-teki air: rak, kaleng biskuit, gagang keran, bak cuci, dan airnya. Juga kardus yang runtuh di pembuka. */
UCLASS()
class RUMAHDITANGAN_API AHouseKitchen : public AActor
{
	GENERATED_BODY()

public:
	AHouseKitchen();

	/** Letak bak cuci relatif terhadap tengah lantai ruangan. */
	static const FVector SinkLocation;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Memperbarui jaring air di satu komponen. Dipakai juga oleh rumah kecil. */
	static void ShowWater(UProceduralMeshComponent& Mesh, const FWaterShape& Shape);

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Furniture;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Slab;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tin;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Handle;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> TapStream;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Water;

	TWeakObjectPtr<AWaterGate> Gate;
	FVector TinRest = FVector::ZeroVector;
	double SlabTime = 0.0;

	void MoveSlab(float DeltaTime);
	void MoveHandle();
};
