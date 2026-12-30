#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RdtJago.generated.h"

class ACharacter;
class UStaticMeshComponent;

/** Pak Jago yang terlihat oleh satu pemain. Ia tinggal di atap, tempat luar dan dalam bertemu, karena itu ia bisa ada di
 *  kedua dunia sekaligus: di sisi Damar ia melompat turun dari atap yang dipanggulnya sambil membesar, di sisi Kirana ia turun ke dekatnya.
 *  Badannya tersusun dari bagian seng yang bersendi, digerakkan langsung di sini tanpa rangka. Letak sendinya sama dengan Tools/buat_jago.py. */
UCLASS()
class RUMAHDITANGAN_API ARdtJago : public AActor
{
	GENERATED_BODY()

public:
	ARdtJago();
	virtual void BeginPlay() override;

	struct FWish
	{
		/** Teman bicaranya. */
		const ACharacter* Person = nullptr;
		/** Arah kamera temannya. */
		FVector Eye = FVector::ZeroVector;
		FRotator View = FRotator::ZeroRotator;
		/** Sarangnya di atap. Kosong berarti ia datang dan pergi dari atas. */
		TOptional<FTransform> Nest;
		/** Tempat tetap, misalnya di luar jendela raksasa. Kalau diisi, ia muncul di situ dan tidak melompat-lompat. */
		TOptional<FTransform> Window;
		/** Tinggi langit-langit di atas telapak kaki temannya. */
		double Ceiling = 1e6;
		bool bTalks = false;
		/** Paruhnya terbuka menurut suaranya. */
		TOptional<bool> bOpen;
		/** Boleh turun ke dekat temannya. */
		bool bFree = true;
		/** Atap tempat sarangnya sedang dilepas untuk diintip. */
		bool bRoofless = false;
		TCHAR Mood = TEXT(' ');
	};

	void Move(const FWish& Wish, double Dt);
	/** Sedang berdiri di dekat temannya, bukan di sarang dan bukan di udara. */
	bool IsBeside() const { return State == EState::Stand || State == EState::Hover; }
	bool IsHome() const { return State == EState::Home; }
	FVector GetHead() const;

private:
	enum class EState : uint8 { Home, Leap, Stand, Hover };

	UStaticMeshComponent* Add(const TCHAR* Name, const TCHAR* Mesh, USceneComponent* Parent, const FVector& At);
	/** Mencari pijakan yang rata, lapang, dan terlihat kamera di sekitar temannya. */
	bool FindSpot(const FWish& Wish, FVector& Spot) const;
	void LeapTo(const FVector& Spot, double SizeAfter, bool bHome, bool bGround);
	void Pose(const FWish& Wish, double Dt);

	TArray<TPair<UStaticMeshComponent*, FString>> Wanted;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Tail;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lids;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Jaw;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wings[2];
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Legs[2];

	EState State = EState::Home;
	FVector Spot = FVector::ZeroVector, From = FVector::ZeroVector, To = FVector::ZeroVector, Drift = FVector::ZeroVector;
	double Size = 1.0, SizeFrom = 1.0, SizeTo = 1.0;
	double LeapTime = 0.0, LeapLong = 1.0, LeapHigh = 0.0;
	bool bGoesHome = false, bLandsHard = true;
	double Yaw = 0.0, Clock = 0.0, Stay = 0.0, Rest = 0.0, Lost = 0.0;
	double Gape = 0.0;
	double Talk = 0.0, Flap = 0.0, Spread = 0.0, SpreadSpeed = 0.0, Squash = 0.0, SquashSpeed = 0.0, Tuck = 0.0;
	double LookYaw = 0.0, LookPitch = 0.0, AimYaw = 0.0, AimPitch = 0.0, LookWait = 0.0, Blink = 2.0, Peck = -1.0, PeckWait = 4.0, Step = 1.0, Gesture = 0.0, FlapSound = 0.0;
	TCHAR LastMood = TEXT(' ');
	bool bTalked = false;
};
