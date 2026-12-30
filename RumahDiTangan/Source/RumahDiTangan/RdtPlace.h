#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtPlace.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Dasar tempat-tempat perjalanan malam: dibuat hanya kalau bagiannya dimainkan, bukan disimpan di level. Berisi cara menaruh benda, dinding, dan lampu, serta lampu-lampu jauh yang sama dilihat dari mana pun. */
UCLASS(Abstract, NotPlaceable)
class RUMAHDITANGAN_API ARdtPlace : public AActor
{
	GENERATED_BODY()

public:
	ARdtPlace();
	virtual void Tick(float DeltaTime) override;

	/** Lampu yang kelihatan dari halaman, terhadap permukaan halamannya. */
	static const FVector TreeOff;
	static const FVector MillOff;
	static const FVector HallOff;
	/** Dusun di bukit lain dengan lampu rumah dan jalan setapaknya. Tidak pernah didatangi, tetapi malamnya jadi berpenghuni ke semua arah. */
	void Hamlet(const FVector& Top, double Facing, int32 Homes, int32 Seed, bool bMast);
	/** Lampu merah di menara pemancar, berkedip pelan. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Beacons;

	/** Menyembunyikan seluruh tempatnya sesudah ditinggalkan. Salinannya di jendela ikut hilang. */
	virtual void Leave();

protected:
	/** Titik nol tempat ini di dunia. */
	FVector Origin = FVector::ZeroVector;

	UStaticMeshComponent* Put(const TCHAR* Mesh, const FTransform& Spot, bool bMoves = false);
	/** Banyak benda yang sama. Titik nol komponennya di Origin, karena letak sejauh 4 km dari nol membuat tumbuhannya bergetar. */
	UInstancedStaticMeshComponent* PutMany(const TCHAR* Mesh, const TArray<FTransform>& Spots, bool bShadow = true);
	/** Dinding yang tidak kelihatan. Center terhadap Origin. */
	UBoxComponent* Wall(const FVector& Center, const FVector& Half, const FRotator& Turn = FRotator::ZeroRotator, bool bSolid = false);
	/** Bulatan cahaya lembut yang tidak menerangi apa-apa: kunang-kunang, silau lampu. Menghadap ke atas. */
	UStaticMeshComponent* Soft(const FLinearColor& Color);
	UPointLightComponent* Glow(const FVector& Spot, const FLinearColor& Color, float Power, float Reach);
	/** Pohon baikan, kincir, balai, dan gunung, dilihat dari halaman yang permukaannya di Yard. */
	void FarLights(const FVector& Yard, bool bMill = true);

	static const FLinearColor Candle;
	static const FLinearColor White;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Flicker;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Screen;

private:
	/** Dua angkot yang naik turun jalan atas, kelihatan dari semua tempat malam. Tiap angkot satu cahaya dan sepasang lampu depan. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> CarGlow;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> CarLamps;
	FVector RoadHome = FVector::ZeroVector;
};
