#pragma once

#include "CoreMinimal.h"

/**
 * Aturan malam pembuka: jembatan gantung yang diseberangi Kirana dan genteng yang ditambal Damar. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Koordinatnya cm dunia Luar. Ukuran jembatan dan titiannya sama dengan Tools/buat_malam.py.
 */
struct FBridgeSim
{
	static constexpr int32 Count = 30;
	/** Ruas 0 menempel di halaman, ruas terakhir di jalan bus. */
	static constexpr double Long = 150.0, East = -1060.0, West = East - Count * Long, Sag = 140.0;
	/** Lama papan lapuk bertahan sesudah diinjak, dan lama ia jatuh. */
	static constexpr double RotTime = 0.55, FallTime = 1.6;

	static bool IsGone(int32 Plank) { return Plank == 8 || Plank == 16 || Plank == 23; }
	static bool IsRotten(int32 Plank) { return Plank == 12 || Plank == 20 || Plank == 26; }
	static int32 GetPlank(double X) { return X >= East || X < West ? -1 : FMath::Clamp(FMath::FloorToInt32((East - X) / Long), 0, Count - 1); }
	/** Tengah permukaan satu ruas waktu tidak ada yang lewat. */
	static FVector GetRest(int32 Plank)
	{
		const double Way = (Plank + 0.5) / Count;
		return FVector(East - (Plank + 0.5) * Long, 0.0, -4.0 * Sag * Way * (1.0 - Way));
	}
	/** Naiknya jembatan ke arah halaman di ruas ini, dalam derajat. */
	static double GetSlope(int32 Plank) { return FMath::RadiansToDegrees(FMath::Atan(4.0 * Sag * (1.0 - 2.0 * (Plank + 0.5) / Count) / (Count * Long))); }

	/** Papan lapuk yang sudah jatuh tidak bisa diinjak lagi. */
	bool IsSolid(int32 Plank) const { return !bBroken && Plank >= 0 && Plank < Count && !IsGone(Plank) && !(IsRotten(Plank) && Load[Plank] > RotTime); }
	/** Detik sejak papan lapuknya lepas, atau kurang dari nol. */
	double GetFall(int32 Plank) const { return IsRotten(Plank) ? Load[Plank] - RotTime : -1.0; }

	/** Ruas yang sedang diinjak, atau -1. */
	int32 On = -1;
	/** Ruas aman terakhir. Sama dengan Count kalau belum naik jembatan. */
	int32 Safe = Count;
	double Load[Count] = {}, Dip[Count] = {}, Swing = 0.0, SwingSpeed = 0.0;
	/** Berhenti paling lama di tengah jembatan, dan sedang berhenti berapa lama. */
	double Still = 0.0, StillBest = 0.0;
	bool bBroken = false;
	/** Papan yang mulai retak dan yang baru lepas, untuk bunyinya. */
	int32 Cracks = 0, Drops = 0;

	void Advance(double Dt, const FVector& Feet, double Speed, bool bGround)
	{
		const int32 Plank = bGround ? GetPlank(Feet.X) : -1;
		const bool bLanded = Plank >= 0 && On < 0;
		On = Plank;
		if (Plank >= 0 && !IsRotten(Plank) && !IsGone(Plank))
		{
			Safe = Plank;
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (IsRotten(Index) && (Load[Index] > 0.0 || Index == Plank))
			{
				// Sekali retak, ia tetap lepas walaupun orangnya sudah melompat.
				const double Before = Load[Index];
				Load[Index] = FMath::Min(Load[Index] + Dt, RotTime + 60.0);
				Cracks += Before <= 0.0 ? 1 : 0;
				Drops += Before <= RotTime && Load[Index] > RotTime ? 1 : 0;
			}
			const double Near = Plank < 0 ? 0.0 : FMath::Exp(-FMath::Square((Index - (East - Feet.X) / Long + 0.5) / 1.6));
			Dip[Index] += (13.0 * Near - Dip[Index]) * (1.0 - FMath::Exp(-9.0 * Dt));
		}
		// Ayunan ke samping: satu bandul untuk seluruh jembatan, didorong langkah dan pendaratannya.
		SwingSpeed += (-7.0 * Swing - 0.7 * SwingSpeed + (Plank >= 0 ? 0.10 * Speed * FMath::Sign(Feet.Y + 0.01) * 0.12 : 0.0) + (bLanded ? 60.0 * FMath::Sign(Feet.Y + 0.01) : 0.0)) * Dt;
		Swing = FMath::Clamp(Swing + SwingSpeed * Dt, -9.0, 9.0);
		const bool bMiddle = Plank >= 7 && Plank <= 24;
		Still = bMiddle && Speed < 20.0 ? Still + Dt : 0.0;
		StillBest = FMath::Max(StillBest, Still);
	}

	/** Berhenti lebih dari ini dicatat Pak Darto sebagai "berhenti lama". */
	static constexpr double LongStop = 4.0;
	bool Lingered() const { return StillBest >= LongStop; }

	/** Ayunan ke samping di satu ruas: paling besar di tengah, diam di kedua ujung. */
	double GetSway(int32 Plank) const { return Swing * FMath::Sin(UE_DOUBLE_PI * (Plank + 0.5) / Count); }
};

/** Tiga tempat bocor yang pindah-pindah. Yang berikutnya baru menetes sesudah yang sekarang ditambal. */
struct FRoofSim
{
	static constexpr int32 Count = 3;
	static constexpr double MidX = 900.0, HalfX = 295.0, Ridge = 630.0, Eave = 372.0, HalfY = 645.0, WorkTime = 0.95, Reach = 125.0;
	static double GetHeight(double X) { return Ridge - (Ridge - Eave) * FMath::Abs(X - MidX) / HalfX; }
	static double GetPitch() { return FMath::RadiansToDegrees(FMath::Atan((Ridge - Eave) / HalfX)); }
	static FVector GetLeak(int32 Index)
	{
		const FVector2D Spots[Count] = {FVector2D(715.0, -210.0), FVector2D(1085.0, 260.0), FVector2D(720.0, 470.0)};
		return FVector(Spots[Index], GetHeight(Spots[Index].X));
	}

	int32 Fixed = 0;
	/** Detik sejak tangannya mulai menggeser gentengnya. Kurang dari nol berarti sedang tidak bekerja. */
	double Work = -1.0;

	bool IsDone() const { return Fixed >= Count; }
	bool CanReach(const FVector& Feet) const { return !IsDone() && Work < 0.0 && FVector::Dist(Feet, GetLeak(Fixed)) < Reach; }
	bool Start(const FVector& Feet)
	{
		if (!CanReach(Feet))
		{
			return false;
		}
		Work = 0.0;
		return true;
	}
	/** Benar tepat waktu satu bocoran selesai ditambal. */
	bool Advance(double Dt)
	{
		if (Work < 0.0)
		{
			return false;
		}
		Work += Dt;
		if (Work < WorkTime)
		{
			return false;
		}
		Work = -1.0;
		++Fixed;
		return true;
	}
};
