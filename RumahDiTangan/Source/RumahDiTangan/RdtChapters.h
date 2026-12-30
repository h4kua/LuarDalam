#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "HouseStateSubsystem.h"
#include "RdtChapters.generated.h"

class UWorld;

/** Cahaya dan cuaca satu bab. Diterapkan ke lampu yang sudah ada di level, jadi tidak menambah beban. */
struct FRdtAir
{
	/** Derajat matahari di atas cakrawala, dan arahnya. */
	double SunHeight = 25.0, SunTurn = 57.0;
	float SunPower = 9.0f, Kelvin = 4900.0f, Sky = 1.7f, Fog = 0.006f;
	FLinearColor Haze = FLinearColor(0.9f, 0.45f, 0.16f);
	FLinearColor Tint = FLinearColor::White;
	float Bias = 0.15f;

	static FRdtAir Mix(const FRdtAir& A, const FRdtAir& B, double Alpha);
	void Apply(const UWorld& World) const;
};

/** Satu halaman di album Nenek. Rancangan lengkapnya di docs/rancangan-rumah-di-tangan.md bagian 5. */
struct FRdtChapter
{
	const TCHAR* Title;
	/** Ruangan pemain Dalam, lalu dunia pemain Luar. */
	const TCHAR* Room;
	const TCHAR* World;
	/** Cara main baru yang hanya ada di bab ini. */
	const TCHAR* Toy;
	/** Yang berubah di antara kedua saudara. */
	const TCHAR* Heart;
	/** Tujuan bab ini, dalam satu kalimat yang bisa dikerjakan. */
	const TCHAR* Goal;
	FRdtAir Air;

	/** Tujuan seluruh permainan. Selalu terlihat saat jeda, supaya tidak ada yang lupa sedang ke mana. */
	static const TCHAR* const End;

	static const TArray<FRdtChapter>& All();
};

/** Titik simpan: awal sebuah bagian cerita. */
struct FRdtPart
{
	EStoryBeat Beat;
	/** Nama di berkas simpan, di alamat level, dan di baris perintah -RdtMulai=. */
	const TCHAR* Key;
	const TCHAR* Title;
	int32 Chapter;

	static const TArray<FRdtPart>& All();
	/** Nama yang tidak dikenal berarti awal Bab 1. */
	static const FRdtPart& Find(const FString& Key);
	/** Kosong kalau bagian cerita itu bukan titik simpan. */
	static const FRdtPart* At(EStoryBeat Beat);
};

/** Kemajuan dan pengaturan pemain, disimpan di Saved/SaveGames. */
UCLASS()
class RUMAHDITANGAN_API URdtProgress : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bab tertinggi yang sudah terbuka. */
	UPROPERTY()
	int32 Open = 0;

	/** Waktu terbaik tiap bab dalam detik. Nol berarti belum pernah selesai. */
	UPROPERTY()
	TArray<float> Best;

	/** Titik simpan terakhir, lihat FRdtPart::Key. Kosong kalau belum pernah main atau babnya sudah tamat. */
	UPROPERTY()
	FString Part;

	/** Titik simpan ceritanya, terpisah dari Bab 1 yang lama. */
	UPROPERTY()
	FString NightPart;
	/** Tahap terakhir di Tempuran. */
	UPROPERTY()
	int32 NightRest = 0;

	/** Banyaknya celaka sejak ceritanya dimulai. Rumahnya makin banyak tambalannya. */
	UPROPERTY()
	int32 Scars = 0;

	/** Pengaturan: 0 sampai 10. */
	UPROPERTY()
	int32 Volume = 8;
	UPROPERTY()
	int32 Music = 7;
	UPROPERTY()
	int32 LookSpeed = 5;
	/** Kamera Kirana ikut miring bersama rumahnya. */
	UPROPERTY()
	bool bFollow = true;
	/** 0 menyesuaikan sendiri, 1 ringan, 2 sedang, 3 selalu bagus. */
	UPROPERTY()
	int32 Quality = 0;
	/** Batas gambar per detik: 0 tanpa batas, 1 = 30, 2 = 60, 3 = 120. */
	UPROPERTY()
	int32 FrameCap = 0;
	UPROPERTY()
	int32 Bright = 5;
	/** Mendorong stik ke atas berarti melihat ke bawah. */
	UPROPERTY()
	bool bInvert = false;
	UPROPERTY()
	bool bRumble = true;
	/** Mouse kalau berdua di satu keyboard: 0 dan 1 untuk Damar, 2 untuk Kirana. */
	UPROPERTY()
	int32 MouseFor = 0;
	/** Main lewat Parsec, tokoh teman: 0 menyesuaikan (Kirana), 1 Damar, 2 Kirana, 3 keyboardnya jangan dipisah. */
	UPROPERTY()
	int32 FriendFor = 0;
	/** Benar berarti Damar memakai stik kedua, jadi stik pertama untuk Kirana. */
	UPROPERTY()
	bool bSwapPads = false;
	/** Ukuran tulisan percakapan: 0 kecil, 1 sedang, 2 besar. */
	UPROPERTY()
	int32 TextSize = 0;
	/** 0 pelan, 1 sedang, 2 cepat. */
	UPROPERTY()
	int32 TextSpeed = 1;
	/** Kerasnya suara tokoh, 0 sampai 10. */
	UPROPERTY()
	int32 Voice = 7;
	/** Bahasa tulisan dan suara tokoh: 0 Indonesia, 1 Inggris. */
	UPROPERTY()
	int32 Language = 0;
	/** Petunjuk Pak Jago: 0 hanya kalau ditanya, 1 jarang, 2 sering. Namanya baru, supaya simpanan lama ikut memakai bawaan yang baru. */
	UPROPERTY()
	int32 HintRate = 0;
	/** Kartu tutorial yang menerangkan tombol saat pertama kali dibutuhkan. */
	UPROPERTY()
	bool bLessons = true;
	/** Panah kuning ke tujuan berikutnya. */
	UPROPERTY()
	bool bArrow = true;
	/** Permainan berhenti sekejap saat ada benturan besar. */
	UPROPERTY()
	bool bFreeze = true;

	/** 0 seperti saat dibuka, 1 berjendela, 2 layar penuh. */
	UPROPERTY()
	int32 Window = 0;

	/** Tombol yang sudah diganti pemain, lihat RdtBind. Yang masih bawaan tidak ikut disimpan. */
	UPROPERTY()
	TMap<FString, FString> Keys;

	/** Slot terpisah untuk uji otomatis, supaya kemajuan pemain sungguhan tidak tersentuh. */
	static URdtProgress* Load(const FString& Slot);

	bool CanPlay(int32 Chapter) const;
	float GetBest(int32 Chapter) const;
	/** Bab berikutnya terbuka. Benar kalau ada yang berubah. */
	bool Finish(int32 Chapter, float Seconds);
	void Store() const;

	FString Slot;
};
