#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtLereng.generated.h"

class UAudioComponent;
class UBoxComponent;

/** Jalan atas yang longsor: tanahnya, bongkah jalan yang bergerak, akar tempat kait, tali, dan batunya. Aturannya di FLerengSim, bentuk tanahnya di Tools/buat_lereng.py. */
UCLASS()
class RUMAHDITANGAN_API ARdtLereng : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtLereng();
	static ARdtLereng* Find(const UWorld* World);
	static ARdtLereng* Build(UWorld* World);

	/** Tinggi tanahnya di tempat yang longsor, tanpa gundukan kecilnya. */
	static double Hill(double Y);
	/** Tinggi tanah di jalan yang masih utuh. */
	static double Whole(double Y);
	static FVector At(const FVector& Spot);
	/** Lengkung akar tempat kaitnya menancap, terhadap titik nolnya. */
	static FVector GetHook(int32 Root);
	/** Tengah permukaan bongkahnya sekarang, terhadap titik nolnya. -1 jalan yang masih utuh. */
	FVector GetTop(int32 Slab) const;

	/** Tempat Kirana duduk di bubungan, cm rumah, dan tangannya yang memegang tali. */
	static const FVector Seat;
	/** Tempat tangan Kirana di talinya, di badannya sendiri. Di depan dada, supaya dua-duanya sampai. */
	static const FVector RopeHand;
	static const FVector Chimney;
	/** Tangan kanannya waktu mengayun kait, di ruang badannya. */
	static FVector GetSwingHand(double Swing);
	/** Seluruh sisa lerengnya turun, dipakai adegan penutupnya. */
	void Collapse() { Ruin = FMath::Max(Ruin, 0.0); }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void Dress();
	void MoveSlabs(float DeltaTime);
	void ShowRope(float DeltaTime);
	void ShowStone(float DeltaTime);
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Slabs;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Floors;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Ropes;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hook;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Stone;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tongue;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Rumble;
	/** Ujung kait yang terakhir, untuk menggulungnya balik dari situ. */
	FVector Tip = FVector::ZeroVector, FlyFrom = FVector::ZeroVector;
	/** Detik sejak lerengnya runtuh semua. Kurang dari nol berarti belum. */
	double Ruin = -1.0;
	double DustWait = 0.0, Tight = 0.0, Shake = 0.0;
	bool bWasSwung = false;
};
