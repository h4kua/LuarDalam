#pragma once

#include "CoreMinimal.h"

/**
 * Aturan lereng longsor: Damar melompati bongkah jalan yang bergerak, dan Kirana di bubungan melempar kait lalu menahan talinya. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * X melintasi longsoran, cm dari tepi jalan yang masih utuh. Y ke kanan, ke arah lembah. Z tinggi terhadap jalan. Lerengnya naik di kiri.
 */
enum class ESlab : uint8
{
	/** Tidak bergerak. Tempat bernapas, sekaligus titik ulang. */
	Firm,
	/** Merosot selama diinjak, naik lagi pelan-pelan. */
	Slides,
	/** Retak waktu diinjak, lalu lepas. */
	Crumbles,
	/** Batang pohon yang berputar dan menyeret ke bawah. */
	Rolls
};

struct FSlab
{
	double From, To, Y, Z;
	ESlab Kind;
	double GetMid() const { return (From + To) * 0.5; }
};

struct FRoot
{
	double X;
	/** -1 di kiri jalan, 1 di kanannya. */
	int32 Side;
	/** Sudah kering: patah begitu ditarik. */
	bool bDry;
};

enum class ELerengEvent : uint8
{
	Throw,
	Bite,
	Miss,
	/** Akar keringnya patah. */
	Snap,
	/** Kaitnya lepas karena sudah terlewati. */
	Loose,
	Crack,
	Drop,
	/** Batu mulai menggelinding dari atas, lalu melintas. */
	Rumble,
	Stone,
	Hit,
	/** Damar bergantung di tali, lalu memanjat balik. */
	Hang,
	Climb,
	/** Terseret tanah. */
	Swept,
	/** Talinya menyentak Kirana. */
	Yank,
	/** Seluruh lerengnya mulai turun. */
	Front,
	/** Menginjak bongkah diam yang baru. */
	Rest,
	Done
};

enum class EHook : uint8 { Swing, Flies, Bitten, Reels };

struct FLerengInput
{
	/** Telapak kaki Damar. */
	double X = 0.0, Z = 0.0;
	bool bGround = true;
	/** Damar menekan lompat, dipakai waktu bergantung. */
	bool bClimb = false;
	/** Salah satunya sedang celaka: talinya tidak ada yang memegang, dan batunya menunggu. */
	bool bDown = false;
	bool bThrow = false;
	bool bHold = false;
	/** Sisi yang dipilih Kirana: -1 kiri, 1 kanan. */
	int32 Aim = 0;
};

struct FLerengSim
{
	static constexpr double Plain = 250.0, Pulled = 440.0;
	static constexpr double SwingLong = 1.6, FlyLong = 0.35, ReelLong = 1.1, Reach = 900.0;
	static constexpr double GripLong = 5.0, GripBack = 2.5, DryLong = 0.6;
	static constexpr double CrackLong = 1.1, BackLong = 4.5, SinkSpeed = 46.0, RiseSpeed = 26.0, Deepest = -230.0;
	static constexpr double Lost = -130.0;
	static constexpr double WarnLong = 1.8, StoneMid = 2.1, StoneLong = 4.6, StoneHalf = 52.0;
	static constexpr int32 Pulls = 4;

	static const TArray<FSlab>& GetSlabs();
	static const TArray<FRoot>& GetRoots();
	/** Bongkah yang dilewati batu dari atas. */
	static const TArray<int32>& GetStones();
	/** Bongkah diam tempat lereng terakhirnya mulai turun, dan ujung longsorannya. */
	static int32 GetLast();
	static double GetEnd();

	struct FMove
	{
		double Sink = 0.0, Drift = 0.0, Load = 0.0, Gone = -1.0;
	};
	TArray<FMove> Moves;
	EHook Hook = EHook::Swing;
	/** Detik di keadaan kaitnya sekarang. */
	double HookTime = 0.0;
	int32 Root = -1;
	double Grip = 1.0, DryTime = 0.0;
	bool bHolding = false;
	/** Detik sejak bergantung. Kurang dari nol berarti tidak. */
	double Hanging = -1.0, HangX = 0.0;
	int32 Climbed = 0;
	/** Bongkah tempatnya naik sesudah memanjat tali. -1 berarti jalannya. */
	int32 Ledge = -1;
	/** Bongkah yang diinjak, -1 kalau di udara atau di jalan. */
	int32 On = -1;
	int32 Rest = -1;
	double StoneTime = -1.0;
	int32 StoneAt = -1;
	double FrontX = -1.0e6;
	double Time = 0.0;
	/** Jatuhnya sudah dihitung, sampai kakinya balik ke atas. */
	bool bFell = false;
	bool bDone = false, bEasy = false;
	int32 Falls = 0, Throws = 0, Misses = 0, Hits = 0, Hangs = 0;

	FLerengSim() { Moves.SetNum(GetSlabs().Num()); }
	/** Mulai dari bongkah diam ini. -1 dari jalannya. */
	void StartAt(int32 Slab);
	void Advance(double Dt, const FLerengInput& Now);
	bool Take(ELerengEvent& Event);
	/** Dipakai ujinya untuk memaksa satu kejadian. */
	void Rehearse(ELerengEvent Event) { Events.Add(Event); }

	/** Ayunan kaitnya, -1 sampai 1. Yang dilepas dekat puncak depan menancap. */
	double GetSwing() const { return FMath::Sin(HookTime * UE_DOUBLE_TWO_PI / SwingLong); }
	bool IsRipe() const { return Hook == EHook::Swing && GetSwing() > (bEasy ? 0.42 : 0.60); }
	/** Loncatan biasa dan yang ditarik tali: laju ke depan dan ke atas. */
	static constexpr double RunSpeed = 330.0, Hop = 330.0, PullSpeed = 520.0, PullHop = 395.0;
	/** Akar yang akan kena kalau dilempar sekarang. */
	int32 FindRoot(double X, int32 Aim) const;
	/** Talinya kencang dan menarik ke depan. */
	bool CanPull(double X) const { return Hook == EHook::Bitten && bHolding && Grip > 0.0 && GetRoots()[Root].X > X; }
	/** Tinggi permukaan bongkah sekarang. Kosong kalau sudah lepas. */
	TOptional<double> GetTop(int32 Slab) const;
	/** Bongkah berikutnya butuh tarikan tali. */
	static bool IsWide(int32 Slab);
	/** Letak batunya melintang, waktu sedang menggelinding. */
	double GetStoneY() const { return (StoneTime - StoneMid) * 900.0; }

	/** Yang masuk akal sekarang. Dipakai pemain otomatis dan ujinya. */
	struct FWish { bool bGo = false, bJump = false, bThrow = false, bHold = false, bClimb = false; int32 Aim = 0; };
	FWish GetWish(double X, bool bGround) const;

private:
	TArray<ELerengEvent> Events;
	void Tie(EHook Next) { Hook = Next; HookTime = 0.0; }
	void Fall(double X);
	/** Bongkah diam terakhir selalu utuh lagi untuk yang balik ke sana. */
	void Mend() { if (Rest >= 0) { Moves[Rest] = FMove(); } FrontX = -1.0e6; }
	int32 FindLedge() const;
};
