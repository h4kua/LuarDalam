#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WaterGate.generated.h"

/** Gerbang kebun yang digerakkan kincir air, dan kucing yang tidur di baliknya. */
UCLASS()
class RUMAHDITANGAN_API AWaterGate : public AActor
{
	GENERATED_BODY()

public:
	AWaterGate();

	/** Poros kincir relatif terhadap tengah gerbang. */
	static const FVector WheelOffset;

	/** Oyen membuka mata di akhir babak. */
	bool bCatAwake = false;
	/** Oyen sudah bangkit dan mengejar. Badannya kini milik ARdtGarden. */
	bool bCatGone = false;

	/** Apakah air yang jatuh di titik ini mengenai kincir. */
	bool Catches(const FVector& Point) const;
	/** Laju kincir, derajat per detik. */
	double GetSpeed() const { return Speed; }
	FVector GetWheelLocation() const { return GetActorTransform().TransformPosition(WheelOffset); }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Stand;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeftLeaf;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RightLeaf;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cat;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CatEyes;

	/** Bilah yang hilang, terbang dari tangan Damar ke tempatnya saat dipasang. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Blades[3];
	double InstallTime = 0.0;
	FVector InstallFrom = FVector::ZeroVector;
	void ShowBlades(float DeltaTime);
	/** Di adegan pembuka ketiga bilahnya masih terpasang, lalu rontok dan terbang ke lembah. */
	void BlowBlades();

	double Angle = 0.0;
	double Speed = 0.0;
	double Opened = 0.0;
};
