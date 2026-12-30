#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtPuffs.generated.h"

class UInstancedStaticMeshComponent;

/** Kepulan debu dan percikan air: bola kecil yang terlempar lalu mengecil sampai hilang. */
UCLASS()
class RUMAHDITANGAN_API ARdtPuffs : public AActor
{
	GENERATED_BODY()

public:
	ARdtPuffs();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static void Dust(const UWorld* World, const FVector& Center, const FVector& Spread, int32 Count, float Size, float Speed);
	static void Splash(const UWorld* World, const FVector& Center, float Spread, int32 Count, float Size, float Speed);

	/** Uap putih yang naik dan melebar. */
	static void Steam(const UWorld* World, const FVector& Center, int32 Count, float Size);
	/** Batu kecil rontok dari atas, memantul di kepala, lalu menggelinding di lantai. */
	static void Stones(const UWorld* World, const FVector& Head, double Ceiling, double Floor, int32 Count);

private:
	struct FPuff
	{
		FVector Pos, Vel;
		float Size, Age, Life;
		/** Tinggi kepala dan lantai untuk batu. */
		double Head = 0.0, Floor = 0.0;
		bool bBounced = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Shapes[4];

	TArray<FPuff> Puffs[4];

	static ARdtPuffs* Find(const UWorld* World);
};
