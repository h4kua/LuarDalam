#pragma once

#include "CoreMinimal.h"
#include "RdtNightRules.h"
#include "RdtPlace.h"
#include "RdtNight.generated.h"

class ARdtCharacter;
class AStaticMeshActor;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Halaman Nenek di malam pembuka: ujung tebing dengan jembatan gantung, atap yang bisa dinaiki, dan lampu-lampu jauh. Halaman siangnya disembunyikan selama ini dipakai. Aturannya di RdtNightRules.h. */
UCLASS()
class RUMAHDITANGAN_API ARdtNight : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtNight();

	static ARdtNight* Find(const UWorld* World);
	/** Membuat tempatnya dan menyembunyikan dunia siang di luar pagarnya. */
	static ARdtNight* Build(UWorld* World);

	/** Tempat Kirana turun dari bus, dan gerbang halamannya. Kaki, di dunia. */
	static const FVector BusStop;
	static const FVector Gate;
	/** Tempat papan DIJUAL, baju di jemuran, dan keranjang gantung Kakek. */
	static const FVector Board;
	static const FVector Laundry;
	static const FVector Basket;
	/** Kaki titian ke atap. */
	static const FVector Ramp;

	/** Papannya masih rebah di rumput, atau sudah berdiri: 0 sampai 1. */
	void RaiseBoard(double Alpha);
	/** Dunia di luar pagar kembali, sesudah tempat-tempat malamnya lewat. */
	void ShowDay();
	/** Titian, genteng, dan tubuh atapnya dipakai selama rumahnya masih sebesar biasa. */
	void ShowRoof(bool bShow);
	/** Pagar yang menahan satu orang saja: Damar tidak menyusul ke jembatan, dan Kirana tidak kembali. */
	void CloseGate(bool bAll);
	/** Jembatannya putus: papannya hilang, tinggal talinya. */
	void BreakBridge();
	/** Busnya jalan lagi sesudah Kirana turun. */
	void SendBus() { BusAge = FMath::Max(BusAge, 0.0); }
	/** Tempat berdiri terakhir yang aman di jembatan, untuk Kirana yang terperosok. Pusat badan. */
	FVector GetSafe() const;
	/** Barang di halaman bergetar mengikuti suara yang meninggi. */
	void Rattle(double Hard) { Shiver = FMath::Max(Shiver, Hard); }
	/** Pohon di samping rumah baru boleh kelihatan sesudah rumahnya tidak menutupinya. */
	void ShowTree();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	struct FPlank
	{
		TWeakObjectPtr<UStaticMeshComponent> Board, Ropes;
		FTransform Rest;
	};
	TArray<FPlank> Planks;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Ruin;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RoofParts;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> RoofBoxes;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Leaks;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Patches;
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> GateBox;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Rain;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Bus;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> BusLamp;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Swing;
	/** Gerbang samping halaman, utara dan selatan. Terkunci sampai rumahnya keluar dari halaman. */
	UPROPERTY()
	TObjectPtr<class UBoxComponent> SideGates[2];
	/** Mbok Jum, tidur di keranjang sampai jembatannya putus. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hen;
	/** Lampu tangan Damar di atap dan pantulan lembut di dekat tiap tokoh, supaya keduanya tidak jadi bayangan hitam. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Fills;
	TWeakObjectPtr<AStaticMeshActor> Sign, Tree;
	TArray<TPair<TWeakObjectPtr<AStaticMeshActor>, FTransform>> Shaken;
	FTransform SignRest;
	double BusAge = -1.0, DripWait = 0.0, Shiver = 0.0, RainLeft = 1.0;
	FVector2D RainFall[2];
	int32 Creaked = -1, Cracks = 0, Drops = 0;

	void HideDay();
	TArray<TWeakObjectPtr<AActor>> DayThings;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> DayParts;
	void BuildValley();
	void BuildBridge();
	void BuildRoof();
	void MoveBridge(float DeltaTime);
	void MoveRoof(float DeltaTime);
	void MoveRain(float DeltaTime);
};
