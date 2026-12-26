#pragma once

#include "CoreMinimal.h"

/** Letak benda di gudang bawah, dalam cm gudang. Angkanya sama dengan bagian Sup di Tools/denah.py. */
namespace RdtCellar
{
	constexpr double LX = 1200.0, LY = 520.0, High = 620.0;
	/** Tempat Kirana muncul, tempat payung, dan lubang naik di ambang. */
	const FVector Enter(-1070.0, 60.0, 300.0);
	const FVector Stand(-985.0, -215.0, 300.0);
	const FVector Climb(-1130.0, 80.0, 300.0);

	constexpr int32 Caps = 3;
	const FVector CapSpots[Caps] = {FVector(-515.0, -40.0, 285.0), FVector(-55.0, 60.0, 285.0), FVector(405.0, -40.0, 285.0)};
	const FVector Window(0.0, -520.0, 480.0);

	const FVector Salt(1040.0, -60.0, 270.0);
	/** Tangga tali di lantai batu, terjulur setelah garamnya ditemukan. */
	const FVector Rope(1130.0, 120.0, 270.0);
	const FVector Back(1050.0, 80.0, 270.0);

	constexpr int32 Tones = 3;
	const FVector Singers[Tones] = {FVector(860.0, -512.0, 545.0), FVector(985.0, -512.0, 545.0), FVector(1110.0, -512.0, 545.0)};
	constexpr int32 Rounds = 3;
	/** Atas jamur tangga. Yang ke-n tumbuh setelah lagu ke-n benar. */
	const FVector Steps[Rounds] = {FVector(1080.0, -420.0, 318.0), FVector(950.0, -420.0, 366.0), FVector(820.0, -420.0, 414.0)};
	const FVector Grass(600.0, -430.0, 458.0);

	/** Di dapur, cm rumah. */
	const FVector Hatch(470.0, -110.0, 0.0);
	const FVector HatchExit(410.0, -20.0, 0.0);
	const FVector Stove(350.0, -205.0, 0.0);
	/** Tengah talenan di atas meja dapur, dan tempat Kirana berdiri waktu mengiris. */
	const FVector Board(471.0, -216.0, 83.8);
	const FVector BoardStand(430.0, -168.0, 0.0);
	/** Tinggi pisau 0..1, detik sejak satu irisan: turun cepat, naik pelan. */
	inline double Lift(double Cut) { return Cut < 0.0 ? 0.0 : Cut < 0.07 ? 1.0 - Cut / 0.07 : FMath::SmoothStep(0.10, 0.30, Cut); }
	constexpr double PotTop = 88.0;

	/** Di halaman, cm dunia. */
	const FVector Bells[Tones] = {FVector(1610.0, -622.0, 0.0), FVector(1750.0, -622.0, 0.0), FVector(1880.0, -622.0, 0.0)};
	const FVector Tree(1990.0, 400.0, 0.0);
	/** Arah hadap Damar saat matahari sore masuk tegak lurus lewat jendela gudang. */
	constexpr double SunYaw = -123.0;
}

enum class ESoupEvent : uint8
{
	CapOpens,
	CapCloses,
	Sings,
	Rings,
	Claps,
	Wrong,
	StepGrows,
	LeafFalls,
	LeafInside,
	LeafMissed,
	LeafCaught,
	LeafWasted,
	StirFlips,
	Boils
};

/** Aturan memasak sup: jamur yang membuka kena matahari, lagu kentongan, daun jeruk yang jatuh ke cerobong, dan panci yang diaduk. */
struct RUMAHDITANGAN_API FSoupSim
{
	/** Tutup gudang sudah dibuka oleh rumahnya. */
	bool bHatch = false;
	bool bUmbrella = false, bSalt = false, bGrass = false;
	/** Banyaknya bahan yang sudah masuk panci. */
	int32 Added = 0;
	bool IsCooking() const { return Added >= 3 && !bCooked; }
	bool bCooked = false;
	/** Garam, sereh, daun jeruk, memasak, matang. */
	enum class EStage : uint8 { Salt, Grass, Leaves, Pot, Ready };
	EStage GetStage() const { return !bSalt ? EStage::Salt : !bGrass ? EStage::Grass : Leaves < LeavesNeeded ? EStage::Leaves : !bCooked ? EStage::Pot : EStage::Ready; }

	// ---- Garam: cahaya dan jamur ----
	struct FCap
	{
		double Warm = 0.0, Left = 0.0;
		bool bOpen = false;
	};
	FCap Caps[RdtCellar::Caps];
	static constexpr double WarmTime = 0.45;
	static constexpr double OpenTime = 6.5;
	static constexpr double LightReach = 76.0;
	/** Letak cahaya di sepanjang ruangan untuk arah hadap Damar. Kosong kalau mataharinya tidak masuk lewat jendela. */
	static TOptional<double> LightAt(double Yaw);
	TOptional<double> Light;
	/** Standing = jamur yang sedang diinjak Kirana, atau -1. */
	void Shine(TOptional<double> At, int32 Standing, double Dt);

	// ---- Sereh: lagu ----
	/** Lagunya duet: nada 0 sampai 2 dipukul Damar di kentongan, dan nada ini tepukan Kirana. Ketiga jamurnya menyala bersama. */
	static constexpr int32 Clap = RdtCellar::Tones;
	TArray<int32> Notes, Heard;
	/** Nada yang sedang ditunggu, atau -1. */
	int32 GetNext() const { return Round < RdtCellar::Rounds && !IsSinging() && SingWait <= 0.0 && Notes.IsValidIndex(Heard.Num()) ? Notes[Heard.Num()] : -1; }
	int32 Round = 0;
	/** Jamur yang sedang bernyanyi, atau -1, dan detik sejak lagunya mulai. Negatif berarti tidak sedang bernyanyi. */
	double SingTime = -1.0;
	double SingWait = 1.0;
	static constexpr double NoteTime = 0.62;
	int32 GetSinger() const;
	bool IsSinging() const { return SingTime >= 0.0; }
	static int32 GetLength(int32 InRound) { return 4 + InRound; }
	void Compose(FRandomStream& Dice);
	void Sing();
	/** bReady = Kirana sudah berdiri di tingkat yang benar. */
	void AdvanceSong(double Dt, bool bReady);
	/** Pukulan kentongan atau tepukan. */
	void HitBell(int32 Tone);
	int32 LastNote = -1;
	/** Lama tidak ada yang berbunyi: lagunya diulang sendiri, supaya yang lupa tidak buntu. */
	double Quiet = 0.0;
	static constexpr double QuietLimit = 18.0;

	// ---- Mengiris sereh, sambil menunggu daun ----
	static constexpr int32 SlicesNeeded = 24;
	int32 Slices = 0;
	bool IsSliced() const { return Slices >= SlicesNeeded; }
	/** Letak potongan berikutnya, cm dari tengah talenan. */
	double GetEdge() const { return FMath::Lerp(-8.0, 13.0, double(Slices) / SlicesNeeded); }

	// ---- Daun jeruk ----
	static constexpr int32 LeavesNeeded = 4;
	int32 Leaves = 0, Shakes = 0;
	enum class ELeaf : uint8 { None, Outside, Inside };
	ELeaf Leaf = ELeaf::None;
	double LeafTime = 0.0;
	/** Tempat jatuhnya di halaman, dan di dapur dalam cm rumah. */
	FVector2D Drop = FVector2D::ZeroVector, Land = FVector2D::ZeroVector;
	static constexpr double OutsideTime = 3.7;
	static constexpr double InsideTime = 3.6;
	/** Sedekat ini cerobongnya (cm dunia) dan sedekat ini payungnya (cm rumah). */
	static constexpr double ChimneyReach = 43.0;
	static constexpr double CatchReach = 94.0;
	static constexpr double CatchHeight = 150.0;
	/** Tinggi daun saat melewati mulut cerobong di atas kepala Damar. */
	static constexpr double DropFrom = 380.0;
	static constexpr double DropTo = 268.0;
	bool Shake();
	FVector GetLeafOutside() const;
	FVector GetLeafInside() const;
	/** Chimney = mulut cerobong di dunia, Feet = kaki Kirana dalam cm rumah. */
	void AdvanceLeaf(double Dt, const FVector2D& Chimney, const FVector& Feet, bool bInKitchen);

	// ---- Memasak ----
	double Heat = 0.0, Stir = 0.0, Cook = 0.0;
	static constexpr double CookTime = 24.0;
	/** Arah adukan berganti di tiap seperempat matang. Positif = berlawanan jarum jam di layar Damar. */
	static constexpr int32 Turns = 4;
	int32 Quarter = 0;
	/** Selama masih dijelaskan, supnya belum sampai ke arah yang kedua. */
	bool bTold = true;
	double GetStirWay() const { return Quarter % 2 ? -1.0 : 1.0; }
	/** Detik sejak arahnya berganti. */
	double FlipAge = 100.0;
	static constexpr double WarmFrom = 0.32;
	static constexpr double HotFrom = 0.92;
	double StirAngle = 0.0;
	FVector2D LastStir = FVector2D::ZeroVector;
	void Fan() { Heat = FMath::Min(1.0, Heat + 0.17); }
	/** Tilt = miringnya rumah dalam derajat. */
	void AdvanceCook(double Dt, const FVector2D& Tilt);
	bool IsHeatGood() const { return Heat > WarmFrom && Heat < HotFrom; }

	TArray<ESoupEvent> Events;
};

/** Rumah yang diterbangkan selimut perca: jalurnya, cincin wangi, dan gagak yang hinggap di balon. */
struct RUMAHDITANGAN_API FBalloonSim
{
	/** Titik-titik jalur, cm dunia. Titik pertama diganti tempat Damar berangkat. */
	TArray<FVector> Path;
	TArray<double> Lengths;
	double Along = 0.0;
	double GetLength() const { return Lengths.Num() > 0 ? Lengths.Last() : 0.0; }
	void Begin(const FVector& From);
	FVector At(double Distance) const;
	FVector WayAt(double Distance) const;

	bool bFlying = false, bLanded = false;
	double Time = 0.0;
	double Heat = 0.55, Side = 0.0, SideSpeed = 0.0, Up = 0.0;
	/** Ayunan yang diminta pemain: -1 kiri sampai 1 kanan. */
	double Steer = 0.0;
	static constexpr double Speed = 245.0;
	static constexpr double SideReach = 270.0;
	static constexpr double UpReach = 165.0;
	void Fan() { Heat = FMath::Min(1.0, Heat + 0.15); }
	/** Tengah badan Damar. */
	FVector GetSpot() const { return Spot; }
	FVector Spot = FVector::ZeroVector;

	struct FRing
	{
		double Along = 0.0, Side = 0.0, Up = 0.0;
		bool bTaken = false, bPassed = false;
	};
	TArray<FRing> Rings;
	int32 Taken = 0;
	static constexpr double RingReach = 120.0;
	static constexpr int32 Hoops = 18;
	/** Kurang dari ini berarti selimutnya terbang memutar sekali lagi. Paling banyak dua kali, dan cincinnya makin mudah diraih. */
	static constexpr int32 RingsNeeded = 9;
	static constexpr int32 LastLap = 2;
	int32 Lap = 0;
	double LapAge = 100.0;
	FVector LapShift = FVector::ZeroVector;
	static constexpr double LapBlend = 4.5;
	FVector GetRing(const FRing& Ring) const;

	/** Gagak: datang, mematuk balon, lalu ditendang atau pergi. */
	enum class ECrow : uint8 { Away, Coming, Pecking, Kicked };
	ECrow Crow = ECrow::Away;
	double CrowTime = 0.0;
	int32 CrowsDone = 0, Kicks = 0;
	static constexpr int32 Crows = 6;
	static constexpr double ComeTime = 2.6;
	static constexpr double PeckTime = 4.5;
	bool CanKick() const { return Crow == ECrow::Coming ? CrowTime > 1.2 : Crow == ECrow::Pecking; }
	bool Kick();

	/** Dua jendela dapur yang bisa terbuka diterpa angin: panasnya kabur lewat situ. */
	bool bOpen[2] = {false, false};
	void Shut(int32 Window);

	/** Move = -1 kiri sampai 1 kanan. */
	void Advance(double Dt, double Move);

	enum class EEvent : uint8 { Ring, CrowComes, CrowPecks, CrowLeaves, WindowOpens, Again, Lands };
	TArray<EEvent> Events;
};
