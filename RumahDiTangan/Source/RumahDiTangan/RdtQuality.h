#pragma once

#include "CoreMinimal.h"

/**
 * Menjaga permainan tetap lancar di laptop. Lapis pertama adalah resolusi dinamis bawaan mesin (lihat DefaultEngine.ini).
 * Kalau resolusinya sudah turun tetapi GPU masih kewalahan, mutu cahaya dan bayangan diturunkan setingkat demi setingkat.
 */
class FRdtQuality
{
public:
	FRdtQuality();
	void Tick(float DeltaTime);

	/** 0 = paling bagus. Bertahan selama permainan berjalan, supaya mutunya tidak naik turun. */
	static int32 GetLevel();

	/** 0 mulai dari mutu penuh dan turun sendiri kalau perlu, 1 ringan, 2 sedang, 3 tetap bagus. */
	static void SetMode(int32 Mode);

	/** Hitungan murni, supaya bisa diuji tanpa GPU: benar kalau sudah waktunya turun setingkat. */
	bool Judge(double GpuMs, float DeltaTime);

	static constexpr int32 LowestLevel = 3;

private:
	static void Apply(int32 Level);

	/** Milidetik per frame yang boleh dipakai GPU. 60 fps = 16,7. */
	double Budget = 16.0;
	double Smooth = 0.0;
	double Heavy = 0.0;
	double Age = 0.0;
};
