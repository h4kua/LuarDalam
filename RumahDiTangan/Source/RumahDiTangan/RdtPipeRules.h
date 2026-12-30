#pragma once

#include "CoreMinimal.h"

/**
 * Aturan gorong-gorong: rumahnya digulingkan seperempat putaran demi seperempat putaran, dan Kirana berlari dari lantai ke dinding ke langit-langit. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Dilihat dari belakang: Y ke kanan, Z ke atas. Sisi ruangan dihitung dari lantai aslinya: 0 lantai, 1 dinding kanan, 2 langit-langit, 3 dinding kiri. Arah dunia: 0 bawah, 1 kanan, 2 atas, 3 kiri.
 */
enum class EPipeStage : uint8
{
	/** Menyusuri gorong-gorong, lewat celah satu per satu. */
	Crawl,
	/** Rumahnya terjepit di sumbat akar, dan sumbatnya ikut berputar. */
	Plug,
	/** Sumbatnya hanyut dan air parit menyusul dari belakang: Damar lari mendorong, Kirana mengatur berat rumahnya. */
	Chase,
	Done
};

/** Penghalang waktu dikejar air. */
enum class EPipeSnag : uint8
{
	/** Gundukan di dasar pipa: rumahnya harus ringan supaya terapung melewatinya. */
	Hump,
	/** Akar menggantung dari atas: rumahnya harus berat supaya atapnya turun. */
	Roots,
	/** Sampah di satu tepi: Damar menggeser rumahnya ke tepi yang lain. */
	Heap
};

struct FPipeSnag
{
	/** Dari ujung gorong-gorong yang lama, cm. */
	double X;
	EPipeSnag Kind;
	/** Tepi tempat sampahnya: 1 kanan, -1 kiri. */
	int32 Side;
	/** Sesudah yang ini, tersusul air mengulang dari sini. */
	bool bRest;
};

struct FPipeGate
{
	double X;
	/** Atap rumahnya harus menghadap ke arah dunia ini supaya muat: 0 atap di atas, 1 kanan, 2 bawah, 3 kiri. */
	int32 Roof;
	/** Pipa besi yang menonjol: rumahnya tidak bisa diguling ke sisi ini. 1 kanan, -1 kiri. */
	int32 Stub;
	/** Air masuk secepat ini lewat jendela yang palangnya dicabut, bagian per detik. */
	double Leak;
};

enum class EPipeEvent : uint8
{
	/** Amblas di lumpur, terjungkit oleh lompatan Kirana, lalu lepas. */
	Sunk,
	Heave,
	Free,
	/** Rumahnya tersangkut di celah. */
	Stuck,
	Roll,
	Landed,
	Passed,
	/** Diguling ke sisi yang jendelanya belum dipalang: airnya masuk dan rumahnya balik lagi. */
	Gush,
	/** Terbentur pipa besi. */
	Clang,
	BarOff,
	BarOn,
	/** Airnya penuh: rumahnya diangkat dan airnya dibuang. */
	Flood,
	Plug,
	Knot,
	/** Simpulnya balik mengencang karena sumbatnya tidak ditahan. */
	Slip,
	/** Sumbatnya hanyut, lalu rumahnya terguling tegak lagi. */
	Burst,
	/** Dikejar air: menabrak penghalang, melewatinya, tersusul, dan pintunya dibuka buat membuang air. */
	Bump,
	Clear,
	Caught,
	Door,
	Done
};

struct FPipeInput
{
	/** Damar mendorong, 0 sampai 1. */
	double Push = 0.0;
	/** Damar menggulingkan: -1 kiri, 1 kanan. */
	double Roll = 0.0;
	/** Gerak Kirana: X ke kanan, Y ke depan. */
	FVector2D Walk = FVector2D::ZeroVector;
	bool bJump = false;
	bool bUse = false;
};

struct FPipeSim
{
	/** Setengah lebar lorongnya, setengah panjangnya, dan tebal badan Kirana. */
	static constexpr double Half = 190.0, Long = 400.0, Body = 34.0;
	static constexpr double RollLong = 1.5, PlugLong = 2.3, HoldLong = 0.3;
	static constexpr double Start = 110.0, End = 2360.0, Gap = 44.0;
	static constexpr double PushSpeed = 76.0, RunSpeed = 330.0, JumpSpeed = 540.0, Gravity = 1150.0;
	static constexpr double PullLong = 2.6;
	static constexpr int32 Knots = 3;
	/** Jendela di tiap sisi, sepanjang lorongnya. */
	static constexpr double Panes[4] = {-215.0, 60.0, 250.0, 40.0};
	/** Satu-satunya jendela yang bisa dibuka waktu rumahnya terjepit di sumbat. */
	static constexpr int32 OpenPane = 1;

	/** Lumpur yang menyedot rumahnya. Kirana melompat di ujung depan waktu Damar mendorong, supaya belakangnya terjungkit, dan bergantian di sisi yang terangkat. */
	static constexpr double Muds[] = {250.0, 620.0, 1000.0, 1390.0, 1780.0, 2170.0};
	static constexpr double FrontFrom = 30.0, SideFrom = 40.0, HeaveBy = 0.28;
	int32 Mud = 0;
	bool bSunk = false;
	double Loosen = 0.0;
	/** Sisi yang amblas: -1 kiri, 1 kanan. Berganti tiap kali terjungkit. */
	int32 Deep = 1;

	EPipeStage Stage = EPipeStage::Crawl;
	double X = Start;
	/** Seperempat putaran ke kanan sejak awal. Bisa kurang dari nol. */
	int32 Turn = 0;
	/** Sedang berguling ke sini, atau nol. */
	int32 Rolling = 0;
	double RollAge = 0.0, Hold = 0.0;
	/** Goyangan karena gulingannya gagal: arah dan umurnya. */
	int32 Balk = 0;
	double BalkAge = 10.0;
	int32 Gate = 0;
	bool bStuck = false;
	/** Sisi yang dipalang, atau -1 selama palangnya di tangan Kirana. */
	int32 Bar = 0;
	double Water = 0.0;
	/** Sesudah airnya dibuang, semua diam sebentar. */
	double Wait = 0.0;
	int32 Knot = 0;
	double Pull = 0.0;
	bool bPulls = false;
	double Push = 0.0;
	double Time = 0.0;
	int32 Rolls = 0, Floods = 0, Gushes = 0;

	/** Dikejar air. Laju rumah waktu ringan dan waktu penuh air, laju ombaknya, dan jarak ombaknya di belakang rumah. */
	static constexpr double LightRun = 176.0, HeavyRun = 130.0, WaveRun = 162.0, WaveMost = 520.0, WaveFar = 1150.0;
	/** Panjang larinya, tebal penghalangnya, dan batas berat yang masih dianggap ringan dan sudah dianggap berat. */
	static constexpr double RunLong = 7900.0, SnagHalf = 26.0, LightBy = 0.3, HeavyBy = 0.62;
	static constexpr double Exit = End + RunLong;
	/** Sejauh ini rumahnya bisa digeser ke tepi pipa, dan sejauh ini supaya lolos dari sampahnya. */
	static constexpr double SideMost = 25.0, SideFree = 11.0;
	static constexpr double FillRate = 0.62, PourRate = 0.85, DoorLong = 1.5, DrownLong = 3.2;
	/** Kirana harus sedekat ini dengan pintu depan untuk membukanya. */
	static constexpr double DoorFrom = 285.0;
	double Wave = WaveMost, Lateral = 0.0, SideSpeed = 0.0, DoorLeft = 0.0, Soaked = 0.0;
	int32 Snag = 0, Back = 0, Catches = 0, Bumps = 0;
	bool bSnagged = false;
	/** Sudah tersusul. Yang menggambarnya memanggil Retry begitu Damar bangun. */
	bool bCaught = false;
	static TConstArrayView<FPipeSnag> GetSnags();
	/** Penghalang ini bisa dilewati dengan berat dan letak rumahnya yang sekarang. */
	bool CanClear(const FPipeSnag& Which) const;
	bool CanPour() const { return Stage == EPipeStage::Chase && Rolling == 0 && Wait <= 0.0 && DoorLeft <= 0.0 && bGround && Self.X > DoorFrom && FMath::Abs(Self.Y) < 110.0; }
	void Retry();

	/** Badan Kirana di penampang lorong, terhadap sumbunya. Kaki = Z dikurangi Body. */
	FVector Self = FVector(-330.0, 0.0, -(Half - Body));
	double Climb = 0.0;
	bool bGround = true;
	FVector2D Speed = FVector2D::ZeroVector;

	static TConstArrayView<FPipeGate> GetGates();
	static int32 KnotAt(int32 Index);
	void StartAt(int32 Rest);
	void Advance(double Dt, const FPipeInput& Now);
	bool Take(EPipeEvent& Event);
	/** Hanya untuk uji: kejadian ini terjadi sekarang. */
	void Rehearse(EPipeEvent Event) { Events.Add(Event); }

	/** Putaran rumahnya sekarang, derajat ke kanan. */
	double GetAngle() const;
	/** Sisi ruangan yang sekarang berada di arah dunia ini. */
	int32 SideAt(int32 World) const { return ((World + Turn) % 4 + 4) % 4; }
	int32 WorldOf(int32 Side) const { return ((Side - Turn) % 4 + 4) % 4; }
	int32 GetRoof() const { return WorldOf(2) == 2 ? 0 : WorldOf(2) == 1 ? 1 : WorldOf(2) == 0 ? 2 : 3; }
	/** Kirana bisa mencapai jendela di sisi ini dari tempatnya berdiri. */
	bool CanReach(int32 Side) const;
	bool CanTakeBar() const { return (Stage == EPipeStage::Crawl || Stage == EPipeStage::Chase) && Rolling == 0 && Bar >= 0 && CanReach(Bar); }
	/** Sisi yang bisa dipalang sekarang, atau -1. */
	int32 GetBarSpot() const;
	bool CanPull() const;
	/** Tinggi pusat badan paling rendah di titik ini, dan benda yang dipaku di sisi bawahnya. */
	double FloorAt(double AtX, double AtY, bool bThings = true) const;
	/** Barang yang dipaku Kakek di tiap sisi: dari X, sampai X, dan tingginya. Melintang penuh, jadi harus dilompati. */
	struct FThing { int32 Side; double From, To, High; };
	static TConstArrayView<FThing> GetThings();
	/** Ke mana sebaiknya digulingkan: 1 kanan, -1 kiri, 0 sudah pas. */
	int32 GetWantedRoll() const;
	/** Yang masuk akal sekarang. Dipakai pemain otomatis dan ujinya, tidak pernah ditampilkan. */
	FPipeInput GetWish() const;

private:
	bool bStomp = false;
	TArray<EPipeEvent> Events;
	void Walk(double Dt, const FPipeInput& Now);
	void Land();
	void Flee(double Dt, const FPipeInput& Now);
	void Begin(int32 At);
};
