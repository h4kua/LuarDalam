#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtLife.generated.h"

class UInstancedStaticMeshComponent;
class UHouseStateSubsystem;

/** Yang membuat tempatnya terasa hidup: kupu-kupu, daun yang gugur, debu di cahaya, dan angin yang menggerakkan semuanya.
 *  Selalu di sekitar pemain saja, sekitar seratus keping, jadi tidak membebani. */
UCLASS()
class RUMAHDITANGAN_API ARdtLife : public AActor
{
	GENERATED_BODY()

public:
	ARdtLife();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Memulai satu embusan angin. */
	static void Gust(const UWorld* World);
	/** Kencangnya angin sekarang, 0 tenang sampai 1 embusan penuh. */
	static double GetWind(const UWorld* World);

private:
	struct FButterfly
	{
		FVector Pos, Vel, Goal;
		double Wait = 0.0, Beat = 0.0, Size = 1.0;
	};
	struct FLeaf
	{
		FVector Pos, Vel;
		FRotator Turn, Spin;
		double Age = 0.0, Down = -1.0, Size = 1.0, Phase = 0.0;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Wings;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Leaves;
	/** Debu di ruangan terang, dan bintik bercahaya di tempat gelap. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Motes[2];

	TArray<FButterfly> Butterflies;
	TArray<FLeaf> Falling;
	TArray<FVector4> Specks;
	double Time = 0.0, GustAge = 100.0;

	void TickButterflies(const FVector& Damar, double Dt);
	void TickLeaves(const FVector& Damar, double Dt);
	void TickMotes(const UHouseStateSubsystem& House);
	static ARdtLife* Find(const UWorld* World);
};
