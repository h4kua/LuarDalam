#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtSoup.h"
#include "RdtCellar.generated.h"

class UHouseStateSubsystem;
class USpotLightComponent;
class UStaticMeshComponent;

/** Semua yang bergerak di bagian Sup dan Balon: gudang bawah, tungku, pohon jeruk, balon, dan gagaknya. */
UCLASS()
class RUMAHDITANGAN_API ARdtCellar : public AActor
{
	GENERATED_BODY()

public:
	ARdtCellar();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Kentongan dipukul: berayun dan berbunyi. */
	/** Damar mengetuk dinding luar rumahnya di titik ini. */
	void Knock(int32 Drawer, const FVector& Spot);
	/** Laci yang sedang diinjak Kirana, atau -1. */
	int32 GetStanding() const;
	/** Pohon jeruk digoyang. */
	void Rustle() { TreeTime = 0.0; }
	/** Jeruk dilempar ke gagak. */
	void Toss(const FVector& From);

	/** Mulut cerobong rumah kecil di dunia. */
	static FVector GetChimney(const UHouseStateSubsystem& House);
	/** Letak gagak di dekat balon. */
	FVector GetCrow() const { return CrowSpot; }
	/** Lubang angin dua jendela dapur, cm rumah. */
	static const FVector Windows[2];

	static ARdtCellar* Find(const UWorld* World);

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh, bool bSolid = false);
	void RunRules(float DeltaTime);
	void ShowCellar(float DeltaTime);
	void ShowKitchen(float DeltaTime);
	void ShowYard(float DeltaTime);
	void ShowUmbrella(float DeltaTime);
	void ShowBalloon(float DeltaTime);
	void MoveCrow(float DeltaTime);
	/** Terang benda yang bahannya bernama Nyala_*, dikalikan dari terang bawaannya. */
	void Glow(UStaticMeshComponent& Part, float Times);
	static void Solid(UStaticMeshComponent& Part, bool bSolid);

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;
	TSet<UStaticMeshComponent*> Blocks;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Dishes[2];
	/** Sepasang tali di tiap ujung tampah, berputar di gandarnya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Slings[4];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crates;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Chest;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Drawers[RdtCellar::Drawers];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Salt;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Grass;
	/** Tangga tali di ambang masuk, di lantai batu, dan di rak sereh. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ropes[4];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hatch;
	/** Tutup lubang dan gemboknya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lid;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LidLock;
	double LidOpen = 0.0, LockTime = -1.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Stove;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Broth;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Fire;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Stalk;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Slices;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Knife;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Fan;
	double FanUp = 0.0;
	/** Bagian sereh yang sudah terlihat teriris, dan 1 saat pisaunya di tangan Kirana. */
	double CutShown = 0.0, KnifeUp = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeafIn;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> MarkIn;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Steam[6];

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tree;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeafOut;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> MarkOut;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> UmbrellaOpen;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> UmbrellaShut;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Balloon;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Crow;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wings[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Orange;

	double Time = 0.0;
	/** Sejauh mana tiap laci menjulur. */
	double Slid[RdtCellar::Drawers] = {};
	double Creak = 0.0, Thump = 10.0;
	double RopeDrop[4] = {};
	double TreeTime = 10.0;
	double Open = 0.0;
	double Swell = 0.0, Drape = 0.0;
	double WindWait[2] = {};
	/** Daun jendela, berpasangan: empat jendela di dinding belakang, lalu satu di dinding kanan. Terbuka keluar kalau ditiup kepak gagak atau didobrak Oyen. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Leaves[10];
	double Ajar[5] = {};
	bool bTwinned = false;
	void SwingLeaves(double Dt);
	double PuffWait = 0.0;
	double TossTime = -1.0;
	FVector TossFrom = FVector::ZeroVector, CrowSpot = FVector::ZeroVector;
	double CrowYaw = 0.0;
};
