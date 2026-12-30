#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Semua yang bisa dilakukan pemain dengan tombol. Urutannya sama dengan daftar di RdtBind.cpp. */
enum class EAct : uint8
{
	HisUp, HisLeft, HisDown, HisRight, HisJump, HisUse, HisTilt, HisTurnLeft, HisTurnRight, HisSkip,
	HerUp, HerLeft, HerDown, HerRight, HerJump, HerUse, HerGrip, HerTurnLeft, HerTurnRight, HerSkip,
	HisPadJump, HisPadUse, HisPadFire, HisPadTilt, HisPadSkip,
	HerPadJump, HerPadUse, HerPadGrip, HerPadSkip,
	Count
};

/**
 * Tata tombol yang bisa diganti pemain. Keyboard dipakai berdua, jadi satu tombol hanya boleh punya satu tugas di seluruh keyboard.
 * Stik dipegang sendiri-sendiri, jadi cukup tidak bentrok di stik yang sama. Kalau tombolnya sudah terpakai, tugas keduanya ditukar.
 */
namespace RdtBind
{
	struct FInfo
	{
		/** Nama di berkas simpanan. Jangan diganti. */
		const TCHAR* Id;
		/** Nama di menu. */
		const TCHAR* Text;
		bool bDamar;
		bool bPad;
		FKey Default;
	};
	const FInfo& Info(EAct Act);

	FKey Get(EAct Act);

	/** Salah kalau tombol itu tidak boleh dipakai. Why berisi alasannya untuk pemain. */
	bool IsAllowed(const FKey& Key, bool bPad, FString& Why);
	/** Tombol mouse untuk memutar kamera. Mouse-nya sendiri sudah memutarnya, jadi ini selalu salah pencet, dan kliknya hilang dari tugas aslinya. */
	bool IsSlip(EAct Act, const FKey& Key);

	/** Memasang tombol. Hasilnya tugas lain yang ikut bertukar, atau EAct::Count kalau tidak ada. */
	EAct Set(EAct Act, const FKey& Key);

	/** Tugas yang sama di sisi keyboard seberang. Sisi kiri dan kanan keyboard dibuat kembar, supaya cukup dihafal sekali. */
	EAct Twin(EAct Act);
	/** Damar dan Kirana bertukar sisi keyboard. */
	void SwapSides();

	/** Kembali ke tombol bawaan untuk satu tokoh di satu alat. */
	void Reset(bool bDamar, bool bPad);
	bool IsDefault(bool bDamar, bool bPad);

	/** Simpanan yang rusak atau bentrok diabaikan seluruhnya. */
	void Load(const TMap<FString, FString>& Saved);
	TMap<FString, FString> Store();

	/** Susunan sah yang semua tombolnya bukan bawaan, untuk uji otomatis. */
	TMap<FString, FString> Scramble();

	/** Nama pendek untuk gambar tombol, misalnya "Spasi" atau "Kiri". */
	FString Name(const FKey& Key);
	/** Nama di dalam kalimat, misalnya "panah kiri" atau, untuk stik, "segitiga". */
	FString Spoken(const FKey& Key, bool bSony = false);

	/** Tugas-tugas di balik satu tanda di kalimat dan petunjuk, misalnya {IJKL}. Kosong kalau tandanya bukan tugas permainan. */
	TArray<EAct> Group(const FString& Mark, bool bPad);
}
