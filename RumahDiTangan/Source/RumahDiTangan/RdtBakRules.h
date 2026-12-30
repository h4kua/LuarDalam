#pragma once

#include "CoreMinimal.h"

/**
 * Aturan Tangga Air: rumahnya mengapung di rakit dan naik lewat tiga bak batu, seperti pintu air sungguhan. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * X ke arah kampung, cm dari titik nol tempatnya. Pintu 0 di mulut bak pertama, pintu 3 di antara bak terakhir dan saluran atas. Bak -1 kolam bawah, 0 sampai 2 bak, 3 saluran atas.
 */
enum class EBakEvent : uint8
{
	/** Pintunya mentok: terbuka penuh atau tertutup rapat. */
	Opened,
	Shut,
	/** Air dari atas cuma lewat, karena pintu belakangnya masih terbuka. */
	Rush,
	/** Permukaannya sudah sama tinggi dengan yang di atas. */
	Level,
	/** Rakitnya masuk ke bak berikutnya. */
	Passed,
	/** Rakitnya mentok di pintu yang belum terbuka atau air yang belum sama tinggi. */
	Bump,
	/** Rumahnya terlalu berat: rakitnya kandas di ambang. */
	Aground,
	/** Pintu ompongnya merosot begitu engkolnya dilepas, lalu tali tambatnya dilempar ke Kirana. */
	Slip,
	/** Atapnya kena jembatan rendah. */
	Roof,
	/** Atapnya lolos di bawah jembatan. */
	Under,
	/** Air masuk lewat ambang karena terlalu miring. */
	Slop,
	Scoop,
	Tug,
	/** Rumahnya penuh air. Baknya dikosongkan dan diulang. */
	Sink,
	Done
};

struct FBakInput
{
	/** Pintu yang engkolnya sedang diputar Damar, atau -1. */
	int32 Gate = -1;
	/** Damar memegang talinya, dan berdiri di X ini. */
	bool bTow = false;
	double Hand = 0.0;
	/** Berat Kirana: -1 di dinding kiri, 1 di dinding kanan. */
	double Weight = 0.0;
	bool bScoop = false;
	/** Kirana menimba air masuk lewat pintu kucing. */
	bool bHatch = false;
	/** Kirana menarik tali yang masuk lewat pintu kucing. */
	bool bTug = false;
};

struct FBakSim
{
	static constexpr int32 Gates = 4, Chambers = 3;
	static constexpr double First = 500.0, Long = 460.0, Step = 150.0;
	/** Setengah panjang rakitnya, dan panjang talinya. */
	static constexpr double Raft = 74.0, Rope = 210.0, Reach = 420.0;
	static constexpr double Bridge = 2260.0, BridgeHalf = 34.0, Sill = 2620.0, End = 2760.0;
	/** Dari sini seluruh atapnya sudah keluar dari kolong jembatan. */
	static constexpr double Freed = Bridge + BridgeHalf + Raft * 0.5;
	static constexpr double FillLong = 8.0, CrankLong = 1.5;
	/** Lebih berat dari ini kandas di ambang, dan lebih ringan dari ini atapnya kena jembatan. */
	static constexpr double Heavy = 0.34, Deep = 0.55;
	static constexpr double Brim = 0.028;
	static constexpr double Tippy = 0.5, Scoop = 0.055, ScoopWait = 0.3;

	/** Rumahnya sudah di atas rakit. */
	bool bLoaded = false;
	int32 Chamber = -1;
	double X = 330.0, V = 0.0;
	/** Terbukanya tiap pintu, 0 sampai 1, dan arah engkolnya kalau diputar lagi. */
	double Open[Gates] = {1.0, 0.0, 0.0, 0.0};
	bool bRises[Gates] = {false, true, true, true};
	/** Tinggi air tiap bak di atas dasarnya sendiri, 0 sampai 1. */
	double Fill[Chambers] = {0.0, 0.0, 0.0};
	/** Air di dalam rumah, dan olengnya ke kanan. */
	double Ship = 0.0, Roll = 0.0;
	/** Detik sejak rumahnya tenggelam. Kurang dari nol berarti mengapung. */
	double Sunk = -1.0;
	double Time = 0.0, SinceScoop = 10.0, SinceTug = 10.0;
	bool bDone = false, bUnder = false;
	/** Pintu yang engkolnya baru mentok. Harus dilepas dulu sebelum bisa diputar balik. */
	int32 Latch = -1;
	/** Ujung tali tambatnya sudah masuk lewat pintu kucing. */
	bool bLine = false, bTopped = false;
	int32 Sinks = 0, Scoops = 0, Bumps = 0;

	static double GateX(int32 Gate) { return First + Long * Gate; }
	/** Dasar air di bak ini, cm dari permukaan kolam bawah. */
	static double Low(int32 Which) { return Step * FMath::Clamp(Which, 0, Chambers); }
	/** Tinggi air di bak ini sekarang. */
	double GetLevel(int32 Which) const { return Low(Which) + (Which >= 0 && Which < Chambers ? Step * Fill[Which] : 0.0); }
	/** Permukaan yang kelihatan: bak yang di atas isinya turun ke bak yang sedang diisi. */
	double GetSurface(int32 Which) const { return Which > FMath::Max(0, Chamber) && Which < Chambers ? Low(Which) + Step * (1.0 - Fill[Which - 1]) : GetLevel(Which); }
	double GetSurfaceAt(double AtX) const { return GetSurface(ChamberAt(AtX)); }
	static int32 ChamberAt(double AtX) { return FMath::Clamp(FMath::FloorToInt32((AtX - First) / Long), -1, Chambers); }
	/** Derasnya air yang jatuh ke bak tempat rakitnya, dan sisi jatuhnya. */
	double GetPour() const;
	double GetPourSide() const;
	/** Rakitnya bisa lewat pintu ini: terbuka dan airnya sama tinggi. */
	bool CanPass(int32 Gate) const;
	/** Pintu terakhir giginya ompong, jadi turun lagi kalau engkolnya dilepas. */
	static bool IsWorn(int32 Gate) { return Gate == Gates - 1; }
	/** Kirana berdiri di sisi yang airnya berkumpul. */
	bool CanScoop(double Weight) const { return Ship > 0.04 && Weight * Roll > -0.02 && FMath::Abs(Weight) > 0.3; }
	bool CanTug() const { return bLine && bLoaded && Chamber == Chambers - 1 && Sunk < 0.0; }
	/** Selama atapnya belum lepas dari jembatan. Kalau terlanjur ditimba dan terjepit di kolongnya, bisa diisi lagi. */
	bool CanHatch() const { return bLoaded && Chamber == Chambers && !bDone && Sunk < 0.0 && X < Freed; }
	/** Mulai dari bak ini, dengan yang di belakangnya sudah beres. -1 berarti dari kolam bawah. */
	void StartAt(int32 Which);
	void Advance(double Dt, const FBakInput& Now);
	bool Take(EBakEvent& Event);

	/** Yang masuk akal sekarang. Dipakai pemain otomatis dan ujinya, tidak pernah ditampilkan. Hand = tempat Damar mau menarik. */
	FBakInput GetWish() const;

private:
	TArray<EBakEvent> Events;
	double SinceBump = 10.0, SinceRush = 10.0, SinceSlop = 10.0;
	bool bWasLevel = false;
	void Bump(EBakEvent Why);
};
