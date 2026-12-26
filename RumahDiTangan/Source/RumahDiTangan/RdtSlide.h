#pragma once

#include "CoreMinimal.h"

enum class ESlidePhase : uint8
{
	Sliding,
	Dropping,
	Bridged
};

/**
 * Bufet di T1: benda berat yang meluncur di satu sumbu di atas dua balok sisa lantai.
 * Memakai langkah waktu tetap supaya hasilnya sama di semua frame rate.
 */
struct FSlideSim
{
	// Ukuran dalam cm, relatif terhadap tengah ruangan.
	double StartX = -430.0;
	double GapCenterX = 50.0;
	double LimitX = 455.0;

	/** Gesekan kelas berat: mulai meluncur di 28 derajat. */
	double Friction = 0.5317;

	/** Bufet jatuh ke lubang kalau sedekat ini dari tengah dan tidak lebih cepat dari ini. */
	double CatchWindow = 15.0;
	double CatchSpeed = 240.0;
	double DropDepth = 90.0;

	/** Tabrakan yang lebih pelan dari ini tidak dihitung. */
	double CrashSpeed = 120.0;

	double X = -430.0;
	double V = 0.0;
	double Drop = 0.0;
	double DropV = 0.0;
	ESlidePhase Phase = ESlidePhase::Sliding;
	int32 CrashCount = 0;

	void Reset();
	void Advance(FVector2D TiltDeg, double Dt);

private:
	double Leftover = 0.0;
	void Step(const FVector& Down, double Dt);
};
