#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtBalai.generated.h"

class UHouseStateSubsystem;
class UInstancedStaticMeshComponent;
class USkeletalMeshComponent;
class USpotLightComponent;

/** Halaman balai waktu matahari terbit: tratag yang ambruk, proyektor yang masih menyala, dan layar tempat bayangan Kirana jadi raksasa. Aturannya di FBalaiSim. */
UCLASS()
class RUMAHDITANGAN_API ARdtBalai : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtBalai();
	static ARdtBalai* Find(const UWorld* World);
	static ARdtBalai* Build(UWorld* World);
	static FVector At(const FVector& Here);

	/** Tempat rumahnya ditaruh di meja, di depan proyektor. */
	static FTransform GetSeat();
	static const FVector Table;
	/** Tempat Damar berdiri waktu mengangkat tiang ke sekian. */
	static FVector GetPoleStand(int32 Pole);
	/** Tiang yang terjangkau dari sini, atau -1. */
	static int32 GetPoleNear(const FVector& Feet);
	/** Titik yang dipegang di tiang itu, di dunia, dan arah batangnya. */
	FVector GetGrip(int32 Pole, FVector& Bar) const;
	/** Mata Kirana di jendela: seluruh layarnya, tratagnya, dan Damar. */
	static FTransform GetView();
	/** Tengah bayangannya di layar, di dunia. */
	static FVector GetShade(const UHouseStateSubsystem& House);
	/** Terpalnya sudah tegak semua: dipakai adegan penutupnya. */
	void Raise();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Tarps;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Poles;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Kids;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> People;
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Shade;
	/** Panci di kepala bayangannya. */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ShadeHat;

	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> Dark;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cat;
	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lens;
	double Shown[3] = {0.0, 0.0, 0.0};
	/** Olengnya tiap tiang ke kanan Damar, -1 sampai 1. */
	double Leaning[3] = {0.0, 0.0, 0.0};
	TArray<double> Steps, Yaws, Out;
	bool bRaised = false;
	/** Tepi depan terpal ke sekian, terhadap titik nolnya. */
	FVector GetEdge(int32 Pole) const;
	FTransform GetPole(int32 Pole) const;
	void Dress();
};
