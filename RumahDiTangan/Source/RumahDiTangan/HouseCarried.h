#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HouseCarried.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Rumah Nenek di dunia Luar: mula-mula sebesar rumah, lalu menyusut sebesar koper. Isinya meniru ruangan asli. */
UCLASS()
class RUMAHDITANGAN_API AHouseCarried : public AActor
{
	GENERATED_BODY()

public:
	AHouseCarried();

	/** Semua bagian rumah menempel di sini, dan hanya bagian ini yang ikut miring dan mengecil. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<USceneComponent> Tilted;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Room;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Shell;

	/** Atap dan dinding depan, disembunyikan saat Damar mengintip isinya. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Cover;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Windows;

	/** Jendela di dinding depan, ikut disembunyikan bersama Cover. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> FrontWindows;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> Beams;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> MiniCabinet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> MiniKitchen;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> MiniDecor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<UStaticMeshComponent> MiniTin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rumah")
	TObjectPtr<USkeletalMeshComponent> MiniKirana;

	/** Membuat kembaran mungil untuk benda bergerak di ruangan Kirana. */
	void AddTwin(UStaticMeshComponent* Source);

	void AttachToCarrier(AActor* Carrier, bool bInstant);
	/** Turun dari kepala Damar dan duduk di sini. */
	void Park(const FTransform& Where);
	/** Kembali ke tanahnya sendiri di halaman. */
	void GoHome();
	/** Atapnya bisa diinjak: tubuh kasarnya hanya setinggi dinding, dan bidang atapnya dari ARdtNight. */
	void OpenRoof(bool bOpen);
	/** Tambalan di atapnya bertambah sesuai banyaknya celaka. */
	void ShowScars(int32 Count);
	int32 GetPatches() const { return Patches.Num(); }
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Patches;
	/** Menggantung di lori gua atau duduk di rakit: tempatnya ditentukan oleh yang membawanya, setiap bingkai. */
	void Hang(const FTransform& Where, const FQuat& Lean);

	/** 0 = dijunjung di atas kepala saat berjalan, 1 = dipegang di depan dada saat dimiringkan. */
	void SetHoldAlpha(float Alpha) { HoldAlpha = Alpha; }
	FTransform GetTilted() const { return Tilted->GetComponentTransform(); }

	/** Jendela depan dibuka lebar: gambar kacanya hilang dan ruangan sungguhannya terlihat. Dipakai layar judul. */
	bool bAiring = false;

	/** Letak rumah di depan dada, relatif terhadap pembawanya. */
	static const FVector ChestOffset;

	/** Dasar pondasi di ruang rumah, dalam ukuran asli. */
	static constexpr double Foundation = -300.0;

	/** Tempat air dari jendela dapur jatuh. */
	FVector GetPourPoint() const;

	/** Tempat tangan memegang: kiri lalu kanan pembawanya. */
	FVector GetGrip(bool bRight) const;

	/** Letak Kirana mungil di dunia Luar. */
	FVector GetMiniKiranaLocation() const;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	/** Arah rumah terhadap Damar, derajat. */
	float Facing = 90.0f;
	struct FTwin
	{
		TWeakObjectPtr<UStaticMeshComponent> Source;
		TWeakObjectPtr<UStaticMeshComponent> Copy;
	};
	TArray<FTwin> Twins;
	/** Lantai atas yang lapuk, dilihat dari luar waktu dinding depannya dibuka. */
	TArray<FTwin> UpperTwins;
	/** Tinggi lantai atasnya di rumah mungil. Diturunkan dari tinggi aslinya supaya muat di dalam dindingnya. */
	static constexpr double UpperLift = 60.0;
	void ShowUpper();
	/** Panci dan bantal milik Kirana mungil. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MiniGear;
	/** Sanggul Kirana mungil: kepalanya di tempat lain, jadi bahannya terpisah. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MiniHair;
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> Blocker;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> MiniWater;
	/** Lampu ruang tengahnya, menyala waktu dinding depannya terbuka di luar kamera intip. */
	UPROPERTY(Transient)
	TObjectPtr<class UPointLightComponent> Inside;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Stream;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Marker;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WindowMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MarkerMaterial;

	FTransform Home;
	/** Tempat rumah ditaruh. Kosong berarti di tangan Damar atau di tempat asalnya. */
	TOptional<FTransform> Rest;
	FTransform LiftFrom;
	bool bHangs = false;
	float Lift = 1.0f;
	float HoldAlpha = 0.0f;
	float Glow = 0.0f;
	double SplashTime = 0.0;

	FVector GetSill() const;
	FVector GetOutward() const;
	void Place(float DeltaTime);
	/** Lepas dari yang membawanya. */
	void Release();
	void ShowKirana();
	void ShowWater(float DeltaTime);
};
