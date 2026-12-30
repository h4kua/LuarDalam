#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/**
 * Main jarak jauh lewat Parsec: keyboard dan mouse teman dipisahkan dari milik tuan rumah, supaya dua-duanya bisa memakai WASD.
 * Parsec menekan tombol lewat Windows, bukan lewat keyboard sungguhan, dan Windows mencatat bedanya.
 */
namespace RdtTeman
{
	/** Dari pengaturan: 0 menyesuaikan, 1 temannya Damar, 2 temannya Kirana, 3 jangan dipisah. */
	extern int32 Choice;
	bool IsFriend(bool bDamar);

	/** Mulai mendengarkan. Aman dipanggil berkali-kali. */
	void Start();
	void Stop();

	/** Tombol teman sudah pernah terdengar, jadi tiap orang memegang keyboard dan mouse-nya sendiri. */
	bool IsSplit();
	bool IsDown(bool bDamar, const FKey& Key);
	/** Baru ditekan di gambar ini. */
	bool WasPressed(bool bDamar, const FKey& Key);
	/** Gerak mouse di gambar ini, sebesar GetInputMouseDelta. */
	FVector2D GetMouse(bool bDamar);

	/** Satu kejadian dari Windows. Dipisah supaya bisa diuji tanpa keyboard. */
	void Feed(bool bFriend, const FKey& Key, bool bDown);
	void FeedMouse(bool bFriend, const FVector2D& Step);
	/** Melepas semua tombol, misalnya waktu jendelanya ditinggal. */
	void Release();
	void Forget();
}
