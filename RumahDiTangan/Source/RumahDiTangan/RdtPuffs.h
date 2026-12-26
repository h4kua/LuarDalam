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

private:
	struct FPuff
	{
		FVector Pos, Vel;
		float Size, Age, Life;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Shapes[2];

	TArray<FPuff> Puffs[2];

	static ARdtPuffs* Find(const UWorld* World);
};
