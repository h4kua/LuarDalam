#pragma once

#include "CoreMinimal.h"
#include "RdtPlace.h"
#include "RdtLantai.generated.h"

class UAudioComponent;
class UBoxComponent;

/** Lantai atas yang lapuk: lorong-lorongnya, perabot yang meluncur, dan genteng yang rontok. Aturannya di FLantaiSim, bentuknya di Tools/buat_lantai.py. */
UCLASS()
class RUMAHDITANGAN_API ARdtLantai : public ARdtPlace
{
	GENERATED_BODY()

public:
	ARdtLantai();
	static ARdtLantai* Find(const UWorld* World);
	static ARdtLantai* Build(UWorld* World);
	static FVector At(const FVector& Spot);
	/** Yang harus kelihatan juga di rumah mungil yang dipegang Damar. */
	TArray<UStaticMeshComponent*> GetShown() const;
	/** Pintu ke ruang tangga sudah bisa dipakai dari sini. */
	static bool IsAtDoor(const FVector& Feet);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void Dress();
	void Knock(int32 Thing);
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Room;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Shapes;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Bodies;
	/** Yang menggantung di kasau ikut mencari tegak. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Swings;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Wheels;
	FVector2D Swing = FVector2D::ZeroVector, SwingSpeed = FVector2D::ZeroVector;
	double DripWait = 0.0, ShardWait = -1.0, Bounce = 0.0, BounceSpeed = 0.0;
	int32 WasStand = -1;
};
