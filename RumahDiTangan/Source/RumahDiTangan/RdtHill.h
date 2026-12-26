#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtHill.generated.h"

class UInstancedStaticMeshComponent;

/** Puncak bukit dengan pohon baikan Kakek, tujuan seluruh permainan.
 *  Lampion di sepanjang jalannya menyala satu demi satu setiap kali Damar dan Kirana akur, jadi dari jauh terlihat sudah sampai mana. */
UCLASS()
class RUMAHDITANGAN_API ARdtHill : public AActor
{
	GENERATED_BODY()

public:
	ARdtHill();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Gantungan lampion di tiang-tiang jalan, urut dari gerbang ke puncak, lalu yang di pohonnya. Diisi oleh level.py. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bukit")
	TArray<FVector> PathHooks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bukit")
	TArray<FVector> TreeHooks;

	/** Lampion yang menyala untuk tiap bab yang selesai. */
	static constexpr int32 PerChapter = 2;

	static ARdtHill* Find(const UWorld* World);
	/** Banyaknya lampion yang menyala, dihitung dari yang paling dekat gerbang. Lampion di pohon menyala paling akhir. */
	void SetLit(int32 Count);
	int32 GetLit() const { return Lit; }
	int32 GetCount() const { return PathHooks.Num() + TreeHooks.Num(); }

private:
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Lanterns[2];
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Leaves;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Birds;

	int32 Lit = 0;
	double Time = 0.0;
	bool bPlaced = false;
	/** Umur nyala tiap lampion, untuk kedip kecil saat baru menyala. */
	TArray<double> Ages;

	void Place();
};
