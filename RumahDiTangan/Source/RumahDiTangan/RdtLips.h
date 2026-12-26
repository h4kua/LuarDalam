#pragma once

#include "CoreMinimal.h"

/** Buka tutup mulut tiap kalimat, diukur dari berkas suaranya oleh Tools/buat_bibir.py. */
namespace RdtLips
{
	/** Lama tiap huruf di dalam daftarnya, detik. '1' = mulut terbuka. */
	constexpr double Step = 0.04;
	RUMAHDITANGAN_API const char* Find(uint32 Id);
	RUMAHDITANGAN_API int32 Count();
}
