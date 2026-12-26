#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtMend.h"
#include "RdtRiver.h"
#include "RdtValley.generated.h"

class UBoxComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Sasaran ketapel. */
enum class EShot : uint8
{
	Nothing,
	Vane,
	Rope
};

/** Benda bergerak di lembah dan di loteng, dan batu ketapel. Menjalankan aturan FMendSim tiap langkah. */
UCLASS()
class RUMAHDITANGAN_API ARdtValley : public AActor
{
	GENERATED_BODY()

public:
	ARdtValley();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Sasaran yang paling dekat dengan arah bidik, kalau cukup dekat untuk dibantu. */
	TPair<EShot, FVector> FindTarget(const FVector& From, const FVector& Way) const;
	/** Melontarkan batu. Way dipakai kalau tidak ada sasaran. */
	void Fling(const FVector& Hand, const FVector& Eye, const FVector& Way);
	void SquashMushroom() { Squash = 0.0; }
	/** Pak Jago sedang berdiri di dekat Kirana. */
	bool IsPeeking() const;
	bool IsBesideDamar() const;
	static double VaneSize(const class UHouseStateSubsystem& House);
	/** Letak ketapel di tangan. Kosong berarti tidak sedang dibidikkan. */
	TOptional<FTransform> Held;
	/** Kantong karet ketapel di dunia selama ditarik. */
	TOptional<FVector> Pouch;
	/** Gagang katrol di tali luncur, cm dari pangkalnya. Kosong = belum pernah dipakai. */
	TOptional<double> Rider;
	/** Mengambil satu gagang dari gantungannya di tiang. */
	void TakeHandle();
	/** Batang kayu yang dipegang, di dunia: Y sepanjang batangnya. */
	FTransform GetRideBar(double Along) const;

	static FVector GetVane(const class UHouseStateSubsystem& House);
	static ARdtValley* Find(const UWorld* World);
	/** Ikan mas penunggu sungai: yang menyundul Damar kembali ke darat. */
	FFishSim Fish;

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, bool bInside = false);
	void MoveCrow(float DeltaTime);
	void ShineLight(float DeltaTime);
	void ShowAttic();
	/** Bilah dan pasak diambil begitu disentuh. */
	void PickUp();
	void Hit(EShot Target, const FVector& Spot);

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Slingshot;
	/** Dua karet ketapel dan kantong kulitnya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bands[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PouchPart;
	/** Gagang yang sedang dipakai, lalu cadangannya di tiang. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Handles[4];
	void ShowHandles(float DeltaTime);
	int32 Rides = 0;
	double RideTime = 100.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pebble;
	/** Pintu pagar ke lembah. Hanya terbuka selama rumahnya ditaruh, karena jalannya terlalu curam untuk membawa rumah. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Gate;
	double GateTurn = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Mushroom;
	double Squash = 10.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Vane;
	/** Pak Jago di sisi Damar dan di sisi Kirana. Keduanya bicara bersamaan. */
	UPROPERTY(Transient)
	TObjectPtr<class ARdtJago> HisJago;
	UPROPERTY(Transient)
	TObjectPtr<class ARdtJago> HerJago;
	int32 GiantWindow = 0;
	void MoveJago(const class UHouseStateSubsystem& House, const TOptional<FTransform>& Nest, double Dt);
	double VaneYaw = 0.0, VaneSpeed = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Blades[RdtMend::Blades];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Log;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Shut[RdtMend::Buds];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Open[RdtMend::Buds];
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> Pads[RdtMend::Buds];
	/** Kuncup di pulau yang menggigit baling-baling ketiga. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CradleShut;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CradleOpen;
	double CradleBloom = 0.0;
	/** Selama Damar bebas berlari dan melompat, gerbang kincir dan pintu kebun ditahan dinding tak terlihat. */
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> Bars[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FishBody;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FishTail;
	void MoveFish(float DeltaTime);
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crow;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wings[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Rope;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pool;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Glint;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Lamp;

	/** Di loteng dan di ruang bawah. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pegs[RdtMend::Pegs];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Chest;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ChestRope;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lens;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Board;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ladder;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Trapdoor;
	/** Daun pintu loteng dan gemboknya: terlihat terkunci sejak awal, sampai rumahnya sendiri yang membuka. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> TrapLeaf;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> TrapLock;
	double TrapOpen = 0.0, LockFall = -1.0;

	struct FFlight
	{
		FVector From, To;
		double Time = -1.0, Length = 0.0;
		EShot Target = EShot::Nothing;
	};
	FFlight Flight;
	double Time = 0.0;
	double Bloom[RdtMend::Buds] = {};
	double Drop = 0.0;
	double Stir = 0.0;
	double Flap = 0.0, CrowYaw = 180.0, CrowTilt = 0.0;
	FVector LastCrow = RdtMend::Nest;
	FVector SpotNow = FVector::ZeroVector;
	double Shine = 0.0;
};
