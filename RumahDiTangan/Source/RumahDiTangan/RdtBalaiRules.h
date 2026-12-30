#pragma once

#include "CoreMinimal.h"

/**
 * Aturan balai: Kirana jadi bayangan raksasa di layar tancap dan menuntun anak-anak, Damar mengangkat tiang tratag supaya mereka bisa lewat di bawahnya. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Semua letak diukur sepanjang jalan keluarnya: 0 di tepi tikar, Long di ujung tratag.
 */
enum class EBalaiEvent : uint8
{
	/** Seorang anak mulai mengikuti bayangannya. */
	Follow,
	/** Bayangannya kebesaran. */
	Scared,
	/** Terpalnya turun waktu masih ada anak di bawahnya: ia jongkok menunggu. */
	Duck,
	/** Lengan Damar tidak kuat lagi. */
	Tired,
	/** Tiangnya oleng terlalu jauh dan menimpa Damar. */
	Topple,
	/** Kirana kelamaan di depan lampu petromaks. */
	Burnt,
	Out,
	Cat,
	CatGone,
	Round,
	Done
};

struct FBalaiInput
{
	/** X menggeser bayangan, Y maju ke lampu. -1 sampai 1. */
	FVector2D Shadow = FVector2D::ZeroVector;
	/** Tiang yang sedang diangkat Damar. Kurang dari nol = tidak ada. */
	int32 Pole = -1;
	/** Dorongan Damar menegakkan tiangnya. Positif = ke kanannya. */
	double Steady = 0.0;
};

struct FBalaiKid
{
	double X = 0.0;
	double Pace = 60.0;
	/** Kecepatannya sekarang, untuk langkah kakinya. */
	double V = 0.0;
	bool bFollows = false, bOut = false, bDucks = false, bScared = false;
	/** Sesudah tertawa ia harus dipanggil lagi dari dekat. */
	bool bLost = false;
};

struct FBalaiSim
{
	static constexpr int32 Poles = 3, Rounds = 3;
	static constexpr double Bay = 300.0, Long = 900.0;
	/** Batas geseran bayangan, sedikit lewat dari kedua ujung jalannya. */
	static constexpr double Left = -190.0, Right = 1010.0;
	/** Besar bayangan yang enak dilihat. Di bawahnya tidak kelihatan, di atasnya menakutkan. */
	static constexpr double Small = 0.34, Huge = 0.74;
	/** Sejauh ini anak-anak masih melihat bayangannya, dan sedekat ini mereka menoleh lagi. */
	static constexpr double Sees = 270.0, Calls = 110.0, Beside = 26.0;
	static constexpr double Hot = 0.93, HotLong = 1.3;
	static constexpr double Open = 0.62, Shut = 0.34;
	/** Terpal yang dilepas turun pelan, cukup lama untuk lari ke tiang sebelahnya. */
	static constexpr double Rise = 1.7, Sag = 0.22;
	static constexpr double ArmLong = 8.0, RestLong = 2.6, ArmBack = 0.35;
	static constexpr double CatAt = 430.0, CatLong = 4.2;

	int32 Round = 0;
	/** Letak bayangan di sepanjang jalan, dan besarnya 0 sampai 1. */
	double Shadow = -60.0, Size = 0.2;
	double ShadowSpeed = 0.0;
	double Lift[Poles] = {0.0, 0.0, 0.0};
	double Arm = 1.0;
	/** Olengnya tiang yang diangkat, -1 sampai 1. Ditarik terpal dan angin. Makin oleng, makin cepat lengannya capek. */
	double Sway = 0.0, SwaySpeed = 0.0;
	/** Tiang yang sedang diangkat. Kurang dari nol = tidak ada. */
	int32 Holding = -1;
	bool bSpent = false, bDone = false;
	TArray<FBalaiKid> Kids;
	/** Bayangan kucing sebesar rumah. Kurang dari nol = tidak ada. */
	double Cat = -1.0;
	bool bCatCame = false;
	/** Lamanya Kirana menempel di lampunya, dan sisa waktu ia terjengkang menjauh. */
	double Near = 0.0, Recoil = 0.0;
	double Time = 0.0;
	int32 Scares = 0, Ducks = 0, Drops = 0;

	void Start(int32 AtRound);
	void Advance(double Dt, const FBalaiInput& Now);
	bool Take(EBalaiEvent& Event);
	/** Sudah pernah celaka berdua di sini: anginnya lebih pelan dan lampunya lebih lama panas. */
	bool bEasy = false;
	/** Hanya untuk uji: kejadian ini terjadi sekarang. */
	void Rehearse(EBalaiEvent Event) { Events.Add(Event); }

	bool IsSeen() const { return Size >= Small && Size <= Huge; }
	static int32 BayAt(double X) { return X < 0.0 || X >= Long ? -1 : FMath::Min(Poles - 1, int32(X / Bay)); }
	static double PoleAt(int32 Pole) { return Bay * (Pole + 0.5); }
	int32 GetInside() const;
	int32 GetLeft() const;
	/** Anak paling belakang yang belum keluar. */
	int32 GetLast() const;
	/** Geseran dan tiang yang masuk akal sekarang. Dipakai pemain otomatis dan ujinya, tidak pernah ditampilkan. */
	FBalaiInput GetWish() const;

private:
	TArray<EBalaiEvent> Events;
};
