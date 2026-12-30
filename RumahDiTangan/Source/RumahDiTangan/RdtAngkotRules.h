#pragma once

#include "CoreMinimal.h"

/**
 * Aturan angkot: rumahnya terikat di atap, Kirana di luar, Damar di dalam. Yang perlu diketahui seorang selalu cuma kelihatan oleh yang satunya. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Kiri kurang dari nol, kanan lebih dari nol, dilihat ke arah jalannya angkot.
 */
enum class EAngkotStage : uint8
{
	/** Tali di atap melonggar satu per satu. */
	Ropes,
	/** Kabut: kabel dan dahan baru kelihatan kalau disorot. */
	Fog,
	/** Angkotnya mundur di tanjakan. */
	Climb,
	Done
};

enum class ESnag : uint8 { Cable, Left, Right };

struct FAngkotSnag
{
	ESnag Kind;
	double At;
};

enum class EAngkotEvent : uint8
{
	Loose,
	Tight,
	/** Rumahnya bergeser jauh, angkotnya mengerem. */
	Lurch,
	Seen,
	Dodge,
	Struck,
	Slip,
	Bite,
	/** Ganjalnya jatuh di sisi yang salah, atau rodanya belum menapak. */
	Miss,
	/** Mundur sampai ganjal sebelumnya. */
	Back,
	Knock,
	Stage,
	Done
};

struct FAngkotInput
{
	/** Tempat Damar di ruangannya, -1 sampai 1. */
	double Damar = 0.0;
	/** Arah lampunya, -1 sampai 1. */
	double Aim = 0.0;
	bool bKnock = false;
	/** Tali yang dipegang Kirana: 0 kiri, 1 belakang, 2 kanan. Kurang dari nol = tidak ada. */
	int32 Rope = -1;
	bool bPull = false;
	/** Condong badan Kirana, dan merebah. */
	double Lean = 0.0;
	bool bDuck = false;
	/** Ganjal dilempar ke sisi ini. Nol = tidak melempar. */
	int32 Throw = 0;
	/** Kirana pingsan: angkotnya menunggu, tetapi tali yang kendor tetap melonggar. */
	bool bWaits = false;
};

struct FAngkotSim
{
	static constexpr int32 Ropes = 3, Chocks = 4;
	/** Tali yang melonggar kencang lagi sesudah ditarik sekian detik. */
	static constexpr double SlackLong = 8.5, PullLong = 2.4;
	static constexpr double Cruise = 620.0, FogSpeed = 540.0;
	static constexpr double RopeRoad = 26000.0, FogRoad = 34000.0;
	/** Lebar sorot lampu, dan sejauh ini halangannya masih bisa disorot. */
	static constexpr double Beam = 0.36, Far = 2600.0, SeeLong = 0.28;
	/** Merebah paling lama sekian detik, lalu harus bangun dulu. */
	static constexpr double DuckLong = 1.7, DuckRest = 0.6;
	static constexpr double StruckLong = 2.4, FlyLong = 0.55, SlideMost = 700.0;

	EAngkotStage Stage = EAngkotStage::Ropes;
	double S = 0.0, V = 0.0;
	double Slack[Ropes] = {0.0, 0.0, 0.0};
	bool bLoose[Ropes] = {false, false, false};
	/** Tali ke berapa yang berikutnya melonggar, menurut Plan. */
	int32 Next = 0;
	/** Halangan berikutnya, dan yang sudah disorot sekian detik. */
	int32 Snag = 0;
	double Shone = 0.0;
	bool bSeen = false;
	double Duck = 0.0, DuckTime = 0.0, DuckWait = 0.0;
	double Lean = 0.0;
	/** Kena dahan atau rumahnya bergeser jauh. Kurang dari nol = tidak. */
	double Struck = -1.0;
	/** Sisa jarak mundurnya sesudah kena dahan, cm. */
	double Retreat = 0.0;
	/** Tanjakan: ganjal yang sudah menggigit, sisi roda yang selip, dan mundurnya. */
	int32 Bitten = 0, Side = 0;
	double Slide = 0.0, Rest = 0.0;
	/** Ganjal yang sedang melayang. Kurang dari nol = tidak ada. */
	double Fly = -1.0;
	int32 FlySide = 0;
	double Time = 0.0;
	double KnockAge = 100.0;
	int32 KnockSide = 0;
	int32 Falls = 0, Misses = 0, Dodges = 0;

	static TConstArrayView<FAngkotSnag> GetSnags();
	void Start(EAngkotStage At);
	void Advance(double Dt, const FAngkotInput& Now);
	bool Take(EAngkotEvent& Event);
	/** Hanya untuk uji: kejadian ini terjadi sekarang. */
	void Rehearse(EAngkotEvent Event) { Events.Add(Event); }

	/** Rumahnya bergeser ke sisi ini di atap, -1 sampai 1. X samping, Y ke belakang. */
	FVector2D GetShift() const;
	/** Letak halangan di samping jalan, sama dengan arah lampu yang menyorotnya. */
	static double SideOf(ESnag Kind) { return Kind == ESnag::Cable ? 0.0 : Kind == ESnag::Left ? -0.7 : 0.7; }
	/** Yang masuk akal sekarang. Dipakai pemain otomatis dan ujinya, tidak pernah ditampilkan. */
	FAngkotInput GetWish() const;

private:
	TArray<EAngkotEvent> Events;
	void Enter(EAngkotStage At);
	/** Benar kalau ada tali yang lepas sampai angkotnya harus mengerem. */
	bool RunRopes(double Dt, const FAngkotInput& Now);
	void Slipping();
};
