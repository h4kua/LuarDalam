#pragma once

#include "CoreMinimal.h"

/** Bahasa Inggris: semua tulisan dan dialog diterjemahkan waktu ditampilkan, dari tabel buatan Tools/buat_inggris.py. */
namespace RdtWords
{
	RUMAHDITANGAN_API bool IsEnglish();
	RUMAHDITANGAN_API void SetEnglish(bool bOn);
	/** Tulisan layar. Dalam bahasa Indonesia, atau kalau tidak ada di tabel, dikembalikan apa adanya. Aman dipanggil dua kali. */
	RUMAHDITANGAN_API FString Say(const FString& Text);
	/** Mengingat tulisan yang sudah jadi, supaya tidak dicatat sebagai belum diterjemahkan. */
	RUMAHDITANGAN_API void Keep(const FString& Text);
	/** Kalimat dialog lengkap dengan huruf pembicara dan suasananya, menjadi yang ditampilkan. */
	RUMAHDITANGAN_API FString Line(const FString& Raw);
}
