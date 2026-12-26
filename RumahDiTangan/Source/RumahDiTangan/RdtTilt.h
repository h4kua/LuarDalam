#pragma once

#include "CoreMinimal.h"

/**
 * Hitungan miring rumah. Semua fungsi di sini murni supaya bisa diuji tanpa menjalankan game.
 *
 * Miring disimpan sebagai FVector2D dalam derajat:
 *   X positif = miring ke kanan menurut Damar (sisi +X ruangan turun)
 *   Y positif = miring ke depan menurut Damar (sisi -Y ruangan turun)
 */
namespace RdtTilt
{
	inline constexpr double MaxTiltDeg = 35.0;
	inline constexpr double Gravity = 981.0;

	/** Kecepatan rumah mengikuti stik, dan kecepatan kembali tegak, dalam derajat per detik. */
	inline constexpr double TiltRate = 70.0;
	inline constexpr double ReturnRate = 100.0;

	/** Dorongan pada Kirana: mulai terasa di sudut ini dan mencapai puncak di miring maksimum. */
	inline constexpr double DriftStartDeg = 8.0;
	inline constexpr double MaxDriftSpeed = 300.0;

	FVector2D ClampTilt(FVector2D Deg);

	/** Putaran rumah di dunia Luar (tanpa arah hadap Damar). */
	FQuat HouseRotation(FVector2D Deg);

	/** Arah bawah yang dirasakan di dalam ruangan. Panjangnya 1. */
	FVector LocalDown(FVector2D Deg);

	FVector2D StepTilt(FVector2D Current, FVector2D Target, double Dt);

	/** Kecepatan geser Kirana di lantai (sumbu X dan Y ruangan, cm per detik). */
	FVector2D DriftVelocity(FVector2D Deg);

	/** Putaran tambahan untuk kamera Dalam. Follow 0 = kamera diam, 1 = ikut miring penuh. */
	FQuat CameraOffset(FVector2D Deg, double Follow);
}
