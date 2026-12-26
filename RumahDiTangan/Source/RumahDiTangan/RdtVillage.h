#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtVillage.generated.h"

class UInstancedStaticMeshComponent;

/** Kampung Lereng Jingga di luar pagar: asap dapur, layang-layang, baling-baling sawah, kerbau yang merumput, bangau, dan warga yang menari di balai.
 *  Hanya pemandangan. Letaknya diisi oleh village() di level.py. */
UCLASS()
class RUMAHDITANGAN_API ARdtVillage : public AActor
{
	GENERATED_BODY()

public:
	ARdtVillage();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Mulut cerobong. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kampung")
	TArray<FVector> Chimneys;
	/** Poros baling-baling bambu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kampung")
	TArray<FVector> Mills;
	/** Telapak kaki anak yang memegang benang layang-layang. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kampung")
	TArray<FVector> Flyers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kampung")
	TArray<FTransform> Buffaloes;
	/** Tengah lingkaran tarian di pelataran balai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kampung")
	FVector Dance = FVector::ZeroVector;

	/** Letak layang-layang saat ini, dihitung dari benang yang tegang ditiup angin. */
	static FVector KiteAt(const FVector& Hand, int32 Index, double Time, double Wind);

private:
	enum EPart : uint8 { Smoke, Mill, KiteA, KiteB, Thread, Buffalo, Head, FolkA, FolkB, FolkC, Heron, PartCount };

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Parts[PartCount];

	double Time = 0.0, Spin = 0.0;
	/** Warga berhenti menari dan melongo saat Damar pertama kali masuk kampung membawa rumah. Langkah tarinya menunggu. */
	double Steps = 0.0, Gawk = 0.0, Stare = 0.0;
	bool bGawked = false;
	FVector Guest = FVector::ZeroVector;

	void Place(double Dt);
	void Put(EPart Part, const TArray<FTransform>& Places);
};
