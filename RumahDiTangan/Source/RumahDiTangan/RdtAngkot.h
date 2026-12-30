#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtAngkot.generated.h"

class UAudioComponent;
class UHouseStateSubsystem;
class USpotLightComponent;

/** Angkot Bang Togar di jalan atas. Angkotnya diam di titik nol, jalannya yang bergerak ke belakang. Aturannya di FAngkotSim. */
UCLASS()
class RUMAHDITANGAN_API ARdtAngkot : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtAngkot();
	static ARdtAngkot* Find(const UWorld* World);
	static ARdtAngkot* Build(UWorld* World);

	/** Badan angkotnya di dunia: menanjak, oleng, dan amblas ke sisi yang ditindih. */
	const FTransform& GetRide() const { return Ride; }
	/** Jalannya sendiri, tanpa goyangan. */
	const FTransform& GetRoad() const { return Road; }
	/** Tempat rumahnya diikat di atap, di dunia. */
	FTransform GetSeat() const;
	/** Simpul tali ke sekian, di ruang angkotnya. */
	static FVector GetKnot(int32 Rope);
	static constexpr double Roof = 206.0;
	/** Longsoran di depan, dipakai adegan penutupnya. */
	void Block(double Gap);
	/** Adegan sedang memakainya: melaju secepat ini, atau diam. */
	TOptional<double> Speed;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	FTransform Ride, Road;
	/** Jarak yang sudah ditempuh. Mulai jauh dari nol supaya mundurnya tidak pernah negatif. */
	double Moved = 40000.0, Slope = 0.0, Spin = 0.0, Heave = 0.0, Lurch = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Car;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Snags;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Ropes;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Chocks;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Sack;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Slide;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	/** Tumbuhan tiap ruas jalan, ikut bergerak bersama ruasnya. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Bends;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Lamp;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Engine;
	/** Longsorannya, di jalan. */
	TArray<FVector> Lies;
	/** Ganjal yang sudah menggigit, dan letak asli muatannya di ruang angkot. */
	TArray<FVector> Bites;
	TArray<FTransform> Homes;
	double DustWait = 0.0, Shine = 0.0;
	UStaticMeshComponent* Loose(const TCHAR* Mesh);
	void PutRope(int32 Index, const FVector& From, const FVector& To, double Slack);
};
