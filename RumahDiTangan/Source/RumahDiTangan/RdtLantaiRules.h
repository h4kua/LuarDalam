#pragma once

#include "CoreMinimal.h"
#include "RdtTilt.h"

/**
 * Aturan lantai atas yang lapuk karena atapnya bocor: tiga lorong berjajar, lantainya bolong, dan perabotnya meluncur di atas balok kalau Damar memiringkan rumah.
 * Tidak menyentuh dunia, jadi bisa diuji sendiri. X dan Y sama dengan ruang tamu di bawahnya, Z dari lantai lorong pertama.
 */
namespace RdtLantai
{
	constexpr double LX = 600.0, LY = 250.0, High = 330.0;
	constexpr int32 Lanes = 3;
	/** Tengah tiap lorong, setengah lebarnya, dan tinggi lantainya. Yang belakang lebih tinggi karena yang depan sudah melorot. */
	constexpr double LaneY[Lanes] = {166.0, 0.0, -166.0}, LaneZ[Lanes] = {0.0, 45.0, 90.0}, LaneHalf = 80.0;

	/** Lantai yang masih utuh. */
	struct FBoard { int32 Lane; double From, To; };
	constexpr FBoard Slabs[] = {{0, -600.0, -330.0}, {0, 250.0, 600.0}, {1, 430.0, 600.0}, {1, -180.0, -20.0}, {1, -600.0, -510.0}, {2, -600.0, -480.0}, {2, 430.0, 600.0}};
	/** Balok atap yang ambruk melintang di lorong terakhir. Kasurnya lolos di bawahnya, penumpangnya tidak. */
	constexpr double Beams[] = {-70.0, 120.0}, BeamLow = 50.0, BeamTop = 78.0, BeamHalf = 7.0;
	/** Dari tutup lantai sampai pintu ruang tangga. */
	const FVector Enter(-520.0, 166.0, 0.0), Door(542.0, -250.0, 90.0);

	struct FThing
	{
		int32 Lane;
		double HalfX, HalfY, Top;
		/** Ujung-ujung jalurnya, dan tempat mulainya. */
		double From, To, Start;
		/** Gesekan, dan bagian tarikan bumi yang jadi laju. Yang beroda gampang jalan tetapi rodanya seret. */
		double Grip, Share;
		bool bWheels, bSpring;
	};
	constexpr FThing Things[] = {
		{0, 75.0, 58.0, 42.0, -275.0, 195.0, 195.0, 0.05, 0.45, true, false},
		{1, 85.0, 58.0, 45.0, 45.0, 365.0, 45.0, 0.38, 1.0, false, false},
		{1, 45.0, 42.0, 28.0, -465.0, -225.0, -225.0, 0.05, 0.40, true, false},
		{2, 90.0, 60.0, 36.0, -275.0, 190.0, 190.0, 0.05, 0.45, true, true}};
	constexpr int32 Count = UE_ARRAY_COUNT(Things);
	/** Tempat aman sesudah jatuh, satu untuk tiap lantai yang utuh. */
	inline FVector GetRest(int32 Slab)
	{
		const FBoard& One = Slabs[FMath::Clamp(Slab, 0, int32(UE_ARRAY_COUNT(Slabs)) - 1)];
		return Slab == 0 ? Enter : FVector(0.5 * (One.From + One.To), LaneY[One.Lane], LaneZ[One.Lane]);
	}
	/** Lantai utuh yang diinjak kaki ini, atau -1. */
	inline int32 SlabAt(const FVector& Feet)
	{
		for (int32 Index = 0; Index < int32(UE_ARRAY_COUNT(Slabs)); ++Index)
		{
			const FBoard& One = Slabs[Index];
			if (Feet.X > One.From && Feet.X < One.To && FMath::Abs(Feet.Y - LaneY[One.Lane]) < LaneHalf && FMath::Abs(Feet.Z - LaneZ[One.Lane]) < 12.0)
			{
				return Index;
			}
		}
		return -1;
	}
	inline int32 LaneOf(const FVector& Feet) { return Feet.Y > 83.0 ? 0 : Feet.Y > -83.0 ? 1 : 2; }
}

struct FLantaiSim
{
	/** Menabrak ganjal lebih kencang dari ini: atapnya terguncang dan pecahan gentengnya rontok. */
	static constexpr double CrashSpeed = 300.0;
	/** Lompatan dari kasur pegas. */
	static constexpr double Spring = 505.0;
	/** Pancinya kuat menahan sekian kali. */
	static constexpr int32 Dents = 2;

	double X[RdtLantai::Count], V[RdtLantai::Count] = {};
	/** Laju waktu menabrak pada langkah terakhir, atau nol. */
	double Hit[RdtLantai::Count] = {};
	/** Kirana berdiri di atas perabot ini, atau -1. */
	int32 Stand = -1;
	/** Lantai utuh terakhir yang diinjaknya. */
	int32 Rest = 0;
	int32 Crashes = 0, Knocks = 0;
	bool bDone = false;

	FLantaiSim()
	{
		for (int32 Index = 0; Index < RdtLantai::Count; ++Index)
		{
			X[Index] = RdtLantai::Things[Index].Start;
		}
	}

	void Advance(double Dt, FVector2D TiltDeg)
	{
		constexpr double Fixed = 1.0 / 240.0;
		for (double& One : Hit)
		{
			One = 0.0;
		}
		const FVector Down = RdtTilt::LocalDown(RdtTilt::ClampTilt(TiltDeg));
		Leftover += FMath::Min(Dt, 0.25);
		for (; Leftover >= Fixed; Leftover -= Fixed)
		{
			for (int32 Index = 0; Index < RdtLantai::Count; ++Index)
			{
				Step(Index, Down, Fixed);
			}
		}
	}

	/** Tongkat miring yang membawa perabot ini ke Goal. Dipakai pemain otomatis dan ujinya. */
	double Drive(int32 Index, double Goal, double Most = 120.0) const
	{
		const RdtLantai::FThing& One = RdtLantai::Things[Index];
		const double Off = Goal - X[Index], Way = FMath::Sign(Off);
		if (!One.bWheels)
		{
			// Yang berat berhenti sendiri begitu rumahnya ditegakkan.
			const double Stop = V[Index] * Way > 0.0 ? V[Index] * V[Index] / 640.0 + 0.16 * FMath::Abs(V[Index]) : 0.0;
			return FMath::Abs(Off) < 9.0 || Stop >= FMath::Abs(Off) ? 0.0 : 0.80 * Way;
		}
		if (FMath::Abs(Off) < 14.0 && FMath::Abs(V[Index]) < 9.0)
		{
			return 0.0;
		}
		const double Want = FMath::Clamp(1.3 * Off, -Most, Most), Push = FMath::Clamp(2.4 * (Want - V[Index]), -150.0, 150.0);
		const double Sine = Push / (One.Share * RdtTilt::Gravity) + One.Grip * FMath::Sign(FMath::Abs(V[Index]) > 4.0 ? V[Index] : Push);
		return FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Sine, -0.5, 0.5))) / RdtTilt::MaxTiltDeg, -1.0, 1.0);
	}

private:
	double Leftover = 0.0;
	void Step(int32 Index, const FVector& Down, double Dt)
	{
		const RdtLantai::FThing& One = RdtLantai::Things[Index];
		double& Speed = V[Index];
		const double Pull = One.Share * RdtTilt::Gravity * Down.X, Grip = One.Share * One.Grip * RdtTilt::Gravity * -Down.Z;
		if (Speed == 0.0)
		{
			if (FMath::Abs(Pull) <= Grip)
			{
				return;
			}
			Speed = (Pull - FMath::Sign(Pull) * Grip) * Dt;
		}
		else
		{
			Speed += Pull * Dt;
			Speed = FMath::Abs(Speed) <= Grip * Dt ? 0.0 : Speed - FMath::Sign(Speed) * Grip * Dt;
		}
		double& Here = X[Index];
		Here += Speed * Dt;
		if (Here < One.From || Here > One.To)
		{
			Here = FMath::Clamp(Here, One.From, One.To);
			Hit[Index] = FMath::Max(Hit[Index], FMath::Abs(Speed));
			Speed = FMath::Abs(Speed) > 60.0 ? -0.16 * Speed : 0.0;
		}
	}
};
