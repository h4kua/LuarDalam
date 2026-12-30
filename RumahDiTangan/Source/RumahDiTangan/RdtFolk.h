#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtFolk.generated.h"

class UStaticMeshComponent;

/** Yang sedang dilakukan kedua tangan seorang warga. */
enum class EFolkPose : uint8 { Rest, Stir, Wave, Point, Shock, Cheeks, Sleep, Salute, Write, Spool };

/** Kemauan seorang warga saat ini. Geraknya sendiri dihaluskan di ARdtFolk. */
struct FFolkWish
{
	FVector Spot = FVector::ZeroVector;
	double Yaw = 0.0;
	/** Yang sedang dilihatnya. Kosong berarti melamun. */
	TOptional<FVector> Look;
	EFolkPose Pose = EFolkPose::Rest;
	/** Tinggi lompatan senangnya, cm. */
	double Hop = 0.0;
	/** Badannya condong ke depan, derajat. */
	double Lean = 0.0;
};

/**
 * Warga kampung yang sadar akan sekitarnya: menoleh, berkedip, kaget, bicara dengan gerak bibir dari suaranya sendiri, dan menggerakkan tangan sambil bercerita.
 * Siapa berdiri di mana diatur ARdtTitip. Adegan boleh mengambil alih lewat Stage. Modelnya dari Tools/buat_warga.py.
 */
UCLASS(NotPlaceable)
class RUMAHDITANGAN_API ARdtFolk : public AActor
{
	GENERATED_BODY()

public:
	ARdtFolk();
	virtual void Tick(float DeltaTime) override;

	/** M untuk Bu Minah, U untuk Ucup, R untuk Pak Darto: sama dengan huruf pembicaranya di naskah. */
	static ARdtFolk* Find(const UWorld* World, TCHAR Who);
	static ARdtFolk* Add(UWorld* World, TCHAR Who, const FFolkWish& First);

	FFolkWish Wish;
	/** Diisi adegan. Dibuang sendiri begitu adegannya selesai. */
	TOptional<FFolkWish> Stage;

	/** Disapa dengan ketukan rumah: menoleh ke yang menyapa, melonjak kecil, lalu melambai. */
	void Hail(const FVector& From);

	TCHAR GetWho() const { return Who; }
	FVector GetFace() const;
	/** Ujung gulungan benang di tangan kirinya. */
	FVector GetSpool() const;

	/** Kedua matanya di ruang badannya. */
	static const FVector Eyes;

private:
	enum EPart : int32 { Body, Head, EyePair, Lids, BrowR, BrowL, Smile, Open, ArmR, ArmL, Parts };

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Part[Parts];

	TCHAR Who = TEXT('M');
	double Size = 1.0, Time = 0.0, Seed = 0.0;
	double Yaw = 0.0, Hop = 0.0, Lean = 0.0;
	FRotator Aim = FRotator::ZeroRotator;
	FQuat Arms[2] = {FQuat::Identity, FQuat::Identity};
	/** Alis naik, alis miring, dan besar mata. Melewati sasarannya sedikit lalu tenang. */
	FVector Face = FVector(0.0, 0.0, 1.0), FaceSpeed = FVector::ZeroVector;
	double Mouth = 0.0, Blink = 2.0, Mood = 0.0, Said = 0.0;
	int32 Feeling = 0, SeenLine = -1;
	bool bPlaced = false;
	double Hailed = 0.0;
	FVector HailFrom = FVector::ZeroVector;
};
