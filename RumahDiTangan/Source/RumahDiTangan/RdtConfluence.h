#pragma once

#include "CoreMinimal.h"
#include "RdtConfluenceRules.h"
#include "RdtPlace.h"
#include "RdtRiver.h"
#include "RdtConfluence.generated.h"

class UAudioComponent;
class UBoxComponent;
class UHouseStateSubsystem;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Tempuran, tempat dua sungai bertemu di bawah tebing: akar beringin, kolam teratai, roda air Kakek, dan jembatan timbang. Aturannya di FConfluenceSim, sosok dan pemandangannya di sini. */
UCLASS()
class RUMAHDITANGAN_API ARdtConfluence : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtConfluence();

	static ARdtConfluence* Find(const UWorld* World);
	static ARdtConfluence* Build(UWorld* World);
	/** Titik dari RdtConfluence di dunia. */
	static FVector At(const FVector& Spot);
	/** Lensa loteng dilihat dari luar, terhadap titik nol tempat ini. */
	static FVector GetEye(const UHouseStateSubsystem& House);
	/** Tempat rumahnya duduk di dudukan pertama atau di samping roda. */
	static FTransform GetSeat(bool bWheel);
	/** Tempat kerannya di loteng, dan tempat Kirana berdiri memutarnya. Terhadap AtticOrigin. */
	static const FVector Valve;
	static const FVector ValveStand;
	/** Galah Damar selama di batang hanyut. Kosong berarti tidak dipegang. */
	TOptional<FTransform> Pole;
	/** Ikan mas yang mengembalikan Damar ke tepi. */
	FFishSim Fish;
	/** 0 gelap, 1 menyala: lampu-lampu bengkel sesudah rodanya berputar lagi. */
	double Lit = 0.0;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void Dress();
	void Shine(float DeltaTime);
	void MoveWater(float DeltaTime);
	void MoveCrow(float DeltaTime);
	void MoveBuds(float DeltaTime);
	void MoveWheel(float DeltaTime);
	void MoveLife(float DeltaTime);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Blades;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Nailed;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Shut;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Open;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Pads;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Edges;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Streams;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Glints;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Flies;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Bats;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Wings;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lamps;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Log;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Whirl;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Gaff;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Rod;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crow;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cart;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Turner;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bridge;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bucket;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Fill;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tap;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Rope;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FishBody;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FishTail;
	/** Peronda di seberang sungai dengan senternya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Guard;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> GuardLamp;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pool;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Glare;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Lamp;
	/** Cahaya jendela rumah selama dijunjung, dan pantulannya di punggung Damar. */
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Window;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Back;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RiverSound;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PourSound;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WheelSound;

	double Time = 0.0, Shown = 0.0, Flap = 0.0, CrowYaw = 0.0, Knock = 0.0, Drip = 0.0;
	FVector SpotNow = FVector::ZeroVector, SpotUp = FVector::UpVector, LastCrow = FVector::ZeroVector;
	double Bloom[FConfluenceSim::Buds] = {}, FlyShy[24] = {};
};
