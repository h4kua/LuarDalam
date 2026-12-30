#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtSpringRules.h"
#include "RdtSpring.generated.h"

class UAudioComponent;
class UHouseStateSubsystem;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Bagian Mata Air Kakek: semua yang bergerak di dalam gua, dan dua lubangnya di halaman.
 * Aturannya di FSpringSim, sosoknya di sini.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtSpring : public AActor
{
	GENERATED_BODY()

public:
	ARdtSpring();

	static ARdtSpring* Find(const UWorld* World);

	/** Tombol yang baru ditekan pemain. Dibaca sekali oleh aturannya. */
	void PressPin() { bPin = true; }
	void PressPull() { bPull = true; }
	void PressTurn() { bTurn = true; }
	void PressCord() { bFlash = true; CordAge = 0.0; }
	double CordAge = 100.0;

	/** Rakit di dunia: tengah geladaknya. */
	FVector GetDeck() const;
	/** Simpul akar, gagang tuas, dan roda pintu air: tempat tangan Damar. Benar = tangan kanan. */
	FVector GetKnot(bool bRight) const;
	FVector GetLever() const;
	FVector GetRim(bool bRight) const;
	/** Pijakan terakhir Damar, ke sini kelelawarnya mengembalikannya. */
	FVector GetLastStand() const;
	/** Tali papan gantung yang dipegang Damar. Benar = tangan kanan, dilihat dari yang menghadap ke depan. */
	FVector GetRideRope(double Side) const;
	bool IsOnPlank() const { return bWasOnPlank; }
	void ShowRide(double Dt);
	/** Tempat rumahnya sekarang di gua. */
	const FTransform& GetHouseSpot() const { return HouseSpot; }
	/** Tutup sumurnya terbang dan airnya menyembur ke halaman. */
	void Burst();
	double BurstAge = -1.0;
	/** Sudah sekian detik sejak tuas rel ditarik. */
	double GetPinAge() const { return PinAge; }
	/** Damar berdiri di geladak rakit. */
	bool IsAboard() const { return bWasOnRaft; }

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, bool bSolid = false);
	UInstancedStaticMeshComponent* AddMany(const TCHAR* Mesh, int32 Count);
	void RunRules(double Dt);
	void Tell(ESpringEvent Event);
	void PlaceHouse(double Dt);
	void ShowRail(double Dt);
	void ShowGate(double Dt);
	void ShowRaft(double Dt);
	void ShowBats(double Dt);
	void ShowYard(double Dt);
	void ShowSounds(double Dt);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Water;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Trolley;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hanger;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wedge;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LiftPlank;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RidePlank;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RideRopes[6];
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SpikeRocks[RdtSpring::Spikes];
	/** Empat tali papan angkat, tali di sepanjang langit-langit, dan tali ke lori. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ropes[6];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeverBase;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeverArm;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Roots[FSpringSim::RootHits];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Knot;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GateDoor;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GateFrame;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ValveBase;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ValveWheel;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Raft;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beams[RdtSpring::Beams];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Doors[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lock;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lid;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> WellWater;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cord;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Links;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Strand;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Bodies;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Wings;
	/** Cahaya dari jendela rumah: satu-satunya yang ditakuti kelelawar. */
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lamp;

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	bool bPin = false, bPull = false, bTurn = false, bFlash = false;
	double Time = 0.0;
	FTransform HouseSpot;
	FQuat HouseLean = FQuat::Identity;
	/** Rumahnya pindah dari lori ke rakit, 0 sampai 1. */
	double Moved = 0.0;
	int32 LastFoothold = 0;

	double PinAge = 100.0, PinSwing = -1.0, PinSpeed = 0.0;
	double LiftDip = 0.0, LiftDipSpeed = 0.0;
	/** Papan gantung: turun waktu diinjak, miring ke kaki Damar, dan mengayun mengikuti lorinya. */
	double RideDip = 0.0, RideDipSpeed = 0.0, RideRoll = 0.0, RideRollSpeed = 0.0;
	bool bWasOnPlank = false;
	double RootFall[FSpringSim::RootHits] = {-1.0, -1.0, -1.0};
	double KnotPull = 0.0, KnotSpeed = 0.0;
	double WheelTurn = 0.0, WheelSpeed = 0.0;
	double GateLift = 0.0, GateSpeed = 0.0;
	double RaftDip = 0.0, RaftDipSpeed = 0.0, RaftRoll = 0.0, RaftRollSpeed = 0.0;
	double CordDrop = 0.0, CordSpeed = 0.0;
	double Spray = 0.0, Foam = 0.0, Squeak = 0.0, LampPower = 0.0;
	bool bWasOnRaft = false;

	struct FBat
	{
		FVector Home, Pos, Vel = FVector::ZeroVector;
		double Seed, Fly = 0.0, Yaw = 0.0;
	};
	TArray<FBat> Bats;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RollSound;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> FloodSound;
};
