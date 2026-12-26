#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "HouseProp.generated.h"

class ACharacter;

/** Kelas berat: pemain belajar "sendok dulu, kursi kemudian, lemari terakhir". */
UENUM(BlueprintType)
enum class EHouseWeight : uint8
{
	Ringan,
	Sedang,
	Berat
};

/** Memberi benda fisika gravitasi ruangan Dalam, dan gesekan sesuai kelas beratnya. */
UCLASS(ClassGroup = (Rumah), meta = (BlueprintSpawnableComponent))
class RUMAHDITANGAN_API UHouseGravityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHouseGravityComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rumah")
	EHouseWeight Weight = EHouseWeight::Ringan;

	/** Tempat bendanya, supaya jatuhnya cocok: di ruangan miring, di ruangan raksasa, atau di halaman. */
	enum class EPlace : uint8
	{
		Room,
		Upstairs,
		Giant,
		Yard
	};
	static EPlace GetPlace(const FVector& Spot);
	/** Benda di ruangan utama Kirana, yang punya kembaran mungil di rumah yang digendong Damar. */
	bool IsInRoom() const { return GetPlace(GetOwner()->GetActorLocation()) == EPlace::Room; }

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Kaki Kirana menendang benda ringan. Benda itu tidak bisa menahan atau membawanya. */
	void Kick(const ACharacter& Person);

	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> Body;

	EPlace Place = EPlace::Room;
	FVector Home = FVector::ZeroVector, SeenJolt = FVector::ZeroVector;
	FVector2D LastTilt = FVector2D::ZeroVector;

	/** Bunyi benturan, menurut bahan bendanya. */
	void Knock();
	const TCHAR* Noise = nullptr;
	FVector LastVelocity = FVector::ZeroVector;
	double LastKnock = 0.0;
};

/** Hiasan yang bebas berantakan. */
UCLASS()
class RUMAHDITANGAN_API AHouseProp : public AActor
{
	GENERATED_BODY()

public:
	AHouseProp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UHouseGravityComponent> HouseGravity;
};
