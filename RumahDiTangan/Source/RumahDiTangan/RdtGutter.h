#pragma once

#include "CoreMinimal.h"
#include "RdtGutterRules.h"
#include "RdtPlace.h"
#include "RdtGutter.generated.h"

class UAudioComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Tebing malam dengan talang air Kakek. Dibuat hanya kalau bagiannya dimainkan, jauh dari halaman. Aturannya di FGutterSim, sosoknya di sini. */
UCLASS()
class RUMAHDITANGAN_API ARdtGutter : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtGutter();

	static ARdtGutter* Find(const UWorld* World);
	static ARdtGutter* Build(UWorld* World);

	/** Tempat Damar berdiri di mulut talang, dan di halaman sebelum masuk. Kaki, di dunia. */
	static FVector GetMouth();
	/** Damar meluncur sambil duduk, jadi rumahnya sekian cm lebih rendah daripada waktu ia berdiri. Celah, tiang, dan dudukannya ikut turun. */
	static constexpr double Seat = 36.0;
	static FVector GetYard();
	/** Lampu yang kelihatan dari tebing, di dunia. */
	static const FVector Tree;
	static const FVector Mill;
	static const FVector Hall;
	/** Mata Kirana di jendela bundar loteng, dilihat dari luar. */
	static FTransform GetEye(const class UHouseStateSubsystem& House);
	/** Lampu yang sedang di tengah pandangannya, atau -1. */
	static int32 GetLamp(const class UHouseStateSubsystem& House);
	/** Tinggi tanah tebing di bawah titik ini. */
	double GetGround(const FVector& Above) const;
	/** Sedang jatuh: tempat badannya, dan putarannya 0 sampai 1. */
	FVector GetTumble(double& Turn) const;
	/** Tempat berdiri sesudah sampai di lembah. */
	FVector GetValley() const;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cliff;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Hooks;
	/** Cahaya jendela rumah yang jatuh ke talang di depannya. */
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Beam;
	/** Pantulan hangat di punggung Damar, supaya ia tidak jadi bayangan hitam. */
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Fill;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> SlideSound;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindSound;

	/** Semak tempat mereka mendarat, dipindahkan ke tempat yang paling landai di sekitar jatuhnya. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Bush;
	FVector Landing = FVector::ZeroVector;
	bool bLands = false, bRustled = false;
	double Spray = 0.0;
	void FindLanding();

	/** Yang dilewati di pinggir jalur: bekas-bekas Kakek, pohon gagak, layangan Ucup, kunang-kunang. Kelihatan juga dari jendela Kirana. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Blades;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Flies;
	TArray<FVector> Swarms;
	/** Sepasang mata di semak. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Watcher;
	void Dress();
	/** Tanah yang cukup landai di satu sisi jalur, dan tidak di bawah talang lain. */
	TOptional<FVector> FindLedge(int32 Leg, double S, double Side, double Least) const;
};
