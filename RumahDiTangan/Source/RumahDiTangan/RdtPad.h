#pragma once

#include "CoreMinimal.h"
#include "RdtBind.h"

class APawn;

enum class EPadKind : uint8
{
	Xbox,
	PlayStation
};

/** Isi satu laporan stik PlayStation yang sudah diterjemahkan. Sumbu tegak positif ke atas. */
struct FRdtPadState
{
	enum EButton : uint32
	{
		Cross = 1 << 0, Circle = 1 << 1, Square = 1 << 2, Triangle = 1 << 3,
		L1 = 1 << 4, R1 = 1 << 5, L2 = 1 << 6, R2 = 1 << 7, Share = 1 << 8, Options = 1 << 9, L3 = 1 << 10, R3 = 1 << 11,
		Up = 1 << 12, Right = 1 << 13, Down = 1 << 14, Left = 1 << 15
	};
	FVector2D LeftStick = FVector2D::ZeroVector, RightStick = FVector2D::ZeroVector;
	double LeftTrigger = 0.0, RightTrigger = 0.0;
	uint32 Buttons = 0;
};

/**
 * Stik PlayStation 4 dan 5 lewat USB atau Bluetooth, dibaca langsung tanpa program tambahan. Mesin sendiri hanya mengenal stik Xbox di Windows.
 * Hasilnya dikirim sebagai tombol Gamepad biasa, jadi sisa permainan tidak perlu tahu stiknya merek apa.
 */
namespace RdtPad
{
	enum class EModel : uint8
	{
		None,
		DualShock4,
		DualSense
	};

	EModel FindModel(int32 Vendor, int32 Product);

	/** Hitungan murni, supaya bisa diuji tanpa stik. Salah kalau laporannya bukan laporan tombol. */
	bool Parse(EModel Model, bool bWireless, const uint8* Report, int32 Size, FRdtPadState& Out);

	/** Mendaftarkan pembaca stik ke mesin. Dipanggil sekali saat modul dimuat. */
	void Register();
	void Unregister();

	/** Merek stik milik pemain ke-Player (0 atau 1). */
	EPadKind GetKind(int32 Player);
	/** Banyaknya stik apa pun yang tersambung ke pemain itu. */
	bool IsConnected(int32 Player);

	/** Dari pengaturan: pemain ke berapa yang memegang stik untuk Damar. */
	extern bool bSwapped;
	extern bool bRumble;
	inline int32 PlayerFor(bool bDamar) { return bDamar == bSwapped ? 1 : 0; }

	/** Getaran pendek di stik yang dipegang untuk tokoh itu. */
	void Rumble(const APawn* Person, float Strength, float Seconds);
}

/** Nama tombol di layar, mengikuti alat yang terakhir dipakai tiap tokoh. */
namespace RdtKeys
{
	void Note(bool bDamar, bool bPad);
	bool UsesPad(bool bDamar);

	/**
	 * Seluruh keyboard milik tokoh ini, karena temannya memegang stik. Ia boleh memakai sisi kiri, sisi kanan, dan mouse sekaligus,
	 * jadi susunannya sama dengan permainan komputer pada umumnya: WASD, spasi, E, dan mouse.
	 */
	bool HasWholeKeyboard(bool bDamar);
	/** Tokoh yang memegang mouse. */
	bool HasMouse(bool bDamar);
	/** Dari pengaturan: 0 menyesuaikan, 1 selalu Damar, 2 selalu Kirana. */
	extern int32 MouseFor;
	/** Tugas-tugas di balik satu tanda, untuk sisi keyboard yang sedang dipakai tokoh ini. */
	TArray<EAct> Acts(const FString& Mark, bool bDamar, bool bPad);

	/** Mengganti {P}, {Enter}, {E}, dan seterusnya di dalam kalimat dengan nama tombol yang sedang dipakai. */
	FString Fill(const FString& Text);
	/** Sama, tetapi tulisannya sudah dalam bahasa yang dipilih. */
	FString Marks(const FString& Text);
	/** Nama tombol di balik satu tanda, untuk di dalam kalimat. */
	FString Say(const FString& Mark, bool bDamar);
}
