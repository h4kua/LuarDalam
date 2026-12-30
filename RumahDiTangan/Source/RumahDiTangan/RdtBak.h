#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtBak.generated.h"

class AStaticMeshActor;
class UAudioComponent;
class UBoxComponent;
class UHouseStateSubsystem;
class UPointLightComponent;
class USpotLightComponent;

/** Tangga Air peninggalan Kakek: tiga bak batu bertingkat, pintu papan, engkol, dan rakit gedebok yang memuat rumahnya. Bentuknya Tools/buat_bak.py, aturannya FBakSim. */
UCLASS()
class RUMAHDITANGAN_API ARdtBak : public ARdtPlace
{
	GENERATED_BODY()

public:
	static ARdtBak* Find(const UWorld* World);
	static ARdtBak* Build(UWorld* World);
	/** Dari cm tempat ini ke dunia. */
	static FVector At(double X, double Y, double Z);
	/** Tinggi tepi bak di X ini. */
	static double Bank(double X);
	/** Kaki engkol pintu ini, dan tempat berdiri pemutarnya. */
	static FVector GetCrank(int32 Gate);
	static FVector GetStand(int32 Gate);
	/** Engkol yang terjangkau dari telapak kaki ini (cm tempat), atau -1. */
	static int32 GetCrankNear(const FVector& Feet);
	/** Tempat Damar mulai, dan tempat ia dikembalikan kalau celaka. */
	static FVector GetStart(int32 Chamber);
	/** Pintu kucing di dinding belakang ruang bawah, cm rumah. */
	static const FVector Flap;

	ARdtBak();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Leave() override;

	/** Rumahnya bisa ditaruh di rakit dari sini, talinya bisa diambil, atau rumahnya bisa diangkat lagi. */
	bool CanLoad(const FVector& Damar) const;
	bool CanTakeRope(const FVector& Damar) const;
	bool CanLift(const FVector& Damar) const;
	void Load();
	/** Yang bisa dipakai Kirana dari tempatnya berdiri. Kosong kalau tidak ada. */
	enum class EUse : uint8 { None, Scoop, Fill, Pull };
	EUse FindUse() const;
	TOptional<FVector> Use();

	/** Gagang engkol, di tengah dua tangan. */
	FVector GetHandle(int32 Gate) const;
	/** Sudut engkolnya dalam radian. */
	double GetSpin(int32 Gate) const { return Spin[Gate]; }
	FVector GetRing() const;
	/** Tempat rumahnya duduk di rakit sekarang. */
	FTransform GetSeat() const;
	/** Tali di tangan Damar: genggamannya, lalu bahunya. Diisi tiap gambar selama ditarik. */
	TOptional<TPair<FVector, FVector>> Held;
	/** Tali di tangan Kirana, di ruang bawah. */
	TOptional<FVector> Pulled;
	/** Gayung di tangan Kirana, di ruang bawah. */
	TOptional<FTransform> Ladle;
	/** Detik sejak Kirana mulai mengayun gayungnya. Kurang dari nol: mengambil dari luar. */
	double Swing = 10.0;
	bool bSwingIn = false;

private:
	void Dress();
	void Move(float DeltaTime);
	void Pour(float DeltaTime);
	void Ropes(float DeltaTime);
	void Line(int32 Index, const FVector& A, const FVector& B, double Thick);
	void Show(TObjectPtr<UStaticMeshComponent>& Part, bool bShow);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Doors;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Drums;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Waters;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Lines;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Tops;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Raft;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Fall;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Leaf;
	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Dipper;
	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Frame;
	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Door;
	UPROPERTY(Transient)
	TArray<TObjectPtr<AStaticMeshActor>> Twine;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Fill;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PourSound;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CrankSound;

	double Spin[4] = {}, Was[4] = {}, Up[4] = {};
	bool bDressed = false;
	double Side = 86.0, Landed = -1.0, Foam = 0.0, Bobs = 0.0, Dip = 0.0, FlapTurn = 0.0;
};
