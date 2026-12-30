#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtPipe.generated.h"

class UAudioComponent;

/** Gorong-gorong kampung di dunia Luar, dan lorong rumah yang ikut berguling di dunia Dalam. Aturannya di FPipeSim. */
UCLASS()
class RUMAHDITANGAN_API ARdtPipe : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtPipe();
	static ARdtPipe* Find(const UWorld* World);
	static ARdtPipe* Build(UWorld* World);

	/** Dari cm pipa dan cm lorong ke dunia. */
	static FVector At(const FVector& Here);
	static FVector Room(const FVector& Here);
	/** Lumpur tempat Damar berjongkok. */
	static constexpr double Mud = -42.0;
	/** Tengah rumahnya di dunia, dan putarannya. */
	const FTransform& GetHouse() const { return Middle; }
	/** Ujung belakang rumahnya, tempat telapak Damar. */
	FVector GetHold(int32 Side) const;
	/** Tengah jendela di sisi ini, dan arah ke dalam ruangannya. */
	FVector GetPane(int32 Side, FVector& Inward) const;
	/** Simpul akar yang sedang bisa ditarik. */
	FVector GetKnot() const;
	/** Adegan: sumbatnya sudah lepas, dan rumahnya hanyut sejauh ini. */
	TOptional<double> Drift;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	FTransform Middle;
	double Sunk = 0.0, Heave = 0.0, LastLoosen = 0.0, Lopsided = 0.0, Shake = 0.0, SprayWait = 0.0, DripWait = 0.0, Lift = 0.0, KnotIn = 0.0;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Gates;
	TArray<double> Falls;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Stubs;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plug;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hall;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bar;
	/** Palang yang sama di jendela rumah kecilnya, dilihat dari luar. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> BarOut;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Knot;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pool;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Junk;
	/** Barang lepas di lorong: tempat, laju, dan jari-jarinya. */
	TArray<FVector> JunkAt;
	TArray<double> JunkSpeed;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Window;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Bulbs;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Rush;
	/** Satu ruas pipa beserta isinya. Yang jauh disembunyikan. */
	struct FReach { double X; TArray<TWeakObjectPtr<USceneComponent>> Parts; bool bShown = true; };
	TArray<FReach> Reaches;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Streams;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Snags;
	/** Ombak yang mengejar dari belakang. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Surge;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Door;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Ahead;
	double Flow = 0.0, PlugAway = 0.0, Swallow = 0.0, CaughtAge = 0.0, FoamWait = 0.0, DoorTurn = 0.0;
	void ShowChase(double Dt);
	double Swing = 0.0, SwingSpeed = 0.0, LastAngle = 0.0;
	void ShowPipe(double Dt);
	void ShowHall(double Dt);
};
