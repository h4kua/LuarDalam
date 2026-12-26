#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtScatter.generated.h"

class UInstancedStaticMeshComponent;

/** Satu macam tanaman atau batu yang ditebar banyak sekaligus. Diisi oleh skrip penyusun level. */
UCLASS()
class RUMAHDITANGAN_API ARdtScatter : public AActor
{
	GENERATED_BODY()

public:
	ARdtScatter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Halaman")
	TObjectPtr<UInstancedStaticMeshComponent> Parts;
};
