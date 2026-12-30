#pragma once

#include "CoreMinimal.h"

/**
 * Air di dalam rumah: satu nilai ketinggian, bukan simulasi cairan.
 * Air mengisi lubang lantai dulu, lalu ruangan. Miring ke kanan menumpahkannya lewat jendela di atas bak cuci.
 */
struct FWaterSim
{
	double PitBottom = -300.0;
	double FullLevel = 65.0;
	double PourStartDeg = 12.0;

	/** Banyaknya air (cm ketinggian ruangan) yang harus mengenai kincir sampai gerbang terbuka penuh. */
	double WheelNeeds = 90.0;

	bool bTapOpen = false;
	double Level = -300.0;
	/** Cm per detik yang keluar lewat jendela. */
	double PourRate = 0.0;
	/** 0 = gerbang tertutup, 1 = terbuka penuh. */
	double Wheel = 0.0;

	bool IsPouring() const { return PourRate > 1.0; }
	/** Masih ada air di rumah, walau kerannya sudah ditutup. */
	bool IsWet() const { return Level > PitBottom + 1.0; }
	void Advance(FVector2D TiltDeg, bool bHitsWheel, double Dt);

private:
	double Leftover = 0.0;
};

enum class EHandlePhase : uint8
{
	Shelf,
	Falling,
	Floor,
	Lost,
	Held,
	Installed
};

/** Gagang keran di dalam kaleng biskuit: meluncur di rak, jatuh, lalu menggelinding di lantai. */
struct FHandleSim
{
	static const FVector Start;
	static constexpr double ShelfEndX = 338.0;
	static constexpr double GrabDistance = 80.0;

	EHandlePhase Phase = EHandlePhase::Shelf;
	FVector Pos = Start;
	FVector Vel = FVector::ZeroVector;
	/** Naik setiap kali gagang masuk lubang. */
	int32 LostCount = 0;

	/** Kaki pemain relatif terhadap tengah lantai. Menyentuh gagang berarti mengambilnya. */
	void Advance(FVector2D TiltDeg, const FVector& Feet, double Dt);

private:
	double Leftover = 0.0;
	double LostTime = 0.0;
	void Step(const FVector& Down, double Dt);
};

/** Bentuk air di ruangan, dengan jumlah titik yang selalu sama supaya murah diperbarui. */
struct FWaterShape
{
	TArray<FVector> Points;
	TArray<FVector> Normals;
	TArray<int32> Triangles;

	void Build(const FWaterSim& Sim, FVector2D TiltDeg, double Time);

	/** Tinggi permukaan air di satu titik ruangan. */
	static double Surface(const FWaterSim& Sim, FVector2D TiltDeg, double X, double Y);
};
