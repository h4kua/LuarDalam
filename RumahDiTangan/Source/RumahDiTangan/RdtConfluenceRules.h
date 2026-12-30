#pragma once

#include "CoreMinimal.h"

/**
 * Aturan Tempuran: sorot lampu loteng, akar beringin, batang hanyut, tebing gagak, teratai, roda, dan jembatan timbang. Tidak menyentuh dunia, jadi bisa diuji sendiri.
 * Letaknya cm dari ConfluenceOrigin: X ke timur, Y ke seberang sungai. Angka yang sama dipakai Tools/buat_tempuran.py.
 */
namespace RdtConfluence
{
	constexpr double Water = -60.0;
	/** Bibir akar di atas, dan tanah di bawahnya. */
	constexpr double RootTop = 1200.0;
	/** Telapak pemanjat di baris teratas, dan tinggi tangannya dari telapak. */
	constexpr double ClimbTop = 1100.0, Reach = 150.0;
	/** Dudukan batu di tengah tepian, lalu yang di samping roda. Lantai rumahnya setinggi ini. */
	const FVector Cradle(0.0, 1450.0, 205.0);
	const FVector WheelCradle(1080.0, 1640.0, 130.0);
	/** Tempat naik ke batang hanyut. */
	const FVector LogStand(-900.0, 2010.0, 0.0);
	const FVector CrowFoot(3790.0, 1000.0, 0.0);
	/** Tepi kolam teratai. */
	const FVector PondStand(-1930.0, 1250.0, 0.0);
	const FVector WheelFoot(1900.0, 2030.0, 0.0);
	/** Poros roda, sumbunya sejajar Y. */
	const FVector WheelHub(1900.0, 2480.0, 400.0);
	constexpr double WheelRadius = 470.0;
	/** Jembatan timbang dari tepi dekat ke tepi seberang. */
	const FVector ScaleNear(3000.0, 2110.0, 0.0);
	constexpr double ScaleLong = 1700.0;
	/** Gancu bambu yang tersangkut di tepian. */
	const FVector Hook(-1650.0, 420.0, 0.0);
}

enum class EConfluence : uint8
{
	/** Turun lewat akar dengan rumah di punggung. */
	Roots,
	/** Menaruh rumah di dudukan, lalu mencari tiga bilah dengan sorotnya. */
	Lighthouse,
	Log,
	Crow,
	Lily,
	/** Memindahkan rumah ke samping roda, lalu memasang bilah. */
	Wheel,
	Scale,
	Done
};

enum class EConfluenceEvent : uint8
{
	Dark,
	Glint,
	Slipped,
	RootRest,
	RootEnd,
	Found,
	FishEye,
	Bell,
	Boarded,
	LogTipped,
	HookMissed,
	LogBlade,
	CrowCall,
	CrowFlees,
	CrowHits,
	CrowTop,
	BudOpens,
	BudShakes,
	BudCloses,
	Splashed,
	CartUp,
	Mounted,
	Thrown,
	Nailed,
	WheelDone,
	ScaleDip,
	ScaleSteep,
	Crossed
};

/** Yang ditekan kedua pemain pada satu gambar. */
struct FConfluenceInput
{
	FVector2D Move = FVector2D::ZeroVector;
	bool bHold = false, bPress = false;
	/** Telapak Damar, cm dari ConfluenceOrigin. */
	FVector Feet = FVector::ZeroVector;
	/** Tempat lensa loteng. */
	FVector Eye = FVector::ZeroVector;
};

/** Dinding dengan tiga jalur pegangan. Akar menurun dari baris 0, tebing gagak menanjak dari baris 0. */
struct RUMAHDITANGAN_API FHoldWall
{
	static constexpr int32 Lanes = 3;
	static constexpr double LaneWide = 150.0;
	int32 Rows = 0;
	double Pitch = 100.0;
	/** '.' kosong, 'o' kering, 'x' licin, satu untai tiga huruf per baris. */
	const TCHAR* const* Plan = nullptr;
	/** Baris tempat bertumpu sesudah terpeleset. */
	TArray<int32> Rests;

	int32 Row = 0, Lane = 1, FromRow = 0, FromLane = 1, Rest = 0, RestLane = 1;
	/** 1 = diam di pegangannya. */
	double Step = 1.0;
	/** Detik sejak terpeleset. Negatif berarti tidak. */
	double Slip = -1.0;
	static constexpr double SlipLong = 1.3;
	double Speed = 2.4;

	TCHAR At(int32 InRow, int32 InLane) const { return InRow < 0 || InRow > Rows || InLane < 0 || InLane >= Lanes ? TCHAR('.') : Plan[InRow][InLane]; }
	bool IsEnd() const { return Row == Rows && Step >= 1.0; }
	bool IsStill() const { return Step >= 1.0 && Slip < 0.0; }
	/** Letak badannya: X = geser dari jalur tengah, Y = baris, keduanya pecahan selama bergerak. */
	FVector2D Where() const;
	/** Pegangan yang dituju dorongan ini, atau Row sekarang kalau tidak ada. */
	FIntPoint Aim(int32 Side, int32 Along) const;
	/** Dorongan ke pegangan kering berikutnya menuju ujung: X ke samping, Y maju di jalurnya. Boleh menyamping dulu. */
	FIntPoint Best() const;
	void Fall();

	static FHoldWall Roots();
	static FHoldWall Cliff();
};

struct RUMAHDITANGAN_API FConfluenceSim
{
	EConfluence Stage = EConfluence::Roots;
	TArray<EConfluenceEvent> Events;
	bool Take(EConfluenceEvent& Out);

	/** Kirana memegang kaca pembesar, atau keran talang. Tidak pernah keduanya. */
	bool bLens = false, bValve = false;
	/** Arah sorot: X = derajat dari muka jendelanya, Y = mendongak. Tetap di tempatnya kalau ditinggal. */
	FVector2D View = FVector2D(0.0, -12.0);
	FVector Eye = FVector::ZeroVector;
	/** Di akar jendelanya menghadap tebing, sesudah itu ke seberang sungai. */
	double Facing() const { return Stage == EConfluence::Roots ? -90.0 : 90.0; }
	FVector GetWay() const;
	void AimAt(const FVector& Spot);
	/** Lebar cahayanya diatur lensanya, jadi sama lebar di mana pun jatuhnya. */
	static constexpr double Spread = 190.0;
	/** Di akar lebih sempit: tiga jalurnya tidak pernah terang bersamaan, jadi Kirana harus memilih. */
	double GetSpread() const { return Stage == EConfluence::Roots ? 120.0 : Spread; }
	/** Wide nol berarti selebar sorotnya. */
	bool IsLit(const FVector& Spot, double Wide = 0.0) const;
	void Pan(const FVector2D& Turn);

	/** Bukaan keran yang diminta, dan air yang benar-benar keluar. */
	double Want = 0.0, Flow = 0.0;

	/** Rumahnya sudah di dudukan. Tahap Wheel memakai dudukan kedua. */
	bool bParked = false;
	/** Damar sedang di akar, di batang, di tebing, di roda, atau di jembatan: geraknya diurus di sini. */
	bool bBusy = false;
	int32 Falls = 0;
	double Time = 0.0, StageTime = 0.0;

	// Akar dan tebing.
	FHoldWall Roots = FHoldWall::Roots(), Cliff = FHoldWall::Cliff();
	/** Tempat pegangannya di muka batu. */
	FVector GetHold(const FHoldWall& Wall, double Side, double Along) const;
	/** Telapak pemanjatnya di muka batu. */
	FVector GetClimber() const;

	// Mercusuar.
	static constexpr int32 Blades = 3;
	static constexpr int32 Decoys = 2;
	static FVector GetBlade(int32 Index);
	static FVector GetDecoy(int32 Index);
	uint8 Found = 0, Fooled = 0;
	double Stare = 0.0;
	int32 Staring = -1;
	bool bHook = false;
	bool KnowsAll() const { return Found == 7 && bHook; }
	/** Bilah yang sudah di tangan. */
	uint8 Blade = 0;

	// Batang hanyut.
	double Drift = 0.0, Lean = 0.0, LeanSpeed = 0.0, Swirl = 1.6, Jab = 10.0;
	static constexpr double DriftLong = 1150.0;
	FVector GetLog() const;
	FVector GetWhirl() const;
	FVector GetFloater() const;
	bool CanHook() const;

	// Gagak.
	double CrowWait = 6.0, CrowAway = 0.0;
	int32 CrowSide = 1;
	static constexpr double Warning = 1.7;
	bool IsCalling() const { return CrowAway <= 0.0 && CrowWait < Warning; }
	FVector GetCrow() const;

	// Teratai. 0 di tepi, 1 jalan dalam, 2 jalan luar, 3 di samping gerobak.
	struct FBud
	{
		double Warm = 0.0, Left = 0.0;
		bool bOpen = false;
	};
	static constexpr int32 Buds = 4;
	FBud Bud[Buds];
	static constexpr double OpenTime = 8.0;
	static constexpr double WarmTime = 0.5;
	/** Bunga 0 dan 3 segaris dari lampunya, jadi satu sorot kena dua-duanya. */
	static FVector GetBud(int32 Index);
	static FVector GetCart();
	double Lever = 0.0;
	static constexpr double LeverTime = 2.6;

	// Roda.
	double Turn = 0.0, Spin = 0.0, Stand = 0.0;
	bool bRides = false;
	double Climb = 0.0, Thrown = -1.0;
	static constexpr int32 Paddles = 12;
	static constexpr double Walk = 24.0;
	static constexpr double Throw = 58.0;
	static constexpr double Calm = 15.0;
	static constexpr double NailTime = 2.0;
	double Nail[Blades] = {};
	static constexpr int32 GetGap(int32 Index) { return Index * 4 + 1; }
	double GetGapAngle(int32 Index) const;
	/** Celah yang tepat di depan Damar, atau -1. */
	int32 GetNear() const;
	int32 GetNailed() const;
	/** Tempat di tepi roda pada sudut ini dari puncaknya. */
	static FVector GetRim(double Angle, double Out = 0.0);

	// Jembatan timbang.
	double Level = 0.15, Across = 0.0, Tilt = -12.0, Sink = -1.0;
	/** Isi ember yang membuat jembatannya rata kalau Damar ada di sini. */
	static double GetNeed(double At) { return 0.9 * At - 0.08; }
	FVector GetBridge(double At) const;

	void Enter(EConfluence Next);
	void Advance(double DeltaTime, const FConfluenceInput& Input);

private:
	FVector GetFeet(const FHoldWall& Wall, double Side, double Along) const;
	void Say(EConfluenceEvent Event) { Events.Add(Event); }
	void TickWall(FHoldWall& Wall, double DeltaTime, const FConfluenceInput& Input);
	void TickSearch(double DeltaTime);
	void TickLog(double DeltaTime, const FConfluenceInput& Input);
	void TickCrow(double DeltaTime);
	void TickLily(double DeltaTime, const FConfluenceInput& Input);
	void TickWheel(double DeltaTime, const FConfluenceInput& Input);
	void TickScale(double DeltaTime, const FConfluenceInput& Input);
};
