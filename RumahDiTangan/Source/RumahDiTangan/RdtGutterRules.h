#pragma once

#include "CoreMinimal.h"

/**
 * Aturan talang tebing: Damar meluncur sambil menjunjung rumah, Kirana jadi bandulnya dari dalam. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Titik jalurnya dibuat Tools/jalur_talang.py. Miring positif berarti sisi kanan Damar turun, sama dengan RdtTilt.
 */
enum class EGutterGate : uint8
{
	None,
	/** Celah miring di antara dua batu: rumahnya harus miring ke Side. */
	Slit,
	/** Sambungan yang longgar: rumahnya harus tegak, kalau tidak pipanya ikut terguling. */
	Joint,
	/** Tiang di sisi luar tikungan: rumahnya jangan terlempar ke situ. */
	Post
};

struct FGutterPoint
{
	float X, Y, Z;
	/** Lengkung jalurnya, seperseratus ribu per cm. Positif = belok ke kanan. */
	float Bend;
};

struct FGutterGate
{
	EGutterGate Kind;
	/** Letak sepanjang ruas, cm. */
	double At;
	/** Sisi yang harus turun di celah, atau sisi tempat tiangnya berdiri. +1 = kanan. */
	int32 Side;
};

struct FGutterLeg
{
	const FGutterPoint* Points;
	int32 Count;
	const FGutterGate* Gates;
	int32 GateCount;
	double Long, Speed;
	/** Ruas berikutnya. Kurang dari nol = ujung perjalanan. */
	int32 Next;
};

struct FGutterInput
{
	/** Condong badan Damar, -1 sampai 1. */
	double Lean = 0.0;
	/** Tempat Kirana berdiri di ruangannya, cm rumah. */
	double Kirana = 0.0;
	bool bBrake = false;
	/** Damar mendorong rumahnya lepas dari dudukan. */
	bool bPush = false;
};

enum class EGutterEvent : uint8
{
	Loose,
	Clean,
	Graze,
	Snag,
	Arrive,
	/** Sandalnya kepanasan, remnya lepas. */
	Hot,
	/** Di persimpangan: masuk talang curam, atau pipa landai. */
	Steep,
	Gentle,
	Landed
};

struct FGutterSim
{
	enum class EPhase : uint8 { Rest, Ride, Fall, Landed };

	/** Miring paling besar dari tiap orang. Celahnya butuh lebih dari satu orang. */
	static constexpr double DamarTilt = 12.0, KiranaTilt = 12.0;
	/** Titik imbang rumahnya di atas papan tambalan lantai, dan sejauh ini dari situ beratnya sudah penuh. */
	static constexpr double Middle = 50.0, Reach = 260.0;
	static constexpr double SlitNeed = 17.0, JointMost = 7.0, PostMost = 10.0;
	/** Meleset sampai sekian derajat hanya tergesek. */
	static constexpr double Scrape = 4.0;
	/** Rumahnya terlempar ke luar tikungan: derajat per cm per detik kuadrat. */
	static constexpr double Fling = 0.038;
	static constexpr double Stiff = 5.5;
	static constexpr double BrakeSpeed = 0.55, HeatLong = 2.4, CoolLong = 3.6;
	/** Kaitnya terangkat kalau Kirana menginjak sisi ini sedikitnya sekian, sementara Damar mendorong. */
	static constexpr double HookNeed = 0.45, HookLong = 0.9;
	static constexpr double FallLong = 2.3;
	static constexpr int32 Rests = 4, LastRest = 3, SteepLeg = 4, GentleLeg = 5, Legs = 6;

	EPhase Phase = EPhase::Rest;
	int32 Leg = 0;
	/** Dudukan terakhir, tempat mulai lagi sesudah jatuh. */
	int32 Rest = 0;
	double S = 0.0, V = 0.0;
	/** Miring rumah dan kecepatannya, derajat. */
	double Roll = 0.0, RollSpeed = 0.0;
	double Heat = 0.0;
	bool bHot = false, bBraking = false;
	/** Kaitnya sudah terangkat sekian, 0 sampai 1. */
	double Hook = 0.0;
	double PhaseTime = 0.0;
	/** Halangan berikutnya di ruas ini. */
	int32 Gate = 0;
	/** Yang terakhir membuat jatuh, dan berapa kali sejak dudukan ini. */
	EGutterGate Fault = EGutterGate::None;
	int32 FaultSide = 0, Tries = 0, Falls = 0, Grazes = 0, Cleans = 0;
	/** Waktu meluncur tanpa jeda. */
	double RideTime = 0.0;

	static const FGutterLeg& GetLeg(int32 Index);
	/** Titik di jalur, terhadap GutterOrigin. */
	static FVector At(int32 Leg, double S);
	static FVector Way(int32 Leg, double S);
	/** Lengkung per cm. */
	static double Bend(int32 Leg, double S);
	/** Kait dudukan ke berapa terangkat kalau sisi ini yang diinjak. */
	static int32 HookSide(int32 Rest) { return Rest % 2 == 0 ? 1 : -1; }
	static double WeightAt(double Kirana) { return FMath::Clamp((Kirana - Middle) / Reach, -1.0, 1.0); }
	/** Seberapa jauh dari syaratnya, derajat. Nol ke bawah berarti lolos bersih. */
	static double Miss(const FGutterGate& Which, double Roll);

	FVector GetSpot() const { return At(Leg, S); }
	/** Dorongan tikungan pada rumahnya sekarang, derajat. */
	double GetFling() const { return -Fling * Bend(Leg, S) * V * V; }
	const FGutterGate* NextGate() const;
	/** Detik sampai halangan berikutnya. */
	double GetEta() const;
	/** Miring yang pas untuk yang berikutnya. Dipakai pemain otomatis dan ujinya, tidak pernah ditampilkan. */
	double GetWish() const;

	void Advance(double Dt, const FGutterInput& Now);
	bool Take(EGutterEvent& Event);
	/** Langsung mulai di dudukan ini. */
	void Start(int32 AtRest);

private:
	TArray<EGutterEvent> Events;
	double Left = 0.0;
	void Step(double Dt, const FGutterInput& Now);
	void Enter(EPhase Next);
	void Cross(const FGutterGate& Which);
};
