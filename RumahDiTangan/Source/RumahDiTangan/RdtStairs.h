#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtStairsRules.h"
#include "RdtStairs.generated.h"

class UBoxComponent;
class UHouseStateSubsystem;
class UStaticMeshComponent;

/**
 * Bagian Tangga Ambruk: semua yang bergerak di ruang tangga dan di tumpukan barang Nenek di halaman.
 * Aturannya di FStairSim, sosoknya di sini.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtStairs : public AActor
{
	GENERATED_BODY()

public:
	ARdtStairs();

	static ARdtStairs* Find(const UWorld* World);

	/** Kirana membunyikan lonceng. */
	void Ring(int32 Bell);
	/** Kirana terlempar lebih tinggi. */
	void Whoosh(bool bMega);
	/** Kirana menarik tali jemuran dari atas keranjang. */
	void PullRope();
	/** Kirana mendorong satu biji jagung keluar lewat pintu kucing. */
	void PushCorn();
	/** Detik sejak tarikan dan dorongan terakhir, untuk gerak tangannya. */
	double PullAge = 100.0, PushAge = 100.0;
	int32 Pulls = 0;
	/** Tengah biji yang sedang didorong, di ruang dunia. */
	FVector GetPushed() const;
	/** Titik di tali keranjang yang paling dekat, dan arah talinya ke atas. */
	FVector GetBasketRope(const FVector& Near, FVector& OutAlong) const;

	/** Ayam-ayamnya sedang apa. */
	enum class EHen : uint8
	{
		Asleep,
		Running,
		Pecking
	};

	/** Kirana sedang berdiri di atas apa. */
	enum class EStand : uint8
	{
		Floor,
		Basket,
		Lamp
	};
	EStand GetStand() const { return Stand; }
	/** Kecepatan pijakannya ke arah X ruangan, cm per detik. */
	double GetStandPush() const { return StandPush; }

	FVector GetOldHen() const { return Flocking[RdtStairs::OldHen].Pos; }
	FVector GetFeast() const { return Feast; }
	/** Damar sedang berdiri di atas kasur pegas. */
	bool IsOnBed() const { return bOnBed; }
	/** Waktu sejak Damar menabrak ayam yang tidak mau minggir. */
	double PeckTime = 100.0;

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, bool bSolid = false);
	void RunRules(float DeltaTime);
	void ShowRoom(float DeltaTime);
	void ShowYard(float DeltaTime);
	void MoveHens(float DeltaTime);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Basket;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bells[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hooks[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ropes[3];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Door;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plank;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bed;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wardrobe;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Corn;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CatDoor;
	/** Biji sebesar bantal di bordes atas, dan biji yang sama di halaman. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Kernels[RdtStairs::Pile];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crumbs[FHenLure::Most];
	/** Tumpukan bijinya tidak bisa ditembus. */
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> PileBlock;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hens[RdtStairs::Hens];
	/** Ayam yang tidur menutup papan setrika dan kasur. */
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> Flock[2];

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	double Time = 0.0;
	/** Turunnya lampu dan papan setrika karena diinjak, cm. */
	double Dip = 0.0, DipSpeed = 0.0;
	double Sag = 0.0, SagSpeed = 0.0;
	double RopeDrop[3] = {};
	double BellTime[2] = {100.0, 100.0};
	double DoorOpen = 0.0;
	double Squash = 0.0, SquashSpeed = 0.0;
	double Flap = 0.0, FlapSpeed = 0.0;
	/** Detik sejak sisa jagungnya diborong keluar. Kurang dari nol berarti belum. */
	double FeastTime = -1.0;
	FVector Feast = RdtStairs::CornSpot;

	struct FKernel
	{
		FVector Pos = FVector::ZeroVector;
		double Fall = 0.0, Turn = 0.0, Yaw = 0.0;
	};
	FKernel Piled[RdtStairs::Pile];
	/** Detik sejak biji terdepan mulai menggelinding. Kurang dari nol berarti diam. */
	double RollTime = -1.0;

	struct FCrumb
	{
		FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector;
		double Turn = 0.0, Yaw = 0.0;
		/** 0 = tidak dipakai, 1 = masih melayang, 2 = tergeletak. */
		int32 State = 0, Bounces = 0, Id = 0;
	};
	FCrumb Fallen[FHenLure::Most];
	void DropOutside();
	void ShowCorn(float DeltaTime);
	FVector GetSpout(FVector* OutWay = nullptr) const;
	FHenLure::EMood WasHen = FHenLure::EMood::Asleep;
	bool bSet = false;
	EStand Stand = EStand::Floor;
	double StandPush = 0.0, SwayWas = 0.0;
	/** Seluruh ruangannya tersentak setiap kali Damar melompat atau mendarat, 0 sampai 1. */
	double Shake = 0.0;

	void Thump(float Strength);

	/** Lompatan Damar yang sedang berlangsung. */
	bool bAirborne = false, bHopping = false, bBouncing = false, bOnBed = false, bOnPlank = false;
	/** Melempar Damar dari kasur secepat ini. */
	void Spring(double Speed);
	/** Detik sejak kasurnya terakhir melempar, dan apakah lemparannya cuma sisa pantulan. */
	double SpringAge = 100.0;
	bool bWeak = false, bWasOnBed = false;
	double FallSpeed = 0.0;

	struct FHen
	{
		FVector Pos = FVector::ZeroVector;
		double Yaw = 0.0, Hop = 0.0, Seed = 0.0, Wait = 0.0, Sink = 0.0;
		EHen Mood = EHen::Asleep;
	};
	FHen Flocking[RdtStairs::Hens];
	double CluckWait = 3.0;
};
