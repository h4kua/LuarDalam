#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtRamai.generated.h"

class UAudioComponent;

/** Tebaran di satu ruas jalan. Satu aktor satu ruas, supaya jendela rumahnya menyalinnya sekali saja. */
UCLASS()
class RUMAHDITANGAN_API ARdtLahan : public ARdtPlace
{
	GENERATED_BODY()

public:
	int32 Fill(const FVector& Zero, const TArray<FTransform>* Spots);
};

/** Pengisi pemandangan: semak, ilalang, pohon, dan rumah berlampu di sepanjang jalan yang dilewati Damar, dan hewan kecil yang bereaksi kalau didekati.
 *  Jalannya tidak ditebak, melainkan dicatat dari pemain otomatis ke RdtJalur.inl lewat Tools/buat_jalur.py, jadi tidak ada pohon di tengah jalan. */
UCLASS()
class RUMAHDITANGAN_API ARdtRamai : public ARdtPlace
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static ARdtRamai* Find(const UWorld* World);
	/** Semua hewan di dekat sini kabur: dipakai suara keras. */
	void Scare(const FVector& Spot, double Within);
	/** Untuk uji: banyaknya benda yang ditebar, dan banyaknya hewan yang sudah kabur. */
	int32 GetPlaced() const { return Placed; }
	int32 GetScared() const { return Scared; }

private:
	/** Satu ruas jalan yang sedang ditebari. */
	struct FStretch
	{
		int32 Road = -1, Done = 0;
		FRandomStream Dice;
		TArray<FTransform> Spots[16];
	};
	struct FCritter
	{
		FVector Pos = FVector::ZeroVector, From = FVector::ZeroVector, To = FVector::ZeroVector, Normal = FVector::UpVector;
		double Yaw = 0.0, Age = 10.0, Long = 0.4, High = 0.0, Rest = 0.0, Seed = 0.0;
		int32 Left = 0;
		bool bOut = false, bGone = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Frogs;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Birds;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BirdWings;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Sparks;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Geckos;

	TArray<FCritter> Frog, Bird, Gecko;
	/** Kunang-kunang: letak dan kecepatannya. */
	TArray<FVector> Spark, SparkSpeed;
	TOptional<FStretch> Now;
	TSet<int32> Dressed;
	/** Panci di bawah atap yang bocor, muncul sesudah beberapa kali celaka. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Pot;
	double Drop = 1.0;
	void TickLeak(double Dt);
	/** Hujan yang mengikuti Damar, menurut jam ceritanya. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Veils;
	/** Cipratan di tanah: letaknya, dan umurnya di W. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Splashes;
	TArray<FVector4d> Splash;
	void TickSplash(const FVector& Here, double Dt);
	TWeakObjectPtr<UAudioComponent> Patter;
	double Wet = 0.0;
	void TickRain(const class UHouseStateSubsystem& House, bool bCave, double Dt);
	double Time = 0.0, Still = 0.0, Croak = 6.0, Clicked = -20.0;
	int32 Placed = 0, Scared = 0;

	UInstancedStaticMeshComponent* Pool(const TCHAR* Mesh, int32 Count, const TCHAR* Material = nullptr);
	/** Tanah di bawah titik ini. Kosong kalau yang kena bukan tanah. */
	bool Ground(const FVector& Spot, FVector& Point, FVector& Normal) const;
	void Strew();
	void TickFrogs(const FVector& Damar, bool bNight, double Dt);
	void TickBirds(const FVector& Damar, bool bDay, double Dt);
	void TickSparks(const FVector& Damar, bool bNight, double Dt);
	void TickGeckos(double Dt);
};
