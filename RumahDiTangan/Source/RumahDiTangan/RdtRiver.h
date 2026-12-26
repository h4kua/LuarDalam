#pragma once

#include "CoreMinimal.h"

/** Aturan tercebur, hanyut, dan dilempar kembali. Tidak menyentuh dunia, jadi bisa diuji sendiri. */
namespace RdtRiver
{
	/** Titik di lengkung lemparan. Share 0 sampai 1. Delay = bagian awal yang hanya naik, supaya tidak menembus bibir lubang. */
	RUMAHDITANGAN_API FVector GetLeap(const FVector& From, const FVector& To, double Share, double Delay, double Extra);
	RUMAHDITANGAN_API double GetLeapTime(const FVector& From, const FVector& To);
}

/** Badan yang tercebur: menyelam karena kecepatan jatuhnya, dipantulkan daya apung, lalu terbawa arus sambil berenang. */
struct RUMAHDITANGAN_API FRiverDrift
{
	/** Tengah badan, sama dengan letak tokohnya. */
	FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector;
	double Age = 0.0;
	/** 0 = tegak dan panik, 1 = telungkup dan berenang. */
	double Swim = 0.0;
	/** Tengah badannya sekian cm di bawah muka air saat mengapung diam. */
	static constexpr double Float = 12.0;

	void Enter(const FVector& At, const FVector& Speed);
	/** Flow = laju arus ke arah X-. LogX = tengah batang hanyut, kalau ada. Benar tepat saat kepalanya muncul dari bawah air. */
	bool Step(double Dt, double Surface, double Flow, const TOptional<double>& LogX);
	/** Kepalanya seluruhnya di bawah air. */
	bool IsUnder(double Surface) const { return Pos.Z < Surface - 62.0; }
	/** Derajat badan rebah ke depan, dan oleng ke samping. */
	double GetPitch() const;
	double GetRoll() const;

private:
	bool bWasUnder = false;
};

/** Ikan mas penunggu sungai. Biasanya berkeliling, dan yang tercebur disundulnya kembali ke darat. */
struct RUMAHDITANGAN_API FFishSim
{
	FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector;
	double Yaw = 0.0, Pitch = 0.0, Wag = 0.0;
	/** Detik sejak melompat. Negatif berarti di dalam air. */
	double Jump = -1.0;
	static constexpr double JumpTime = 0.95;

	void Step(double Dt, double Time, double Surface, const TOptional<FVector>& Prey);
	void Toss(const FVector& From, double Surface);
	bool IsJumping() const { return Jump >= 0.0; }
};
