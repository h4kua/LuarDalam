#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "RdtInput.h"
#include "RdtPlayerController.generated.h"

/** Semua kamera dirancang di layar 16:9. Di layar yang lebih sempit sudutnya dilebarkan, supaya sisi kiri dan kanannya tidak terpotong. */
UCLASS()
class RUMAHDITANGAN_API ARdtCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	virtual void ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
};

/**
 * Membaca tombol langsung, tanpa aset masukan, karena tata tombol masih akan sering berubah.
 * Papan ketik selalu milik pemain pertama, jadi pemain kedua membaca bagiannya dari sana.
 */
UCLASS()
class RUMAHDITANGAN_API ARdtPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARdtPlayerController();
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Kecepatan kamera dari pengaturan. 1 = bawaan. */
	static float LookScale;
	/** 1, atau -1 kalau atas dan bawah kamera dibalik. */
	static float LookRise;

private:
	FRdtInput ReadDamar(const APlayerController& Keyboard, const ARdtPlayerController* Pad, float DeltaTime);
	FRdtInput ReadKirana(const APlayerController& Keyboard, const ARdtPlayerController* Pad, float DeltaTime) const;
	/** Miring yang sedang ditarik dengan mouse selagi klik kanan ditahan. Kembali nol begitu dilepas. */
	FVector2D MouseTilt = FVector2D::ZeroVector;
	/** Detik sejak pemain terakhir memutar kameranya sendiri. */
	double SinceLook = 10.0;
	/** Menu dengan papan ketik, stik, atau tetikus. */
	void DriveMenu(class ARdtGameMode& Game);
	void ShowMouse(bool bShow);
	FVector2D LastMouse = FVector2D::ZeroVector;
	/** Mencatat alat mana yang baru disentuh, supaya nama tombol di layar ikut berganti. */
	void NoteDevice(bool bDamar, const APlayerController& Keyboard, const ARdtPlayerController* Pad) const;
	FVector2D ReadStick(const FKey& X, const FKey& Y) const;
	/** Tombol stik untuk satu tugas. Pelatuk juga dibaca sebagai sumbu, karena tidak semua stik mengirimnya sebagai tombol. */
	bool IsHeld(const FKey& Key) const;
	/** Klik mouse ikut bekerja selama tidak dipasang untuk tugas lain. */
	static bool IsFree(const FKey& Key);
	/** Tombol cadangan yang ikut bekerja selama pemain tidak memakainya untuk tugas lain. */
	bool IsSpare(const FKey& Key, bool bDamar) const;
};
