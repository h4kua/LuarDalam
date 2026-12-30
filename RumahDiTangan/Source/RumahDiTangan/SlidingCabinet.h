#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtSlide.h"
#include "SlidingCabinet.generated.h"

class UBoxComponent;

/** Bufet T1. Aktor diletakkan di tengah lantai ruangan, bufetnya bergerak di dalamnya. */
UCLASS()
class RUMAHDITANGAN_API ASlidingCabinet : public AActor
{
	GENERATED_BODY()

public:
	ASlidingCabinet();

	static const FVector HalfSize;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UBoxComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Dua balok sisa lantai yang patah saat bufet jatuh ke lubang. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Beams;

	const FSlideSim& GetSim() const { return Sim; }

	/** Langsung menutup lubang, untuk memulai dari bagian cerita sesudahnya. */
	void Bridge();
	/** Didorong balik ke dinding dan diam di situ. Lubangnya sudah ditutup papan. */
	void Stow();

	/** Tengah alas bufet, relatif terhadap tengah lantai ruangan. */
	FVector GetBaseLocation() const { return FVector(Sim.X, 0.0, -Sim.Drop); }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	FSlideSim Sim;
	void PushKirana(const FVector& Center) const;
};
