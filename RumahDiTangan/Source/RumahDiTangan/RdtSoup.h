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

	/** Tiga pijakan di antara ambang dan rak garam: tampah bawang yang digantung, tumpukan peti, tampah lagi. Atas tampahnya setinggi Top. */
	constexpr double Lane = -12.0, Top = 262.0, Dish = 76.0, Crate = 55.0;
	constexpr double Dishes[2] = {-505.0, 395.0};
	constexpr double Stack = -55.0;
	/** Tali tampahnya diikat di balok, setinggi ini. */
	constexpr double Hook = 560.0;
	constexpr double LedgeEnd = -900.0, RackStart = 790.0;

	const FVector Salt(1040.0, -60.0, 270.0);
	/** Tangga tali di lantai batu, terjulur setelah garamnya ditemukan. */
	const FVector Rope(1130.0, 120.0, 270.0);
	const FVector Back(1050.0, 80.0, 270.0);
	/** Kaki tangga tali di tepi rak garam. Terjulur bersama yang di atas, supaya yang jatuh ke lantai tidak perlu memutar lewat dapur. */
	const FVector Ledge(782.0, 60.0, 0.0);

	/** Laci lemari jamu. Atasnya di sini kalau sudah menjulur. Urutannya dari kanan ke kiri menurut Kirana, dan kebalikannya menurut Damar yang berdiri di luar dinding itu. */
	constexpr int32 Drawers = 3, Rounds = Drawers;
	const FVector Steps[Drawers] = {FVector(1080.0, -425.0, 318.0), FVector(950.0, -425.0, 366.0), FVector(820.0, -425.0, 414.0)};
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
	const FVector Tree(1990.0, 400.0, 0.0);
}

enum class ESoupEvent : uint8
{
	DrawerOut,
	DrawerShut,
	/** Laci yang seret baru menjulur sedikit. */
	DrawerStuck,
	Climbs,
	LeafFalls,
	LeafInside,
	LeafMissed,
	LeafCaught,
	LeafWasted,
	StirFlips,
	Boils
};

/** Aturan memasak sup: tampah gantung yang berayun waktu rumahnya miring, laci yang menjulur waktu dindingnya diketuk, daun jeruk yang jatuh ke cerobong, dan panci yang diaduk. */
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

	// ---- Garam: tampah gantung ----
	/** Sudut ayunan tiap tampah dalam radian. Positif berarti ke X+, arah rak garam. */
	double Lean[2] = {}, LeanSpeed[2] = {};
	static constexpr double Rope = RdtCellar::Hook - RdtCellar::Top;
	/** Tilt = miring rumah ke X+ dalam derajat. */
	void Rock(double Tilt, double Dt);
	double GetDish(int32 Index) const { return RdtCellar::Dishes[Index] + Rope * FMath::Sin(Lean[Index]); }
	/** Celah kosong di depan pijakan ke-n: 0 ambang, 1 tampah, 2 peti, 3 tampah. */
	double GetGap(int32 From) const;

	// ---- Sereh: laci lemari jamu ----
	bool bOut[RdtCellar::Drawers] = {};
	double Stays[RdtCellar::Drawers] = {};
	/** Laci terakhir seret: butuh dua ketukan. */
	bool bLoose = false;
	static constexpr double StayTime = 9.0;
	/** Laci tertinggi yang sudah pernah dipijak, 0 sampai 3. */
	int32 Round = 0;
	/** Damar mengetuk dinding luarnya. Standing = laci yang sedang diinjak Kirana, atau -1. */
	void Knock(int32 Drawer, int32 Standing);
	void AdvanceDrawers(int32 Standing, double Dt);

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
	/** Arah adukan dibalik di tiap seperempat matang. */
	static constexpr int32 Turns = 4;
	int32 Quarter = 0;
	/** Selama masih dijelaskan, supnya belum sampai ke arah yang kedua. */
	bool bTold = true;
	/** Arah yang diminta: 1 = berlawanan jarum jam di layar Damar, -1 = searah, 0 = Damar belum mulai, jadi ia bebas memilih. */
	int32 StirWay = 0;
	/** Stik Damar apa adanya, dan sendoknya yang mengikuti. Miring rumah terlalu lambat untuk dijadikan ukuran. */
	FVector2D Stick = FVector2D::ZeroVector, Spoon = FVector2D::ZeroVector;
	/** Putaran sendok, radian per detik, dirata-rata supaya tombol papan ketik yang melompat-lompat juga terbaca. */
	double Swirl = 0.0;
	bool IsStirredWrong() const { return StirWay != 0 && Swirl * StirWay < -0.7; }
	/** Detik sejak arahnya berganti. */
	double FlipAge = 100.0;
	static constexpr double WarmFrom = 0.32;
	static constexpr double HotFrom = 0.92;
	double StirAngle = 0.0;
	FVector2D LastStir = FVector2D::ZeroVector;
	void Fan() { Heat = FMath::Min(1.0, Heat + 0.17); }
	void AdvanceCook(double Dt);
	bool IsHeatGood() const { return Heat > WarmFrom && Heat < HotFrom; }

	TArray<ESoupEvent> Events;
};

/** Rumah yang diterbangkan selimut perca: jalurnya, pusaran angin, dan gagak yang hinggap di balon. */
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
	/** Sisa dorongan angin naik yang baru dilewati, detik. */
	double Gust = 0.0;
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
	/** Kurang dari ini berarti selimutnya terbang memutar sekali lagi. Paling banyak dua kali, dan pusarannya makin mudah diraih. */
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
