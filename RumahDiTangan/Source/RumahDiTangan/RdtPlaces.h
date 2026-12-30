#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtMemories.h"
#include "RdtPlaces.generated.h"

class UMaterialInstanceDynamic;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Kebun samping rumah Nenek: ayunan, sumur, sepeda, kandang ayam, dan Oyen.
 * Aktor ini juga yang menjalankan semua aturan FRdtMemories tiap langkah.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtGarden : public AActor
{
	GENERATED_BODY()

public:
	ARdtGarden();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static constexpr int32 Beads = 6;
	/** Manik kenangan yang tersembunyi di kebun, dalam cm dunia. */
	static const FVector BeadSpots[Beads];

	/** Pintu kebun terbuka atau tertutup. */
	bool bGateOpen = false;

	/** Mainan yang bisa dipakai dari sini. */
	static EToy FindToy(const FVector& From);
	/** Cukup dekat untuk mengambil kancing di pintu kandang. */
	static bool IsNearCoop(const FVector& From);

	/** Letak badan Damar saat memakai mainan. Hip = tinggi pangkal pahanya dari telapak kaki. */
	FTransform GetRider(EToy Toy, double Hip) const;
	/** Letak rumah di mainan itu: papan ayunan, boncengan, atau bangku di bawah talang. */
	FTransform GetSeat(EToy Toy) const;
	/** Pegangan tangan di dunia. */
	FVector GetGrip(EToy Toy, bool bRight) const;
	/** Arah tali ayunan yang digenggam tangan itu. */
	FVector GetRope(bool bRight) const;
	/** Tengah pedal di dunia. */
	FVector GetPedal(bool bRight) const;
	/** Kamera samping untuk tiap mainan: letak lalu yang dipandang. */
	static TPair<FVector, FVector> GetCamera(EToy Toy);
	/** Tempat Damar berdiri saat menaruh rumah dan mengangkatnya lagi, menghadap rumahnya. */
	static FTransform GetStand(EToy Toy);
	double GetCrankAngle() const { return BikeTurn; }

	static ARdtGarden* Find(const UWorld* World);

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, USceneComponent* Parent = nullptr);
	void MoveToys(float DeltaTime);
	void MoveHens(float DeltaTime);
	void MoveCat(float DeltaTime);
	void PourWell(float DeltaTime);
	void MoveThrown();
	/** Oyen di halaman terbuka: tertahan benda, melompatinya kalau buntu, dan mengikuti tinggi tanahnya. */
	void BlockCat(const FVector2D& From, float DeltaTime);
	/** Sentakan samping badan Damar yang berbelok mendadak. */
	double FindSway(float DeltaTime);
	/** Kabel dinamo ke rumah, dan kancing hati di leher ayam. */
	void DrawWire();
	void MoveCollar();
	/** Pohon yang mahkotanya tepat di depan kamera Damar memakai daun yang menipis, supaya pandangannya tidak tertutup. */
	void ThinLeaves();
	/** Mendaftar benda yang menipis: pohon, semak, dan gerbang; atau daun pintunya saja. */
	void CollectThin(bool bDoors);
	bool bDoorsKnown = false;

	/** Nama aset tiap bagian, dipasang saat mulai. */
	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Swing;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crank;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bucket;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wheels[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pedals;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Gate;

	/** Dinding tak terlihat di atas pintu yang terkunci. Tanpa ini Damar melompatinya dari pot di sebelahnya. */
	UPROPERTY()
	TObjectPtr<UBoxComponent> GateWall;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hens[FHerdSim::Count];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pearls[Beads];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Box;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Stream;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Wire;
	/** Tali timba dari penggulungnya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cord;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Collar;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Cat;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Trunk;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tail;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Legs[4];
	/** Kaki kanan depan selagi masuk ke jendela, dan cakar mungilnya di dalam rumah. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Sunk;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Inner;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Asleep;
	/** Muka marahnya: telinga rebah dan mulut menganga. Dipasang selama ia besar. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Snarl;
	/** Bayangan tempat ia akan mendarat atau menyabet. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Landing;
	/** Kunci kebun dan panci yang dilempar Kirana dari jendela dapur. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Key;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pot;

	struct FTree
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		int32 Slot = 0;
		TWeakObjectPtr<UMaterialInterface> Full, Thin;
		bool bThin = false;
		/** Bahan tipisnya dipasang kalau kamera sedekat ini. */
		double Near = 600.0;
	};
	TArray<FTree> Trees;
	/** Memegang kedua bahan daun tiap pohon. Tanpa ini yang sedang tidak terpasang dibuang pembersih memori. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> LeafKeep;

	double Time = 0.0;
	double GateTurn = 0.0;
	double BikeTurn = 0.0;
	double HenPhase[FHerdSim::Count] = {};
	int32 SeenBuckets = 0;
	double PourTime = 10.0;

	/** Gerak badan Oyen yang dihaluskan. */
	double Vault = -1.0;
	double Stride = 0.0, Climb = 0.0, Pitch = 0.0, Low = 0.0, Hop = 0.0, Shade = 0.0;
	/** Satu cakarnya terulur ke jendela rumah, dan ayunan sabetannya. */
	double Hooks = 0.0, Slash = 0.0, Strain = 0.0, Shift = 0.0;
	double CatFloor = 0.0, StuckTime = 0.0, OverTime = 0.0;
	FVector LastFlow = FVector::ZeroVector;
	double Sway = 0.0;
	FVector CatSpot = FVector::ZeroVector;
	double CatYaw = 0.0;
	/** Letak kepala Oyen di dunia, tempat orang menatapnya. */
public:
	FVector CatFace = FVector::ZeroVector;
};

/** Benda bergerak di ruang raksasa: piring gantung, perahu, mobil rel, gambang, kancing hati, dan cakar Oyen. */
UCLASS()
class RUMAHDITANGAN_API ARdtGiantRoom : public AActor
{
	GENERATED_BODY()

public:
	ARdtGiantRoom();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static constexpr int32 Beads = 6;
	/** Dalam cm rumah. */
	static const FVector BeadSpots[Beads];

	/** Bilah yang baru diinjak langkah ini, atau -1. Dibaca sutradara untuk bunyinya. */
	int32 Struck = -1;
	bool bStruckRight = false;

	static ARdtGiantRoom* Find(const UWorld* World);

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, bool bSolid = false, double Scale = RdtGiant::Scale);
	void Show(bool bShow);
	void PlayBars(float DeltaTime);
	void MoveDrops();
	/** Kaki raksasa yang tergeletak itu padat: Kirana berdiri di sampingnya, bukan di dalamnya. */
	void KeepOffPaw();

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plate;
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> PlateTop;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Boat;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Car;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Barrier;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bars[RdtGiant::Bars];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hearts[int32(EMemory::Count)];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pearls[Beads];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Water;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Fall;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Plug;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ball;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Paw;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Aim;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Face;
	/** Barang yang jatuh dari rak saat Oyen mendarat, dan bayangannya di lantai. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Drops[4];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Shadows[4];
	/** Kabel dinamo dari jendela ke stasiun mobil mainan. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Wire;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lights[3];
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	double Time = 0.0;
	double Dip[RdtGiant::Bars] = {};
	int32 Under = -1;
	double BallTurn = 0.0;
	double LastBall = 0.0;
	double FaceIn = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Leaves[8];
	double Ajar[4] = {};
	bool bShown = true;
};
