#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtFolk.h"
#include "RdtTitipRules.h"
#include "RdtTitip.generated.h"

class ADamarCharacter;
class AHouseCarried;
class AKiranaCharacter;
class UBoxComponent;
class UHouseStateSubsystem;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Rak titipan di ruang Kirana, papan jemuran di jendela dapur, dan barang yang masih mungil. Rumah di tangan Damar meniru semuanya. */
UCLASS(NotPlaceable)
class RUMAHDITANGAN_API ARdtTitipRoom : public AActor
{
	GENERATED_BODY()

public:
	ARdtTitipRoom();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Barang yang sekarang, di dunia ruangan. */
	FVector GetThing() const { return Shown.GetLocation(); }

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh);
	/** Tempat barangnya sekarang, sebelum dihaluskan. */
	FTransform Seat(const UHouseStateSubsystem& House, const AKiranaCharacter& Kirana) const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Rack;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tray;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Leaf;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Things[FTitipSim::Things];
	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	FTransform Shown, From;
	/** Barangnya berpindah tangan dengan lengkungan pendek, bukan meloncat. */
	double Move = 1.0;
	ETitip Seen = ETitip::Rack;
	int32 SeenThing = 0;
	double Knock = 0.0;
	int32 Knocked = -1;
	bool bCopied = false;
};

/**
 * Bagian Titipan Tetangga di dunia Luar: pintu pagar kampung, barang yang membesar begitu sampai di pemiliknya, layangan, lumpur sawah, dan dua orang yang menunggu.
 * Aturannya di FTitipSim, sosoknya di sini.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtTitip : public AActor
{
	GENERATED_BODY()

public:
	ARdtTitip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static ARdtTitip* Find(const UWorld* World);

	/** Kirana menyentak benang. */
	void PressTug() { bTug = true; }
	/** Damar meronta di lumpur. */
	void Struggle();

	/** Ujung papan jemuran di dunia Luar, dan arah keluarnya. */
	FVector GetLip(FVector& OutWay) const;
	/** Barangnya akan jatuh di sini kalau dilepas sekarang. */
	FVector GetLanding() const { return Landing; }
	bool IsAimed() const { return bAimed; }
	/** Miringnya cukup untuk membuat barangnya meluncur. */
	bool WillSlide() const { return bSlides; }
	FVector GetKite() const { return Kite; }
	/** Titik di dunia Luar dilihat dari dalam ruangan. */
	static FVector ToRoom(const UHouseStateSubsystem& House, const FVector& Outside);
	/** Titik di ruangan, cm rumah, dilihat dari dunia Luar. */
	static FVector FromRoom(const UHouseStateSubsystem& House, const FVector& Inside);
	/** Tempat berdiri warga supaya wajahnya sekian cm Luar di depan jendela ruang tamu, dan arah hadapnya. */
	static FFolkWish AtWindow(const UHouseStateSubsystem& House, double Away, double Scale = 1.0);
	/** Tempat barang itu sekarang: di bangku, di tikar, atau di kaitnya. */
	FVector GetHome(int32 Thing) const;
	FVector GetLetter() const;

	/** Damar sedang ditarik layangan sekian detik. */
	double BoostAge = 100.0;
	int32 LastBank = 0, MudCount = 0, Boosts = 0;

	/** Kentongannya digantung di kait pos ronda. */
	void HangUp() { HangAge = 0.0; }
	/** Bu Minah, Pak Darto, dan Ucup mengantar sampai pintu pagar. */
	void SetFarewell(bool bOn) { bFarewell = bOn; }
	/** Layangan Ucup ditahan rendah, supaya tulisan Kirana di punggungnya terbaca. */
	void SetLow(bool bOn) { bLow = bOn; }
	/** Seberapa semangat mereka melambai, 0 sampai 1. */
	double Cheer = 0.0;

private:
	UStaticMeshComponent* Add(const TCHAR* Mesh);
	void RunRules(double Dt);
	void Tell(ETitipEvent Event);
	void Aim(const UHouseStateSubsystem& House, const AHouseCarried& Carried, FTitipInput& Input);
	/** Rumahnya menahan, pagar bambu, dan orang yang berdiri di jalan. */
	void Hedge(ADamarCharacter& Damar, double Dt);
	void Wade(ADamarCharacter& Damar, double Dt);
	void PullOut(ADamarCharacter& Damar);
	void Boost(ADamarCharacter& Damar);
	void ShowThings();
	void ShowKite(const UHouseStateSubsystem& House, const AHouseCarried& Carried, double Dt);
	void ShowGate();
	void ShowPeople(const ADamarCharacter& Damar, double Dt);

	UPROPERTY(Transient)
	TObjectPtr<ARdtTitipRoom> Room;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Things[FTitipSim::Things];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Leaves[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bolt;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Letter;
	UPROPERTY(Transient)
	TObjectPtr<ARdtFolk> Minah;
	UPROPERTY(Transient)
	TObjectPtr<ARdtFolk> Ucup;
	UPROPERTY(Transient)
	TObjectPtr<ARdtFolk> Darto;
	/** Selama bos, warga menonton dari luar pagar kebun: ngeri waktu Oyen menerkam, bersorak waktu ia ditenangkan. */
	void WatchBoss(const UHouseStateSubsystem& House, double Dt);
	double CheerAge = 100.0, WatchZ[3] = {-10000.0, -10000.0, -10000.0};
	int32 SeenCalm = 0;
	bool bWatched = false;
	static constexpr int32 Threads = 12;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Thread[Threads];
	/** Lingkaran di tempat barangnya akan jatuh. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Marker;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkerPaint;
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> Blocker;
	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;

	bool bTug = false, bWasGround = true, bWasPeeking = false, bAimed = false, bSlides = false, bFarewell = false, bLow = false, bOrdered = false;
	double Time = 0.0, PushWait = 0.0;
	FVector Landing = FVector::ZeroVector, FlyFrom = FVector::ZeroVector, FlyTo = FVector::ZeroVector;
	TOptional<FVector> Landed[2];
	double HangAge = -1.0;
	FVector Kite = FVector::ZeroVector, LastKite = FVector::ZeroVector, Hand = FVector::ZeroVector;
	double Swing = 0.0, Low = 0.0;
	double MudFree = 0.0, MudSafe = 0.0;
	/** Selama ditarik keluar lumpur, laju mendatarnya milik tarikan sampai Damar menapak. */
	TOptional<FVector2D> Haul;
	/** Titik mendaratnya sesudah ditarik dari lumpur. */
	double HaulX = 0.0;
	/** Lantai di bawah tempat Pak Darto berdiri, dicari sekali. */
	double GuardZ = 0.0;
};
