#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OutsideView.generated.h"

class ACameraActor;
class UMaterialInstanceDynamic;

/**
 * Dunia Luar sebagaimana terlihat dari jendela rumah: salinan halaman dan Damar yang membesar saat rumah mengecil,
 * dan ikut miring saat rumah dimiringkan. Hanya terlihat oleh Kirana.
 */
UCLASS()
class RUMAHDITANGAN_API AOutsideView : public AActor
{
	GENERATED_BODY()

public:
	AOutsideView();
	virtual void Tick(float DeltaTime) override;

	/** Tempat wajah raksasa Damar, dilihat dari dalam rumah. */
	static FVector GetFace(const class UHouseStateSubsystem& House);

	/** Titik tengah antara dua jendela depan sebelah kiri, dihitung dari tengah ruangan. Lihat WIN di Tools/buat_model.py. */
	static const FVector Windows;

	/** Kamera adegan untuk layar Kirana yang ikut melihat pemandangan ini. Kosong sebelum pemandangannya siap. */
	static class ACameraActor* FindEye(UWorld* World);

	/** Benda bertanda Luar yang baru dibuat di tengah permainan ikut terlihat dari jendela. */
	static void Join(AActor& Actor);

private:
	/** Sedang diperlihatkan ke Damar, bukan ke Kirana. */
	bool bLent = false;
	/** Letak anak-anaknya sama dengan letak benda asli di dunia Luar. */
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> GiantDamar;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GiantHair;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> Outside;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Originals;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Copies;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> SceneEye;

	/** Cahaya jendela rumahnya sendiri, jatuh ke luar. Tanpa ini yang lewat di malam hari cuma hitam. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USpotLightComponent>> Panes;

	bool bReady = false;
	bool bClose = false;
	/** Menempelkan kedua mata raksasa ke dua jendela depan, tegak lurus ke dalam ruangan. */
	void PressFace(const class ADamarCharacter& Damar);
	bool bShown = true;

	void Copy();
	void Include(AActor& Actor);
	void Prepare(UPrimitiveComponent& Part) const;
};
